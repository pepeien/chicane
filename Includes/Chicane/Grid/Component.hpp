#pragma once

#include <any>
#include <cstdint>
#include <functional>
#include <memory>
#include <stdexcept>
#include <vector>
#include <type_traits>
#include <typeinfo>
#include <unordered_map>

#include "Chicane/Core/Event/Observable.hpp"
#include "Chicane/Core/Event/Subscription.hpp"
#include "Chicane/Core/FileSystem.hpp"
#include "Chicane/Core/Math/Bounds/2D.hpp"
#include "Chicane/Core/Math/Mat/Mat3.hpp"
#include "Chicane/Core/Math/Vec/Vec2.hpp"
#include "Chicane/Core/Math/Vec/Vec4.hpp"
#include "Chicane/Core/Reflection.hpp"
#include "Chicane/Core/Reflection/Type/Field/Acessor.hpp"
#include "Chicane/Core/Reflection/Type/Field/Info.hpp"
#include "Chicane/Core/Reflection/Type/Method.hpp"
#include "Chicane/Core/Reflection/Type/Registry.hpp"
#include "Chicane/Core/Serializable.hpp"
#include "Chicane/Core/String.hpp"
#include "Chicane/Core/Window/Event.hpp"
#include "Chicane/Core/Xml.hpp"

#include "Chicane/Grid.hpp"
#include "Chicane/Grid/Animatable.hpp"
#include "Chicane/Grid/Component/ClassList.hpp"
#include "Chicane/Grid/Component/Dirty.hpp"
#include "Chicane/Grid/Component/DrawCache.hpp"
#include "Chicane/Grid/Component/PaintContext.hpp"
#include "Chicane/Grid/Component/Status.hpp"
#include "Chicane/Grid/Primitive.hpp"
#include "Chicane/Grid/Style.hpp"
#include "Chicane/Grid/Style/File.hpp"
#include "Chicane/Grid/Style/Keyframe.hpp"

namespace Chicane
{
    namespace Box
    {
        class Engine;
    }

    namespace Grid
    {
        class ComponentScript;

        CH_TYPE(Manual)
        class CHICANE_GRID Component : public Animatable, public Serializable
        {
        public:
            using Directive  = std::function<void(const String&)>;
            using Directives = std::unordered_map<String, Directive>;
            using Variables  = std::unordered_map<String, ReflectionFieldAccessor>;
            using Imports    = std::unordered_map<String, const ReflectionTypeInfo*>;

        public:
            // Directive
            static constexpr inline const char* IF_DIRECTIVE_KEYWORD  = "dir:if";
            static constexpr inline const char* FOR_DIRECTIVE_KEYWORD = "dir:for";

            // Property
            static constexpr inline const char* CONTENT_TAG_ID                = "Content";
            static constexpr inline const char* CONTENT_SELECT_ATTRIBUTE_NAME = "select";

            static constexpr inline const char* EVENT_KEYWORD = "$event";

            static constexpr inline const char* ON_HOVER_ATTRIBUTE_NAME    = "onHover";
            static constexpr inline const char* ON_LEAVE_ATTRIBUTE_NAME    = "onLeave";
            static constexpr inline const char* ON_CLICK_ATTRIBUTE_NAME    = "onClick";
            static constexpr inline const char* ON_FOCUS_ATTRIBUTE_NAME    = "onFocus";
            static constexpr inline const char* ON_BLUR_ATTRIBUTE_NAME     = "onBlur";
            static constexpr inline const char* ON_DRAG_ATTRIBUTE_NAME     = "onDrag";
            static constexpr inline const char* ON_DRAG_END_ATTRIBUTE_NAME = "onDragEnd";
            static constexpr inline const char* FOCUSABLE_ATTRIBUTE_NAME   = "focusable";

            static constexpr inline const char* STYLE_ATTRIBUTE_NAME = "style";

        public:
            static Component* sCreate(const XmlNode& inNode);
            static Component* sCreate(const FileSystem::Path& inTemplate);

            static bool sIsContentSlot(const XmlNode& inNode);

        public:
            CH_CONSTRUCTOR()
            Component(const XmlNode& inNode);

            CH_CONSTRUCTOR()
            Component(const String& inTag);

            virtual ~Component();

