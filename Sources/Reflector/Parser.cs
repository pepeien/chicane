using ClangSharp.Interop;

namespace Reflector
{
    static class Parser
    {
        static unsafe string FindAnnotation(CXCursor cursor, Annotation annotation)
        {
            string found = "";
            string prefix = Enum.GetStringValue(annotation);

            cursor.VisitChildren(
                (child, _, _) =>
                {
                    if (child.Kind == CXCursorKind.CXCursor_AnnotateAttr && child.Spelling.CString.StartsWith(prefix))
                    {
                        found = child.Spelling.CString;

                        return CXChildVisitResult.CXChildVisit_Break;
                    }

                    return CXChildVisitResult.CXChildVisit_Continue;
                },
                default
            );

            return found;
        }

        static unsafe bool HasAnnotation(CXCursor cursor, Annotation annotation)
        {
            return !string.IsNullOrWhiteSpace(FindAnnotation(cursor, annotation));
        }

        static string GetAnnotationParam(string annotationValue)
        {
            if (string.IsNullOrWhiteSpace(annotationValue))
            {
                return "";
            }

            var idx = annotationValue.IndexOf(':');

            return idx >= 0 ? annotationValue[(idx + 1)..].Trim() : "";
        }

        static List<string> AnnotationArgs(string annotationValue)
        {
            return MacroArgs.Split(GetAnnotationParam(annotationValue));
        }

        static string GetTemplateParam(CXType type)
        {
            var canonical = type.CanonicalType;
            string typeName = GetTypeName(canonical);

            int start = typeName.IndexOf('<');
            int end = typeName.LastIndexOf('>');

            if (start < 0 || end <= start)
            {
                return "";
            }

            string inner = typeName[(start + 1)..end].Trim();
            int depth = 0;

            for (int i = 0; i < inner.Length; i++)
            {
                char character = inner[i];

                if (character == '<')
                {
                    depth++;
                }

                if (character == '>')
                {
                    depth--;
                }

                if (character == ',' && depth == 0)
                {
                    return inner[..i].Trim();
                }
            }

            return inner;
        }

        static bool IsIterableType(CXType type)
        {
            string typeName = GetTypeName(type.CanonicalType);

            return typeName.StartsWith("std::vector<") ||
                   typeName.StartsWith("std::array<") ||
                   typeName.StartsWith("std::list<") ||
                   typeName.StartsWith("std::deque<");
        }

        static string CleanSpelling(string s)
        {
            return s.Replace("const ", "").Replace("&", "").Trim();
        }

        static string GetTypeName(CXType type)
        {
            if (
                type.kind == CXTypeKind.CXType_Pointer ||
                type.kind == CXTypeKind.CXType_LValueReference ||
                type.kind == CXTypeKind.CXType_RValueReference
            )
            {
                return GetTypeName(type.PointeeType);
            }

            if (type.kind == CXTypeKind.CXType_Elaborated)
            {
                return GetTypeName(type.NamedType);
            }

            return CleanSpelling(type.CanonicalType.Spelling.CString);
        }

        static string GetCastTypeName(CXType type)
        {
            if (
                type.kind == CXTypeKind.CXType_LValueReference ||
                type.kind == CXTypeKind.CXType_RValueReference
            )
            {
                return GetCastTypeName(type.PointeeType);
            }

            if (type.kind == CXTypeKind.CXType_Elaborated)
            {
                return GetCastTypeName(type.NamedType);
            }

            int stars = 0;
            while (type.kind == CXTypeKind.CXType_Pointer)
            {
                stars++;

                type = type.PointeeType;

                if (type.kind == CXTypeKind.CXType_Elaborated)
                {
                    type = type.NamedType;
                }
            }

            string name = GetTypeName(type);

            if (stars > 0)
            {
                name += new string('*', stars);
            }

            return name;
        }

