#pragma once

#include "Chicane/Core/String.hpp"

#include "Chicane/Grid.hpp"

namespace Chicane
{
    namespace Grid
    {
        struct CHICANE_GRID SvgScanner
        {
        public:
            SvgScanner();
            SvgScanner(const String& inValue);

        public:
            bool done();
            bool hasNumber();
            bool flag();
            void skip();
            float number();
            char command();

        public:
            const char* p;
            const char* end;
        };
    }
}
