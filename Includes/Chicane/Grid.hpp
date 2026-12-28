#pragma once

// Macros
#if defined(BUILD_SHARED)
    #if defined(_WIN32) || defined(__WIN32__) || defined(WIN32)
        #if defined(BUILD_EXPORT)
            #define CHICANE_GRID __declspec(dllexport)
        #else
            #define CHICANE_GRID __declspec(dllimport)
        #endif
    #elif defined(__GNUC__) || defined(__clang__)
        #define CHICANE_GRID __attribute__((visibility("default")))
    #else
        #define CHICANE_GRID
    #endif
#else
    #define CHICANE_GRID
#endif

#ifdef __clang__
    #define CH_GRID_TYPE(...) __attribute__((annotate("CH_GRID_TYPE:" #__VA_ARGS__)))
#else
    #define CH_GRID_TYPE(...)
#endif

namespace Chicane
{
    namespace Grid
    {
        // Ref Value
        static constexpr inline const char* REFERENCE_VALUE_OPENING = "{{";
        static constexpr inline const char* REFERENCE_VALUE_CLOSING = "}}";
        static constexpr inline const char* REFERENCE_OPENING       = REFERENCE_VALUE_OPENING;
        static constexpr inline const char* REFERENCE_CLOSING       = REFERENCE_VALUE_CLOSING;

        // Method
        static constexpr inline const char  METHOD_PARAMS_OPENING   = '(';
        static constexpr inline const char  METHOD_PARAMS_SEPARATOR = ',';
        static constexpr inline const char  METHOD_PARAMS_CLOSING   = ')';

        // Value attributes
        static constexpr inline const char* ID_ATTRIBUTE_NAME    = "id";
        static constexpr inline const char* CLASS_ATTRIBUTE_NAME = "class";
        static constexpr inline const char* ID_ATTRIBUTE         = ID_ATTRIBUTE_NAME;
        static constexpr inline const char* CLASS_ATTRIBUTE      = CLASS_ATTRIBUTE_NAME;
        static constexpr inline const char* STYLE_ATTRIBUTE      = "style";

        // Directives
        static constexpr inline const char* IF_DIRECTIVE  = "dir:if";
        static constexpr inline const char* FOR_DIRECTIVE = "dir:for";

        // Lifecycle attributes
        static constexpr inline const char* ON_TICK_ATTRIBUTE = "onTick";

        // List
        static constexpr inline const char* ITEMS_ATTRIBUTE_NAME       = "items";
        static constexpr inline const char* ITEM_GETTER_ATTRIBUTE_NAME = "itemGetter";
    }
}