        public static (List<TypeModel>, List<EnumModel>) Parse(string filePath, List<string> lookUpFolders)
        {
            var types = new List<TypeModel>();
            var enums = new List<EnumModel>();

            var argList = new List<string>
            {
                "-std=c++17",
                "-xc++",
                "-fdelayed-template-parsing",
                "-fparse-all-comments",
                "-DCH_TYPE(...)=__attribute__((annotate(\"CH_TYPE:\" #__VA_ARGS__)))",
                "-DCH_GRID_TYPE(...)=__attribute__((annotate(\"CH_GRID_TYPE:\" #__VA_ARGS__)))",
                "-DCH_CLASS(...)=__attribute__((annotate(\"CH_TYPE:\" #__VA_ARGS__)))",
                "-DCH_ENUM(...)=__attribute__((annotate(\"CH_ENUM:\" #__VA_ARGS__)))",
                "-DCH_ENUMERATOR(...)=__attribute__((annotate(\"CH_ENUMERATOR:\" #__VA_ARGS__)))",
                "-DCH_FIELD(...)=__attribute__((annotate(\"CH_FIELD:\" #__VA_ARGS__)))",
                "-DCH_FUNCTION(...)=__attribute__((annotate(\"CH_FUNCTION:\" #__VA_ARGS__)))",
                "-DCH_CONSTRUCTOR(...)=__attribute__((annotate(\"CH_CONSTRUCTOR:\" #__VA_ARGS__)))"
            };

            if (OperatingSystem.IsWindows())
            {
                argList.Add("-fms-compatibility");
                argList.Add("-fms-extensions");

                argList.Add("--target=x86_64-pc-windows-msvc");
            }

            foreach (var dir in lookUpFolders)
            {
                argList.Add($"-I{dir}");
            }

            var resourceDir = GetClangResourceDir();

            if (resourceDir is not null)
            {
                argList.Add("-resource-dir");
                argList.Add(resourceDir);
            }

            using var index = CXIndex.Create(false, false);

            CXTranslationUnit.TryParse(
                index,
                filePath,
                argList.ToArray(),
                [],
                CXTranslationUnit_Flags.CXTranslationUnit_DetailedPreprocessingRecord |
                CXTranslationUnit_Flags.CXTranslationUnit_SkipFunctionBodies |
                CXTranslationUnit_Flags.CXTranslationUnit_KeepGoing,
                out var tu
            );

            using (tu)
            {
                VisitChildren(tu.Cursor, types, enums, filePath, []);
            }

            return (types, enums);
        }

        static string? GetClangResourceDir()
        {
            try
            {
                var psi = new System.Diagnostics.ProcessStartInfo("clang", "-print-resource-dir")
                {
                    RedirectStandardOutput = true,
                    UseShellExecute = false
                };

                using var proc = System.Diagnostics.Process.Start(psi)!;
                var dir = proc.StandardOutput.ReadToEnd().Trim();

                proc.WaitForExit();

                return string.IsNullOrEmpty(dir) ? null : dir;
            }
            catch
            {
                return null;
            }
        }

        static unsafe List<string> GetMacroArgs(CXCursor cursor)
        {
            var tu = cursor.TranslationUnit;
            var extent = cursor.Extent;
            var tokens = tu.Tokenize(extent);

            int depth = 0;
            var parts = new List<string>();
            var current = new System.Text.StringBuilder();

            foreach (var token in tokens)
            {
                var text = clang.getTokenSpelling(tu, token).CString;

                if (text is "(" or "[" or "{" or "<")
                {
                    if (depth > 0)
                    {
                        current.Append(text);
                    }

                    depth++;

                    continue;
                }

                if (depth == 0)
                {
                    continue;
                }

                if (text is ")" or "]" or "}" or ">")
                {
                    depth--;

                    if (depth == 0)
                    {
                        string part = current.ToString().Trim();

                        if (part.Length > 0)
                        {
                            parts.Add(part);
                        }

                        break;
                    }

                    current.Append(text);

                    continue;
                }

                if (text == "," && depth == 1)
                {
                    string part = current.ToString().Trim();

                    if (part.Length > 0)
                    {
                        parts.Add(part);
                    }

                    current.Clear();

                    continue;
                }

                current.Append(text);
            }

            return parts;
        }

