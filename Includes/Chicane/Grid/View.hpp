#pragma once

#include <memory>
#include <typeinfo>
#include <vector>

#include "Chicane/Box/Engine.hpp"
#include "Chicane/Core/FileSystem.hpp"
#include "Chicane/Core/Math/Bounds/2D.hpp"
#include "Chicane/Core/Math/Vec/Vec2.hpp"
#include "Chicane/Core/Script/Event.hpp"
#include "Chicane/Core/String.hpp"
#include "Chicane/Core/Window/Cursor.hpp"
#include "Chicane/Core/Window/Event.hpp"
#include "Chicane/Core/Xml.hpp"

#include "Chicane/Grid.hpp"
#include "Chicane/Grid/Component/Container.hpp"
#include "Chicane/Grid/Component/View/Interaction.hpp"
#include "Chicane/Grid/Dirty.hpp"
#include "Chicane/Grid/Display.hpp"
#include "Chicane/Grid/Document.hpp"
#include "Chicane/Grid/Frame.hpp"
#include "Chicane/Grid/Node.hpp"
#include "Chicane/Grid/Program.hpp"
#include "Chicane/Grid/Route.hpp"
#include "Chicane/Grid/Style/Computed.hpp"

namespace Chicane
{
    class Instance;

    namespace Grid
    {
        class CHICANE_GRID View : public Container
        {
        public:
            View();
            explicit View(Chicane::Box::Engine* inBox);
            virtual ~View();

            View(const View&)            = delete;
            View& operator=(const View&) = delete;

        public:
            void load();
            void load(const FileSystem::Path& inGrid, const FileSystem::Path& inDecal);
            void spawn() override;
            void loadSource(const String& inGridXml, const String& inDecal);
            void import(const FileSystem::Path& inGrid, const FileSystem::Path& inDecal);
            void importUi();
            void include(const String& inTag, const FileSystem::Path& inGrid, const FileSystem::Path& inDecal);
            void includeSource(const String& inTag, const String& inGridXml);

            void setSize(Vec2 inSize);
            const Vec2& getSize() const;

            void set(const String& inKey, const String& inValue);
            void setList(const String& inKey, const std::vector<String>& inValues);

            void setBox(Chicane::Box::Engine* inBox);
            Chicane::Box::Engine* getBox() const;
            void setInstance(Instance* inInstance);
            Instance* getInstance() const;

            void bindHost(const void* inInstance, const std::type_info& inType);

            template <typename T>
            void bindHost(const T* inInstance)
            {
                bindHost(static_cast<const void*>(inInstance), typeid(T));
            }

            void invalidate(Dirty inBits);
            void setClassToken(const String& inClass, const String& inToken, bool bOn);
            void setText(const String& inClass, const String& inText);
            bool consumeDisplayDirty();
            bool consumeCommandsDirty();

            virtual void tick();
            virtual void tick(float inDelta);
            virtual void onTick(float inDelta);
            virtual void pumpEvents();
            virtual void post(const WindowEvent& inEvent);
            virtual void enqueueFromScene(const Script::Event& inEvent);
            void setAdvanceTicks(bool bInAdvanceTicks);

            WindowCursor getPointer() const;
            const Vec2& getCursor() const;
            NodeId hovered() const;
            bool isTagHovered(const String& inTag) const;
            Bounds2D boundsOf(const String& inTag) const;

            Component* getHitAt(const Vec2& inLocation) const;
            void focusOn(Component* inComponent);

            void addRoute(const Route& inRoute);
            void navigate(const String& inPath);
            const String& getRoute() const;
            const Route* findRoute(const String& inPath) const;

            NodeId root() const;
            Node node(NodeId inId);
            Document& document();
            const Document& document() const;
            const Frame& frame() const;
            const DisplayList& display() const;
            const Program& program() const;
            const String& flag() const;

        private:
            void reset();
            void compileRoot(const XmlNode& inRoot);
            void mergeDecal(const FileSystem::Path& inDecal);
            void build(const XmlNode& inRoot, const FileSystem::Path& inDecal);
            void rebuildRoutes();
            void enqueueEvent(const WindowEvent& inEvent);
            void dispatchEvent(const ViewInputQueueEvent& inEvent);

            void invokeHost(const String& inExpression, NodeId inId);
            void dismissWindow(NodeId inId);
            bool isHitTarget(NodeId inId) const;
            NodeId hitTest(NodeId inId, const Vec2& inLocation) const;
            bool hasAttr(NodeId inId, const String& inName) const;

        private:
            Document              m_document;
            Frame                 m_frame;
            Program               m_program;
            NodeId                m_root;

            Chicane::Box::Engine* m_box;
            Instance*             m_instance;

            ViewInteraction       m_ui;

            bool                  m_bDisplayDirty;
            bool                  m_bAdvanceTicks;

            std::vector<Route>    m_routes;
            String                m_route;

            Vec2                  m_pointer;
            NodeId                m_hovered;

            float                 m_tickDelta = 0.0f;
        };
    }
}
