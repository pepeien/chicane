#pragma once

#include <cstdint>

#include "Chicane/Core/Math/Vec/Vec2.hpp"
#include "Chicane/Core/Reflection.hpp"
#include "Chicane/Core/String.hpp"
#include "Chicane/Core/Xml.hpp"

#include "Chicane/Grid.hpp"
#include "Chicane/Grid/Component.hpp"
#include "Chicane/Grid/Component/Svg/Shape.hpp"
#include "Chicane/Grid/Component/Svg/ViewBox.hpp"

namespace Chicane
{
    namespace Grid
    {
        CH_TYPE(Manual)
        class CHICANE_GRID Svg : public Component
        {
        public:
            // File
            static constexpr inline const char* EXTENSION = ".svg";

            // Tag
            static constexpr inline const char* TAG_ID           = "Svg";
            static constexpr inline const char* SVG_TAG          = "svg";
            static constexpr inline const char* GROUP_TAG        = "g";
            static constexpr inline const char* GROUP_ALIAS      = "group";
            static constexpr inline const char* ANCHOR_TAG       = "a";
            static constexpr inline const char* PATH_TAG         = "path";
            static constexpr inline const char* CIRCLE_TAG       = "circle";
            static constexpr inline const char* ELLIPSE_TAG      = "ellipse";
            static constexpr inline const char* RECT_TAG         = "rect";
            static constexpr inline const char* LINE_TAG         = "line";
            static constexpr inline const char* POLYLINE_TAG     = "polyline";
            static constexpr inline const char* POLYGON_TAG      = "polygon";
            static constexpr inline const char* NAMESPACE_PREFIX = "svg";

            // Attributes
            static constexpr inline const char* WIDTH_ATTRIBUTE_NAME      = "width";
            static constexpr inline const char* HEIGHT_ATTRIBUTE_NAME     = "height";
            static constexpr inline const char* VIEWBOX_ATTRIBUTE_NAME    = "viewBox";
            static constexpr inline const char* D_ATTRIBUTE_NAME          = "d";
            static constexpr inline const char* CX_ATTRIBUTE_NAME         = "cx";
            static constexpr inline const char* CY_ATTRIBUTE_NAME         = "cy";
            static constexpr inline const char* R_ATTRIBUTE_NAME          = "r";
            static constexpr inline const char* RX_ATTRIBUTE_NAME         = "rx";
            static constexpr inline const char* RY_ATTRIBUTE_NAME         = "ry";
            static constexpr inline const char* X_ATTRIBUTE_NAME          = "x";
            static constexpr inline const char* Y_ATTRIBUTE_NAME          = "y";
            static constexpr inline const char* X1_ATTRIBUTE_NAME         = "x1";
            static constexpr inline const char* Y1_ATTRIBUTE_NAME         = "y1";
            static constexpr inline const char* X2_ATTRIBUTE_NAME         = "x2";
            static constexpr inline const char* Y2_ATTRIBUTE_NAME         = "y2";
            static constexpr inline const char* POINTS_ATTRIBUTE_NAME     = "points";
            static constexpr inline const char* DISPLAY_ATTRIBUTE_NAME    = "display";
            static constexpr inline const char* VISIBILITY_ATTRIBUTE_NAME = "visibility";
            static constexpr inline const char* DISPLAY_NONE              = "none";
            static constexpr inline const char* VISIBILITY_HIDDEN         = "hidden";
            static constexpr inline const char* TRANSFORM_MATRIX          = "matrix";
            static constexpr inline const char* TRANSFORM_TRANSLATE       = "translate";
            static constexpr inline const char* TRANSFORM_SCALE           = "scale";
            static constexpr inline const char* TRANSFORM_ROTATE          = "rotate";
            static constexpr inline const char* TRANSFORM_SKEW_X          = "skewx";
            static constexpr inline const char* TRANSFORM_SKEW_Y          = "skewy";

            // Values
            static constexpr inline const float UNSYNCED_SCALE            = -1.0f;
            static constexpr inline const int   NAMESPACE_PREFIX_LENGTH   = 3;
            static constexpr inline const int   BEZIER_SEGMENTS           = 8;
            static constexpr inline const int   MATRIX_PARAM_COUNT        = 6;
            static constexpr inline const int   ROTATE_ORIGIN_PARAM_COUNT = 3;
            static constexpr inline const int   MIN_CONTOUR_POINTS        = 2;
            static constexpr inline const int   MIN_CLOSED_POINTS         = 3;
            static constexpr inline const float MIN_LENGTH                = 1.0e-5f;
            static constexpr inline const float KAPPA                     = 0.5522847498f;
            static constexpr inline const float HALF                      = 0.5f;
            static constexpr inline const float CHANNEL_MAX               = 255.0f;
            static constexpr inline const float CONTROL_REFLECT           = 2.0f;
            static constexpr inline const float ARC_CUBIC_OFFSET          = 4.0f;
            static constexpr inline const float ARC_CUBIC_SCALE           = 3.0f;
            static constexpr inline const float HOMOGENEOUS               = 1.0f;

        public:
            CH_CONSTRUCTOR()
            Svg(const XmlNode& inNode);
            ~Svg() override;

        public:
            void refresh() override;
            bool isHitTarget() const override;

        protected:
            void onRefresh() override;
            void refreshSize() override;
            void refreshPosition() override;

        protected:
            void refreshPeripherals();
            void invalidateGeometry();

        private:
            void applySizeAttributes();
            void rebuildShapes();
            void syncShapes();
            SvgShape* acquireShape(std::size_t inIndex);

        private:
            Vec2                   m_intrinsic;
            SvgViewBox             m_viewBox;
            String                 m_signature;
            Vec2                   m_syncedSize;
            Vec2                   m_syncedPosition;
            float                  m_syncedScale;
            std::uint64_t          m_tessVersion;
            std::vector<SvgShape*> m_shapes;
        };
    }
}
