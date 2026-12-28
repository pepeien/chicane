using System;

namespace Reflector
{
    enum Annotation
    {
        [StringValue("CH_ENUM")]
        Enum,
        [StringValue("CH_TYPE")]
        Type,
        [StringValue("CH_GRID_TYPE")]
        GridType,
        [StringValue("CH_CONSTRUCTOR")]
        Constructor,
        [StringValue("CH_FUNCTION")]
        Function,
        [StringValue("CH_FIELD")]
        Field,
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
    }
}