        protected:
            bool canPlayAnimation() const override;
            const StyleKeyframe::List* findKeyframes(const String& inName) const override;
            Drift::Clip makeAnimationClip(const StyleKeyframe::List& inKeyframes) const override;

        public:
            // Status
            virtual bool isDrawable() const;
            virtual bool isFocusable() const;

            // Event
            virtual bool onEvent(const WindowEvent& inEvent);

            // Lifecycle
            virtual void tick(float inDelta);
            virtual void refresh();

            // Depth
            virtual float getDepth() const;

            // Draw
            virtual Vec2 getDrawPosition() const;
            virtual Vec2 getTransformPivot() const;

            // Scroll
            virtual Vec2 getScrollOffset() const;
            virtual Vec2 getScrollBarGutter() const;

        protected:
            // Lifecycle hooks
            virtual void onTick(float inDeltaTime) { return; }
            virtual void onRefresh() { return; }
            virtual void onAdoption(Component* inChild) { return; }
            virtual void onAdopted(Component* inParent) { return; }

            // Mouse Events
            virtual void onHover() { return; }
            virtual void onLeave() { return; }
            virtual void onClick() { return; }
            virtual void onFocus() { return; }
            virtual void onBlur() { return; }
            virtual void onDrag() { return; }
            virtual void onDragEnd() { return; }

            // Refresh Events
            virtual void refreshPrimitive() { return; }
            virtual void refreshStyleRuleset();
            virtual void refreshSize();
            virtual void refreshPosition();

        public:
            CH_FUNCTION()
            bool isVisible() const;

            CH_FUNCTION()
            String getClassName() const;

            CH_FUNCTION()
            void setClassName(const String& inValue);

            CH_FUNCTION()
            void addClassName(const String& inValue);

        public:
            // Checkers
            bool isRoot() const;
            bool isDisplayable() const;
            bool isSolid() const;
            bool isHovered() const;
            bool isFocused() const;
            bool isDragging() const;
            bool isCulled() const;
            bool isSelected() const;
            bool escapesOverflow() const;
            void setEscapesOverflow(bool bInShouldEscapeOverflow);

            ComponentStatus getStatus() const;
            bool hasStatus(ComponentStatus inStatus) const;

            bool hasFlag(ComponentDirty inFlag) const;
            void setFlag(ComponentDirty inFlag, bool bInIsEnabled = true);

            bool canAdopt(Component* inComponent) const;

            // Mouse Events
            void hover();
            void leave();
            void click();
            void focus();
            void blur();
            void drag();
            void endDrag();

            void setHovered(bool bInIsHovered, bool bInShouldInvalidateSubtree = true);
            void setFocused(bool bInIsFocused, bool bInShouldInvalidateSubtree = true);
            void setDragging(bool bInIsDragging, bool bInShouldInvalidateSubtree = true);
            void setCulled(bool bInIsCulled);
            void setSelected(bool bInIsSelected, bool bInShouldInvalidateSubtree = true);

            // Properties
            const String& getTag() const;

            String getId() const;
            void setId(const String& inValue);

            ClassList& getClassList();
            const ClassList& getClassList() const;
            void setClassList(const ClassList& inValue);

            template <typename T, typename... Args>
            inline void addClassName(T inFirst, Args... inRest)
            {
                classList.add(inFirst, inRest...);
            }

            // Directive
            void refreshDirectives();
            void runDirective(const String& inKey, const String& inValue);
            void setDirective(const String& inKey, const Directive& inValue);

            // Style
            bool hasStyleFile() const;
            const StyleFile* getStyleFile() const;
            void setStyleFile(StyleFile* inSource);
            void importStyleFile(const FileSystem::Path& inValue);
            void addStyleRuleset(const StyleRuleset::List& inSources);
            void addStyleProperties(const StyleRuleset::Properties& inSource);

            const Style& getStyle() const;
            float getOpacity() const;
            float getFilterBlur() const;
            const String& getStyleVariable(const String& inName) const;
            void refreshStyleSubtree();

            bool hasLocalSelector(const String& inValue) const;
            bool hasSelector(const String& inValue) const;
            bool matchesCompiledSelector(const StyleCompiledSelector& inSelector) const;
            bool matchesCompiledPart(const StyleSelectorPart& inPart) const;