        static FieldModel WithDefaultGroup(FieldModel field, string group)
        {
            if (!string.IsNullOrEmpty(field.Group) || string.IsNullOrEmpty(group))
            {
                return field;
            }

            return field with { Property = field.Property with { Group = group } };
        }

        static string TypeGroup(CXCursor cursor)
        {
            string annotation = FindAnnotation(cursor, Annotation.Type);

            if (string.IsNullOrWhiteSpace(annotation))
            {
                return "";
            }

            return MacroArgs.Group(MacroArgs.Parse(AnnotationArgs(annotation)));
        }

        static unsafe void CollectMembers(
            CXCursor cursor,
            List<string> args,
            List<FunctionModel> methods,
            List<FieldModel> fields
        )
        {
            bool isAutomatic = MacroArgs.IsAutomatic(MacroArgs.Parse(args));
            bool isPublic = cursor.Kind == CXCursorKind.CXCursor_StructDecl ||
                            cursor.Kind == CXCursorKind.CXCursor_UnionDecl;
            string typeGroup = TypeGroup(cursor);

            cursor.VisitChildren(
                (child, _, _) =>
                {
                    switch (child.Kind)
                    {
                        case CXCursorKind.CXCursor_CXXBaseSpecifier:
                            var baseDecl = clang.getTypeDeclaration(child.Type.CanonicalType);

                            if (baseDecl.Kind != CXCursorKind.CXCursor_NoDeclFound && baseDecl.IsDefinition)
                            {
                                CollectMembers(baseDecl, args, methods, fields);
                            }

                            break;

                        case CXCursorKind.CXCursor_CXXAccessSpecifier:
                            isPublic = child.CXXAccessSpecifier == CX_CXXAccessSpecifier.CX_CXXPublic;

                            break;

                        case CXCursorKind.CXCursor_CXXMethod:
                            if (HasAnnotation(child, Annotation.Function))
                            {
                                methods.Add(ParseMethod(child));
                            }

                            break;

                        case CXCursorKind.CXCursor_FieldDecl:
                            if (HasAnnotation(child, Annotation.Field) || (isAutomatic && isPublic))
                            {
                                fields.Add(WithDefaultGroup(ParseField(child), typeGroup));
                            }

                            break;

                        case CXCursorKind.CXCursor_UnionDecl:
                            if (isAutomatic && isPublic)
                            {
                                fields.Add(WithDefaultGroup(ParseField(child), typeGroup));
                            }

                            break;

                        default:
                            break;
                    }

                    return CXChildVisitResult.CXChildVisit_Continue;
                },
                default
            );
        }

        sealed class SourceMacro
        {
            public Annotation Kind;
            public List<string> Params = [];
            public uint Offset;
            public bool Consumed;
        }

        static uint CursorOffset(CXCursor cursor)
        {
            cursor.Location.GetFileLocation(out _, out _, out _, out uint offset);

            return offset;
        }

        static void RememberMacro(List<SourceMacro> macros, CXCursor cursor, Annotation kind)
        {
            uint offset = CursorOffset(cursor);
            foreach (SourceMacro existing in macros)
            {
                if (existing.Kind == kind && existing.Offset == offset)
                {
                    return;
                }
            }

            macros.Add(
                new SourceMacro
                {
                    Kind = kind,
                    Params = GetMacroArgs(cursor),
                    Offset = offset
                }
            );
        }

        static List<string>? ConsumePreceding(List<SourceMacro> macros, Annotation kind, CXCursor cursor)
        {
            uint offset = CursorOffset(cursor);
            SourceMacro? best = null;
            foreach (SourceMacro macro in macros)
            {
                if (macro.Consumed || macro.Kind != kind || macro.Offset >= offset)
                {
                    continue;
                }

                if (best == null || macro.Offset > best.Offset)
                {
                    best = macro;
                }
            }

            if (best == null)
            {
                return null;
            }

            best.Consumed = true;

            return best.Params;
        }

