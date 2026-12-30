namespace Reflector
{
    record EnumeratorModel(string Name, int Value, string Alias = "")
    {
        public string Label(bool isAutomatic)
        {
            if (isAutomatic || string.IsNullOrWhiteSpace(Alias))
            {
                return Name;
            }

            return Alias;
        }
    }

    record EnumModel(string Name, List<EnumeratorModel> Enumerators, bool IsAutomatic = true, bool IsFlags = false);
    record ConstructorModel(List<string> ParamTypes);
    record PropertyModel(
        List<string> Names,
        string Group,
        string Description,
        bool IsTransient
    )
    {
        public string Name => Names.FirstOrDefault() ?? "";
    }

    record FunctionModel(
        PropertyModel Property,
        string ReturnType,
        List<string> ParamTypes,
        bool IsIterable,
        string ElementName,
        bool IsElementPointer,
        bool IsStatic
    )
    {
        public string Name => Property.Name;
    }

    record FieldModel(
        PropertyModel Property,
        string TypeName,
        bool IsPointer,
        bool IsIterable,
        string ElementName,
        bool IsElementPointer
    )
    {
        public string Name => Property.Name;
        public List<string> Names => Property.Names;
        public string Group => Property.Group;
        public string Description => Property.Description;
    }

    record TypeModel(
        string Kind,
        PropertyModel Property,
        List<ConstructorModel> Constructors,
        List<FunctionModel> Functions,
        List<FieldModel> Fields,
        List<string> Bases,
        List<FunctionModel> OwnFunctions,
        List<FieldModel> OwnFields,
        string Template = "",
        string Style = "",
        string Script = "",
        List<string>? Imports = null,
        string GridTag = ""
    )
    {
        public bool Resolved { get; set; } = false;

        public string Name => Property.Name;
        public List<string> Names => Property.Names;
        public string Group => Property.Group;
        public string Description => Property.Description;
        public bool HasGrid => !string.IsNullOrWhiteSpace(Template);
        public List<string> GridImports => Imports ?? [];
        public string XmlTag => string.IsNullOrWhiteSpace(GridTag) ? Name : GridTag;
    }
}