            // Reference
            ReflectionFieldAccessor getField(const String& inId) const;
            ReflectionTypeMethod getMethod(const String& inId) const;

            // Hierarchy
            bool hasRoot() const;
            Component* getRoot() const;
            void setRoot(Component* inComponent);
            Box::Engine* getBox() const;

            bool hasParent() const;
            Component* getParent() const;
            void setParent(Component* inComponent);

            const Component* getContainingBlock() const;

            bool hasNeighbours() const;
            Component* getNeighbour(int inJumps) const;

            bool hasChildren() const;
            const std::vector<Component*>& getChildren() const;

            // Hiearchy
            const std::vector<Component*>& getPaintChildren() const;

            std::vector<Component*> getChildrenFlat() const;
            void appendChildrenFlat(std::vector<Component*>& outChildren) const;

            void markStyleDirty();
            void markLayoutDirty();
            void markStyleDirtySubtree();
            void markLayoutDirtySubtree();
            void markPaintDirty();
            void markPaintDirtySubtree();

            bool consumeCommandsDirty();

            void paint(const ComponentPaintContext& inContext);
            Component* getHitAt(const Vec2& inLocation) const;
            bool containsPoint(const Vec2& inLocation) const;
            bool containsNode(const Component* inNode) const;
            bool broadcastEvent(const WindowEvent& inEvent);
            bool bubbleEvent(const WindowEvent& inEvent, const Vec2& inLocation);
            void addChildren(const XmlNode& inNode);
            void addChild(Component* inComponent, std::size_t inIndex = SIZE_MAX);
            void releaseChild(Component* inComponent);
            void removeChild(Component* inComponent);

            Vec2 getChildrenContentSizeBlock() const;
            Vec2 getChildrenContentSizeFlex() const;
            Vec2 getChildrenContentSizeFromOrigin(float inOriginX, float inOriginY) const;
            Vec2 getChildrenContentSize() const;
            Vec2 getChildIntrinsicSize(const Component* inChild) const;

            // Positioning
            const Vec2& getSize() const;
            Vec2 getContentSize() const;
            Vec2 getInnerLayoutSize() const;
            Vec2 getBorderSize() const;
            Vec2 getRemainingContentSize() const;
            Vec2 getRemainingContentSize(const Component* inChild) const;
            float getTrailingMainSize(const Component* inChild) const;
            int countTrailingMainAutoMargins(const Component* inChild) const;
            void addSize(const Vec2& inValue);
            void addSize(float inWidth, float inHeight);
            void setSize(const Vec2& inValue);
            void setSize(float inWidth, float inHeight);

            const Vec2& getScale() const;
            void setScale(const Vec2& inValue);
            void setScale(float inX, float inY);

            const Vec2& getOffset() const;
            void setOffset(const Vec2& inValue);
            void setOffset(float inX, float inY);
            Vec2 getVisualCenter() const;

            const Vec2& getPosition() const;
            void addPosition(const Vec2& inValue);
            void addPosition(float inX, float inY);
            void setPosition(const Vec2& inValue);
            void setPosition(float inX, float inY);

            const Mat3& getPaintMatrix() const;

            const Vec2& getCursor() const;
            void addCursor(const Vec2& inValue);
            void addCursor(float inX, float inY);
            void setCursor(const Vec2& inValue);
            void setCursor(float inX, float inY);

            // Collision
            const Bounds2D& getBounds() const;
            const Bounds2D& getDrawBounds() const;
            const Bounds2D& getOverflowClip() const;
            void getOverflowRoundClips(
                Vec4& outFirst,
                Vec4& outFirstRadiusX,
                Vec4& outFirstRadiusY,
                Vec4& outSecond,
                Vec4& outSecondRadiusX,
                Vec4& outSecondRadiusY
            ) const;
            void getPaintRadius(Vec4& outRadiusX, Vec4& outRadiusY) const;

            // Draw
            bool hasPrimitive() const;
            const Primitive& getPrimitive() const;
            void clearPrimitive();
            void setPrimitive(const Primitive& inPrimitive);

            // Parsing
            String parseText(const String& inValue) const;

        protected:
            void onClassListChanged();