        static unsafe void VisitChildren(
            CXCursor parent,
            List<TypeModel> types,
            List<EnumModel> enums,
            string fullPath,
            List<SourceMacro> macros
        )
        {
            parent.VisitChildren((cursor, _, _) =>
            {
                if (!IsDefinedInFile(cursor, fullPath))
                {
                    return CXChildVisitResult.CXChildVisit_Continue;
                }

                switch (cursor.Kind)
                {
                    case CXCursorKind.CXCursor_Namespace:
                        VisitChildren(cursor, types, enums, fullPath, macros);

                        break;

                    case CXCursorKind.CXCursor_MacroExpansion:
                        var spelling = cursor.Spelling.CString;

                        if (spelling.StartsWith(Enum.GetStringValue(Annotation.GridType)))
                        {
                            RememberMacro(macros, cursor, Annotation.GridType);
                        }

                        if (spelling.StartsWith(Enum.GetStringValue(Annotation.Type)))
                        {
                            RememberMacro(macros, cursor, Annotation.Type);
                        }

                        if (spelling.StartsWith(Enum.GetStringValue(Annotation.Enumerator)))
                        {
                            RememberMacro(macros, cursor, Annotation.Enumerator);
                        }

                        if (spelling.StartsWith(Enum.GetStringValue(Annotation.Enum)) &&
                            !spelling.StartsWith(Enum.GetStringValue(Annotation.Enumerator)))
                        {
                            RememberMacro(macros, cursor, Annotation.Enum);
                        }

                        break;

                    case CXCursorKind.CXCursor_StructDecl:
                    case CXCursorKind.CXCursor_ClassDecl:
                    case CXCursorKind.CXCursor_UnionDecl:
                    case CXCursorKind.CXCursor_ClassTemplate:
                        if (!cursor.IsDefinition)
                        {
                            break;
                        }

                        string typeAnnotation = FindAnnotation(cursor, Annotation.Type);
                        List<string>? typeParams = !string.IsNullOrWhiteSpace(typeAnnotation)
                            ? AnnotationArgs(typeAnnotation)
                            : null;

                        List<string>? macroParams = ConsumePreceding(macros, Annotation.Type, cursor);

                        if (typeParams == null)
                        {
                            typeParams = macroParams;
                        }

                        string gridAnnotation = FindAnnotation(cursor, Annotation.GridType);
                        List<string>? gridParams = !string.IsNullOrWhiteSpace(gridAnnotation)
                            ? AnnotationArgs(gridAnnotation)
                            : null;

                        List<string>? gridMacroParams = ConsumePreceding(macros, Annotation.GridType, cursor);

                        if (gridParams == null)
                        {
                            gridParams = gridMacroParams;
                        }

                        if (gridParams != null)
                        {
                            typeParams = MergeGridTypeParams(typeParams, gridParams);
                        }

                        if (typeParams != null)
                        {
                            types.Add(ParseType(cursor, typeParams, gridParams));
                        }

                        break;

                    case CXCursorKind.CXCursor_EnumDecl:
                        if (!cursor.IsDefinition)
                        {
                            break;
                        }

                        string enumAnnotation = FindAnnotation(cursor, Annotation.Enum);
                        List<string>? enumParams = !string.IsNullOrWhiteSpace(enumAnnotation)
                            ? AnnotationArgs(enumAnnotation)
                            : null;

                        List<string>? enumMacroParams = ConsumePreceding(macros, Annotation.Enum, cursor);

                        if (enumParams == null)
                        {
                            enumParams = enumMacroParams;
                        }

                        if (enumParams != null)
                        {
                            enums.Add(ParseEnum(cursor, enumParams, macros));
                        }

                        break;

                    default:
                        break;
                }

                return CXChildVisitResult.CXChildVisit_Continue;
            }, default);
        }

