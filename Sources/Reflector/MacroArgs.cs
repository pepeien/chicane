namespace Reflector
{
    readonly record struct MacroArg(string Name, string Value)
    {
        public bool IsNamed => Name.Length > 0;
    }

    static class MacroArgs
    {
        static readonly string Automatic = Enum.GetStringValue(AnnotationInclusion.Automatic);
        static readonly string Manual    = Enum.GetStringValue(AnnotationInclusion.Manual);

        static readonly string[] TypeKeys =
        [
            Enum.GetStringValue(AnnotationParam.Type),
            "Inclusion",
            "Mode"
        ];

        static readonly string[] AliasKeys =
        [
            Enum.GetStringValue(AnnotationParam.Alias),
            "Aliases",
            "typename",
            "Name"
        ];

        static readonly string[] GroupKeys =
        [
            Enum.GetStringValue(AnnotationParam.Group),
            "Category"
        ];

        static readonly string[] DescriptionKeys =
        [
            Enum.GetStringValue(AnnotationParam.Description),
            "Desc",
            "Hint",
            "Tooltip"
        ];

        static readonly string[] TransientKeys =
        [
            Enum.GetStringValue(AnnotationParam.Transient),
            "transient"
        ];

        static readonly string[] FlagsKeys =
        [
            Enum.GetStringValue(AnnotationParam.Flags),
            "Flag",
            "Bitmask"
        ];

        public static List<string> Split(string value)
        {
            var parts = new List<string>();

            if (string.IsNullOrWhiteSpace(value))
            {
                return parts;
            }

            var current = new System.Text.StringBuilder();
            int depth = 0;
            bool inQuote = false;

            for (int i = 0; i < value.Length; i++)
            {
                char character = value[i];

                if (character == '"' && (i == 0 || value[i - 1] != '\\'))
                {
                    inQuote = !inQuote;

                    current.Append(character);

                    continue;
                }

                if (!inQuote)
                {
                    if (character is '(' or '[' or '{' or '<')
                    {
                        depth++;
                    }

                    if (character is ')' or ']' or '}' or '>')
                    {
                        depth = Math.Max(0, depth - 1);
                    }

                    if (character == ',' && depth == 0)
                    {
                        string part = current.ToString().Trim();

                        if (part.Length > 0)
                        {
                            parts.Add(part);
                        }

                        current.Clear();

                        continue;
                    }
                }

                current.Append(character);
            }

            string last = current.ToString().Trim();

            if (last.Length > 0)
            {
                parts.Add(last);
            }

            return parts;
        }

        public static List<MacroArg> Parse(IEnumerable<string> parts)
        {
            var args = new List<MacroArg>();

            foreach (string part in parts)
            {
                string value = part.Trim();

                if (value.Length == 0)
                {
                    continue;
                }

                int split = IndexOfTopLevel(value, '=');

                if (split <= 0)
                {
                    foreach (string item in Split(Unwrap(value)))
                    {
                        args.Add(new("", item.Trim().Trim('"')));
                    }

                    continue;
                }

                string name = value[..split].Trim();

                if (!IsIdentifier(name))
                {
                    foreach (string item in Split(Unwrap(value)))
                    {
                        args.Add(new("", item.Trim().Trim('"')));
                    }

                    continue;
                }

                foreach (string item in Split(Unwrap(value[(split + 1)..])))
                {
                    string itemValue = item.Trim().Trim('"');

                    if (itemValue.Length > 0)
                    {
                        args.Add(new(name, itemValue));
                    }
                }
            }

            return args;
        }

        public static List<MacroArg> Parse(string value)
        {
            return Parse(Split(GetPayload(value)));
        }

        public static bool IsAutomatic(IEnumerable<MacroArg> args)
        {
            MacroArg? named = null;
            foreach (MacroArg arg in args)
            {
                if (arg.IsNamed && Matches(arg.Name, TypeKeys))
                {
                    named = arg;
                }
            }

            if (named.HasValue)
            {
                return named.Value.Value.Equals(Automatic, StringComparison.OrdinalIgnoreCase);
            }

            foreach (MacroArg arg in args)
            {
                if (!arg.IsNamed && arg.Value.Equals(Automatic, StringComparison.OrdinalIgnoreCase))
                {
                    return true;
                }
            }

            return false;
        }

        public static bool IsManual(IEnumerable<MacroArg> args)
        {
            MacroArg? named = null;
            foreach (MacroArg arg in args)
            {
                if (arg.IsNamed && Matches(arg.Name, TypeKeys))
                {
                    named = arg;
                }
            }

            if (named.HasValue)
            {
                return named.Value.Value.Equals(Manual, StringComparison.OrdinalIgnoreCase);
            }

            foreach (MacroArg arg in args)
            {
                if (!arg.IsNamed && arg.Value.Equals(Manual, StringComparison.OrdinalIgnoreCase))
                {
                    return true;
                }
            }

            return false;
        }

        public static bool IsFlags(IEnumerable<MacroArg> args)
        {
            MacroArg? named = null;
            foreach (MacroArg arg in args)
            {
                if (arg.IsNamed && Matches(arg.Name, FlagsKeys))
                {
                    named = arg;
                }
            }

            if (named.HasValue)
            {
                return IsTruthy(named.Value.Value);
            }

            foreach (MacroArg arg in args)
            {
                if (!arg.IsNamed && IsFlagsToken(arg.Value))
                {
                    return true;
                }
            }

            return false;
        }

        public static string Group(IEnumerable<MacroArg> args)
        {
            foreach (MacroArg arg in args)
            {
                if (arg.IsNamed && Matches(arg.Name, GroupKeys))
                {
                    return arg.Value;
                }
            }

            return "";
        }

        public static string Description(IEnumerable<MacroArg> args)
        {
            foreach (MacroArg arg in args)
            {
                if (arg.IsNamed && Matches(arg.Name, DescriptionKeys))
                {
                    return arg.Value;
                }
            }

            return "";
        }

        public static bool IsTransient(IEnumerable<MacroArg> args)
        {
            MacroArg? named = null;
            foreach (MacroArg arg in args)
            {
                if (arg.IsNamed && Matches(arg.Name, TransientKeys))
                {
                    named = arg;
                }
            }

            if (named.HasValue)
            {
                return IsTruthy(named.Value.Value);
            }

            foreach (MacroArg arg in args)
            {
                if (!arg.IsNamed && IsTransientToken(arg.Value))
                {
                    return true;
                }
            }

            return false;
        }

        public static List<string> Aliases(IEnumerable<MacroArg> args)
        {
            var aliases = new List<string>();

            foreach (MacroArg arg in args)
            {
                if (arg.IsNamed)
                {
                    if (Matches(arg.Name, AliasKeys))
                    {
                        Add(aliases, arg.Value);
                    }

                    continue;
                }

                if (!IsInclusion(arg.Value) && !IsTransientToken(arg.Value) && !IsFlagsToken(arg.Value))
                {
                    Add(aliases, arg.Value);
                }
            }

            return aliases;
        }

        public static List<string> NamedAliases(IEnumerable<MacroArg> args)
        {
            var aliases = new List<string>();

            foreach (MacroArg arg in args)
            {
                if (arg.IsNamed && Matches(arg.Name, AliasKeys))
                {
                    Add(aliases, arg.Value);
                }
            }

            return aliases;
        }

        public static string Template(IEnumerable<MacroArg> args)
        {
            return NamedOrPositional(args, ["Template"], 0);
        }

        public static string Style(IEnumerable<MacroArg> args)
        {
            return NamedOrPositional(args, ["Style"], 1);
        }

        public static string Script(IEnumerable<MacroArg> args)
        {
            foreach (MacroArg arg in args)
            {
                if (arg.IsNamed && arg.Name.Equals("Script", StringComparison.OrdinalIgnoreCase))
                {
                    return arg.Value;
                }
            }

            return "";
        }

        public static List<string> Imports(IEnumerable<MacroArg> args)
        {
            var imports = new List<string>();

            foreach (MacroArg arg in args)
            {
                if (!arg.IsNamed || !arg.Name.Equals("Imports", StringComparison.OrdinalIgnoreCase))
                {
                    continue;
                }

                foreach (string item in Split(UnwrapList(arg.Value)))
                {
                    Add(imports, item.Trim().Trim('"').Trim('[', ']'));
                }
            }

            return imports;
        }

        static string NamedOrPositional(IEnumerable<MacroArg> args, string[] keys, int positionalIndex)
        {
            foreach (MacroArg arg in args)
            {
                if (arg.IsNamed && Matches(arg.Name, keys))
                {
                    return arg.Value;
                }
            }

            int index = 0;
            foreach (MacroArg arg in args)
            {
                if (arg.IsNamed)
                {
                    continue;
                }

                if (index == positionalIndex)
                {
                    return arg.Value;
                }

                index++;
            }

            return "";
        }

        static string UnwrapList(string value)
        {
            string result = Unwrap(value);

            if (result.Length >= 2 && result[0] == '[' && result[^1] == ']')
            {
                result = result[1..^1].Trim();
            }

            return result;
        }

        static string GetPayload(string annotationValue)
        {
            if (string.IsNullOrWhiteSpace(annotationValue))
            {
                return "";
            }

            int idx = annotationValue.IndexOf(':');

            return idx >= 0 ? annotationValue[(idx + 1)..].Trim() : annotationValue.Trim();
        }

        static string Unwrap(string value)
        {
            string result = value.Trim().Trim('"');
            while (IsWrapped(result))
            {
                result = result[1..^1].Trim().Trim('"');
            }

            return result;
        }

        static bool IsWrapped(string value)
        {
            if (value.Length < 2 || value[0] != '(' || value[^1] != ')')
            {
                return false;
            }

            int depth = 0;

            for (int i = 0; i < value.Length; i++)
            {
                char character = value[i];

                if (character == '(')
                {
                    depth++;
                }

                if (character == ')')
                {
                    depth--;

                    if (depth == 0)
                    {
                        return i == value.Length - 1;
                    }
                }
            }

            return false;
        }

        static int IndexOfTopLevel(string value, char target)
        {
            int depth = 0;
            bool inQuote = false;

            for (int i = 0; i < value.Length; i++)
            {
                char character = value[i];

                if (character == '"' && (i == 0 || value[i - 1] != '\\'))
                {
                    inQuote = !inQuote;

                    continue;
                }

                if (inQuote)
                {
                    continue;
                }

                if (character is '(' or '[' or '{' or '<')
                {
                    depth++;

                    continue;
                }

                if (character is ')' or ']' or '}' or '>')
                {
                    depth = Math.Max(0, depth - 1);

                    continue;
                }

                if (character == target && depth == 0)
                {
                    return i;
                }
            }

            return -1;
        }

        static bool IsIdentifier(string value)
        {
            if (value.Length == 0 || (!char.IsLetter(value[0]) && value[0] != '_'))
            {
                return false;
            }

            for (int i = 1; i < value.Length; i++)
            {
                if (!char.IsLetterOrDigit(value[i]) && value[i] != '_')
                {
                    return false;
                }
            }

            return true;
        }

        static bool IsInclusion(string value)
        {
            return value.Equals(Automatic, StringComparison.OrdinalIgnoreCase) ||
                   value.Equals(Manual, StringComparison.OrdinalIgnoreCase);
        }

        static bool IsTransientToken(string value)
        {
            return Matches(value, TransientKeys);
        }

        static bool IsFlagsToken(string value)
        {
            return Matches(value, FlagsKeys);
        }

        static bool IsTruthy(string value)
        {
            if (string.IsNullOrEmpty(value))
            {
                return true;
            }

            return value.Equals("true", StringComparison.OrdinalIgnoreCase) ||
                   value.Equals("1", StringComparison.OrdinalIgnoreCase);
        }

        static bool Matches(string value, string[] names)
        {
            foreach (string name in names)
            {
                if (value.Equals(name, StringComparison.OrdinalIgnoreCase))
                {
                    return true;
                }
            }

            return false;
        }

        static void Add(List<string> values, string value)
        {
            if (value.Length == 0 || values.Contains(value))
            {
                return;
            }

            values.Add(value);
        }
    }
}