            template <typename T>
            inline void import()
            {
                static_assert(std::is_base_of<Component, T>::value, "import requires a Grid::Component subclass");

                const ReflectionTypeInfo* type = ReflectionTypeRegistry::sInstance().find(typeid(T));
                if (!type)
                {
                    throw std::runtime_error("Grid component is not reflected");
                }

                const String prefix = "Chicane::Grid::";

                for (const String& name : type->getNames())
                {
                    String selector = name;
                    if (selector.startsWith(prefix))
                    {
                        selector = selector.substr(prefix.size());
                    }

                    if (!selector.isEmpty())
                    {
                        m_imports.insert_or_assign(selector, type);
                    }
                }
            }

            void load(const FileSystem::Path& inTemplate, const FileSystem::Path& inStyle = {});

        public:
            bool callScript(const String& inName, const std::vector<String>& inArgs = {}) const;
            void releaseScript();

        protected:
            void addProjectedContent(const XmlNode& inSlot);

            void refreshClassName();
            void refreshId();
            void refreshStyle();
            void refreshBounds();
            void resetFlowCursor();
            void reflowChildPositions();

            bool isReference(const String& inValue) const;
            String parseReference(const String& inValue) const;
            String parseMethod(const String& inValue) const;

            void addVariable(const String& inId, const ReflectionFieldAccessor& inValue);

            Component* cloneTemplate() const;
            const ReflectionTypeInfo* findImported(const String& inSelector) const;
            void syncForLoop(
                const String& inVariableId, const ReflectionFieldAccessor& inAccessor, const void* inInstance
            );

            bool isMethod(const String& inValue) const;
            ReflectionTypeMethod getMethod(const String& inId, const Component* inParamContext) const;
            void populateMethodParams(ReflectionTypeMethod& outMethod, const String& inSignature) const;
            std::vector<String> splitMethodParams(const String& inValue) const;

            bool isCulledByAncestor() const;
            bool adoptChild(Component* inComponent, std::size_t inIndex = SIZE_MAX);
            void rebuildPaintChildren();
            bool hideIfDirective();

            void replayAnimations();

            Mat3 computeLocalPaintMatrix(const StyleTransform& inTransform) const;

            void paintRadius(const std::vector<const Component*>& inRoundedAncestors);
            void paintRoundClips(const std::vector<const Component*>& inRoundedAncestors);

            void setPeripherals(const std::vector<Component*>& inPeripherals);

        public:
            CH_FIELD()
            Style style;

            CH_FIELD()
            ClassList classList;

        protected:
            // Properties
            String                           m_tag;
            String                           m_id;
            ClassList::ChangesSubscription   m_classListSubscription;

            // Status
            ComponentStatus                  m_status;
            ComponentDirty                   m_flags;
            bool                             m_bIsDescendantPaintDirty;
            bool                             m_bIsCommandsDirty;

            // Hash
            String                           m_live;
            std::uint64_t                    m_liveHash;

            // Modifier
            Directives                       m_directives;

            // Runtime
            Variables                        m_variables;

            // Style
            StyleFile::Variables             m_styleVariables;
            StyleFile*                       m_styleFile;
            std::unique_ptr<StyleFile>       m_styles;
            bool                             m_bHasOwnStyle;

            // Imports
            Imports                          m_imports;
            Component*                       m_importOwner;

            // Hierarchy
            Component*                       m_root;
            Component*                       m_parent;
            std::vector<Component*>          m_children;
            std::vector<Component*>          m_peripherals;
            std::vector<Component*>          m_paintChildren;

            // Position
            Vec2                             m_size;
            Vec2                             m_scale;
            Vec2                             m_offset;
            Vec2                             m_cursor;
            float                            m_scratch;
            Vec2                             m_layoutParentSize;
            float                            m_layoutParentFontSize;
            bool                             m_bShouldDeferFlowPosition;
            bool                             m_bIsFlowDirty;

            // Draw
            Primitive                        m_primitive;
            DrawCache                        m_draw;

            // For-loop
            std::vector<Component*>          m_forInstances;
            String                           m_forVariable;
            std::any                         m_forSource;

            // Script
            std::unique_ptr<ComponentScript> m_script;

        private:
            void publishPaintDirty();
            void sealPaintDirty();
            void loadScript(const FileSystem::Path& inTemplate);
        };
    }
}