        static unsafe EnumModel ParseEnum(CXCursor cursor, List<string> args, List<SourceMacro> macros)
        {
            var enumerators = new List<EnumeratorModel>();
            var parsed = MacroArgs.Parse(args);

            cursor.VisitChildren((child, _, _) =>
            {
                if (child.Kind == CXCursorKind.CXCursor_EnumConstantDecl)
                {
                    enumerators.Add(ParseEnumerator(child, macros));
                }

                return CXChildVisitResult.CXChildVisit_Continue;
            }, default);

            string ns = GetNamespace(cursor);
            string name = (string.IsNullOrWhiteSpace(ns) ? "" : $"{ns}::") + cursor.Spelling.CString;

            return new(name, enumerators, !MacroArgs.IsManual(parsed), MacroArgs.IsFlags(parsed));
        }

        static EnumeratorModel ParseEnumerator(CXCursor cursor, List<SourceMacro> macros)
        {
            string annotation = FindAnnotation(cursor, Annotation.Enumerator);
            List<string>? args = !string.IsNullOrWhiteSpace(annotation)
                ? AnnotationArgs(annotation)
                : ConsumePreceding(macros, Annotation.Enumerator, cursor);

            string alias = "";

            if (args != null)
            {
                List<string> aliases = MacroArgs.Aliases(MacroArgs.Parse(args));

                if (aliases.Count > 0)
                {
                    alias = aliases[0];
                }
            }

            return new(cursor.Spelling.CString, (int)cursor.EnumConstantDeclValue, alias);
        }

        static List<string> MergeGridTypeParams(List<string>? typeParams, List<string> gridParams)
        {
            var merged = typeParams != null ? new List<string>(typeParams) : ["Manual"];
            var parsedType = MacroArgs.Parse(merged);
            var parsedGrid = MacroArgs.Parse(gridParams);
            var typeAliases = MacroArgs.NamedAliases(parsedType);

            if (typeParams != null)
            {
                foreach (string alias in MacroArgs.Aliases(parsedType))
                {
                    if (!typeAliases.Contains(alias))
                    {
                        typeAliases.Add(alias);
                    }
                }
            }

            foreach (string alias in MacroArgs.NamedAliases(parsedGrid))
            {
                if (typeAliases.Count > 0 && !typeAliases.Contains(alias))
                {
                    throw new InvalidOperationException(
                        $"CH_TYPE and CH_GRID_TYPE aliases must match [{string.Join(", ", typeAliases)}] vs [{alias}]"
                    );
                }

                if (!typeAliases.Contains(alias))
                {
                    merged.Add($"Alias = ({alias})");

                    typeAliases.Add(alias);
                }
            }

            return merged;
        }

