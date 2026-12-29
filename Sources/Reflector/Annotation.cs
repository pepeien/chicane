using System;

namespace Reflector
{
    enum Annotation
    {
        // Enum
        [StringValue("CH_ENUM")]
        Enum,
        [StringValue("CH_ENUMERATOR")]
        Enumerator,

        // Ty[es]
        [StringValue("CH_TYPE")]
        Type,
        [StringValue("CH_CONSTRUCTOR")]
        Constructor,
        [StringValue("CH_FUNCTION")]
        Function,
        [StringValue("CH_FIELD")]
        Field,

        // Grid
        [StringValue("CH_GRID_TYPE")]
        GridType,

        [StringValue("Undefined")]
        Undefined
    }

    enum AnnotationInclusion
    {
        [StringValue("Automatic")]
        Automatic,
        [StringValue("Manual")]
        Manual,
    }

    enum AnnotationParam
    {
        [StringValue("Type")]
        Type,
        [StringValue("Alias")]
        Alias,
        [StringValue("Group")]
        Group,
        [StringValue("Description")]
        Description,
        [StringValue("Transient")]
        Transient,
        [StringValue("Flags")]
        Flags,
    }
}