        static unsafe TypeModel ParseType(CXCursor cursor, List<string> args, List<string>? gridArgs = null)
        {
            var name = cursor.Spelling.CString;

            if (cursor.Kind == CXCursorKind.CXCursor_ClassTemplate)
            {
                name = cursor.Spelling.CString;
            }

            var ns = GetNamespace(cursor);
            var kind = cursor.Kind == CXCursorKind.CXCursor_StructDecl ? "struct" : "class";
            var cppName = (string.IsNullOrWhiteSpace(ns) ? "" : $"{ns}::") + name;
            var names = new List<string> { cppName };
            var parsed = MacroArgs.Parse(args);

            foreach (string alias in MacroArgs.Aliases(parsed))
            {
                string typeName = alias;

                if (
                    !string.IsNullOrWhiteSpace(ns) &&
                    alias != ns &&
                    !alias.StartsWith(ns + "::", StringComparison.Ordinal)
                )
                {
                    typeName = $"{ns}::{alias}";
                }

                if (!names.Contains(typeName))
                {
                    names.Add(typeName);
                }
            }

            var constructors = new List<ConstructorModel>();
            var methods = new List<FunctionModel>();
            var fields = new List<FieldModel>();
            var bases = new List<string>();
            var ownMethods = new List<FunctionModel>();
            var ownFields = new List<FieldModel>();
            string typeGroup = MacroArgs.Group(parsed);
            string typeDescription = MacroArgs.Description(parsed);
            bool typeIsTransient = MacroArgs.IsTransient(parsed);

            bool isAutomatic = MacroArgs.IsAutomatic(parsed);
            bool isPublic = kind == "struct" || kind == "union";

            cursor.VisitChildren(
                (child, _, _) =>
                {
                    switch (child.Kind)
                    {
                        case CXCursorKind.CXCursor_Constructor:
                            if (HasAnnotation(child, Annotation.Constructor))
                            {
                                constructors.Add(ParseConstructor(child));
                            }

                            break;

                        case CXCursorKind.CXCursor_CXXMethod:
                            if (HasAnnotation(child, Annotation.Function))
                            {
                                FunctionModel method = ParseMethod(child);

                                methods.Add(method);
                                ownMethods.Add(method);
                            }

                            break;

                        case CXCursorKind.CXCursor_UnionDecl:
                        case CXCursorKind.CXCursor_FieldDecl:
                            if (HasAnnotation(child, Annotation.Field) || (isAutomatic && isPublic))
                            {
                                FieldModel field = WithDefaultGroup(ParseField(child), typeGroup);

                                fields.Add(field);
                                ownFields.Add(field);
                            }

                            break;

                        case CXCursorKind.CXCursor_CXXBaseSpecifier:
                            var baseDecl = clang.getTypeDeclaration(child.Type.CanonicalType);

                            if (baseDecl.Kind != CXCursorKind.CXCursor_NoDeclFound && baseDecl.IsDefinition)
                            {
                                bases.Add(QualifiedName(baseDecl));

                                CollectMembers(baseDecl, args, methods, fields);
                            }

                            break;

                        case CXCursorKind.CXCursor_CXXAccessSpecifier:
                            isPublic = child.CXXAccessSpecifier == CX_CXXAccessSpecifier.CX_CXXPublic;

                            break;

                        default:
                            break;
                    }

                    return CXChildVisitResult.CXChildVisit_Continue;
                },
                default
            );

            string templatePath = "";
            string stylePath = "";
            string scriptPath = "";
            List<string> imports = [];
            string gridTag = name;

            if (gridArgs != null)
            {
                var parsedGrid = MacroArgs.Parse(gridArgs);
                templatePath = MacroArgs.Template(parsedGrid);
                stylePath = MacroArgs.Style(parsedGrid);
                scriptPath = MacroArgs.Script(parsedGrid);
                imports = MacroArgs.Imports(parsedGrid);

                List<string> gridAliases = MacroArgs.NamedAliases(parsedGrid);

                if (gridAliases.Count == 0)
                {
                    gridAliases = MacroArgs.Aliases(parsed);
                }

                if (gridAliases.Count > 0)
                {
                    gridTag = gridAliases[0];
                }
            }

            return new(
                kind,
                new PropertyModel(names, typeGroup, typeDescription, typeIsTransient),
                constructors,
                methods,
                fields,
                bases,
                ownMethods,
                ownFields,
                templatePath,
                stylePath,
                scriptPath,
                imports,
                gridTag
            );
        }

        static string QualifiedName(CXCursor cursor)
        {
            string ns = GetNamespace(cursor);

            return (string.IsNullOrWhiteSpace(ns) ? "" : $"{ns}::") + cursor.Spelling.CString;
        }

        static unsafe ConstructorModel ParseConstructor(CXCursor cursor)
        {
            List<string> paramTypes = [];

            cursor.VisitChildren((child, _, _) =>
            {
                if (child.Kind == CXCursorKind.CXCursor_ParmDecl)
                {
                    paramTypes.Add(GetCastTypeName(child.Type));
                }

                return CXChildVisitResult.CXChildVisit_Continue;
            }, default);

            return new(paramTypes);
        }

        static unsafe FunctionModel ParseMethod(CXCursor cursor)
        {
            List<string> paramTypes = [];

            cursor.VisitChildren((child, _, _) =>
            {
                if (child.Kind == CXCursorKind.CXCursor_ParmDecl)
                {
                    paramTypes.Add(GetCastTypeName(child.Type));
                }

                return CXChildVisitResult.CXChildVisit_Continue;
            }, default);

            var resultType = cursor.ResultType;
            string returnType = GetCastTypeName(resultType);
            bool isIterable = IsIterableType(resultType);
            string elementName = isIterable ? GetTemplateParam(resultType) : "";
            bool isElementPointer = elementName.EndsWith('*');
            bool isStatic = clang.CXXMethod_isStatic(cursor) != 0;

            if (isElementPointer)
            {
                elementName = elementName.TrimEnd('*').Trim();
            }

            var names = new List<string> { cursor.Spelling.CString };
            var methodArgs = MacroArgs.Parse(FindAnnotation(cursor, Annotation.Function));

            foreach (string alias in MacroArgs.Aliases(methodArgs))
            {
                if (!names.Contains(alias))
                {
                    names.Add(alias);
                }
            }

            return new(
                new PropertyModel(
                    names,
                    MacroArgs.Group(methodArgs),
                    MacroArgs.Description(methodArgs),
                    MacroArgs.IsTransient(methodArgs)
                ),
                returnType,
                paramTypes,
                isIterable,
                elementName,
                isElementPointer,
                isStatic
            );
        }

        static unsafe FieldModel ParseField(CXCursor cursor)
        {
            List<string> names = [];
            var type = cursor.Type;

            if (cursor.Kind == CXCursorKind.CXCursor_UnionDecl)
            {
                cursor.VisitChildren((child, _, _) =>
                {
                    if (child.Kind == CXCursorKind.CXCursor_FieldDecl)
                    {
                        type = child.Type;

                        names.Add(child.Spelling.CString);
                    }

                    return CXChildVisitResult.CXChildVisit_Continue;
                }, default);
            }
            else
            {
                names.Add(cursor.Spelling.CString);
            }

            var fieldArgs = MacroArgs.Parse(FindAnnotation(cursor, Annotation.Field));

            foreach (string alias in MacroArgs.Aliases(fieldArgs))
            {
                if (!names.Contains(alias))
                {
                    names.Add(alias);
                }
            }

            var canonical = type.CanonicalType;
            bool isIterable = IsIterableType(type);
            bool isPointer = canonical.kind == CXTypeKind.CXType_Pointer;
            string typeName = GetTypeName(isPointer ? type.PointeeType : type);

            string elementName = isIterable ? GetTemplateParam(type) : "";
            bool isElementPointer = elementName.EndsWith('*');

            if (isElementPointer)
            {
                elementName = elementName.TrimEnd('*').Trim();
            }

            return new(
                new PropertyModel(
                    names,
                    MacroArgs.Group(fieldArgs),
                    MacroArgs.Description(fieldArgs),
                    MacroArgs.IsTransient(fieldArgs)
                ),
                typeName,
                isPointer,
                isIterable,
                elementName,
                isElementPointer
            );
        }

        static string GetNamespace(CXCursor cursor)
        {
            var parts = new List<string>();
            var parent = cursor.SemanticParent;

            while (parent.Kind == CXCursorKind.CXCursor_Namespace)
            {
                parts.Insert(0, parent.Spelling.CString);

                parent = parent.SemanticParent;
            }

            return string.Join("::", parts);
        }

        static bool IsDefinedInFile(CXCursor cursor, string fullPath)
        {
            cursor.Location.GetFileLocation(out var cxFile, out _, out _, out _);

            var name = cxFile.Name.CString;

            return !string.IsNullOrEmpty(name) &&
                    string.Equals(
                       Path.GetFullPath(name),
                       fullPath,
                       StringComparison.OrdinalIgnoreCase
                    );
        }
    }
}