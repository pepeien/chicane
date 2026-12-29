#pragma once

#include <memory>

#include <Chicane/Core/Event/Subscription.hpp>
#include <Chicane/Core/Window.hpp>
#include <Chicane/Core/Input/Keyboard/Button/Modifier.hpp>
#include <Chicane/Core/Math/Vec/Vec2.hpp>
#include <Chicane/Core/Reflection.hpp>
#include <Chicane/Core/String.hpp>
#include <Chicane/Core/Xml.hpp>
#include <Chicane/Grid/Component/Dock.hpp>
#include <Chicane/Grid/Component/Viewport.hpp>
#include <Chicane/Runtime/Controller.hpp>
#include <Chicane/Runtime/Scene/Object.hpp>

#include "Editor/UI/Component/Attributes/CoordinateSpace.hpp"
#include "Editor/UI/Component/Attributes/Field.hpp"
#include "Editor/UI/Component/Attributes/Group.hpp"

#include "Editor/UI/View/Home.hpp"

namespace Editor
{
    namespace Page
    {
        CH_TYPE(Type = (Manual), Alias = (Editor::Page::Viewport))
        class Viewport : public Chicane::Grid::Dock
        {
        public:
            CH_CONSTRUCTOR()
            Viewport(const Chicane::XmlNode& inNode);
            ~Viewport() override;

        protected:
            void onTick(float) override;

        public:
            CH_FUNCTION()
            void onViewportHover();

            CH_FUNCTION()
            void onViewportClick();

            CH_FUNCTION()
            void onViewportFocus();

            CH_FUNCTION()
            void onViewportBlur();

            CH_FUNCTION()
            void onGizmoTranslate();

            CH_FUNCTION()
            void onGizmoRotate();

            CH_FUNCTION()
            void onGizmoScale();

            CH_FUNCTION()
            void onSpawnActor();

            CH_FUNCTION()
            void onSpawnMesh();

            CH_FUNCTION()
            void onSpawn(Chicane::String inTypeName);

            CH_FUNCTION()
            void onExplorerFolder(Chicane::String inPath);

            CH_FUNCTION()
            void onExplorerAsset(Chicane::String inName);

            CH_FUNCTION()
            void onViewPreviewClose();

            CH_FUNCTION()
            void onAttributeCommit(Chicane::String inName, Chicane::String inValue);

            void clipCursor();
            void syncViewPreview(Chicane::Object* inItem);
            CoordinateSpace getCoordinateSpace() const;
            const Chicane::Vec2& cursor() const;

        private:
            bool isViewportAt(const Chicane::Vec2& inLocation) const;
            HomeView* home() const;
            Chicane::Object* subject() const;
            void pickAt(const Chicane::Vec2& inLocation);
            void selectFolder(const Chicane::String& inPath);
            void selectAsset(const Chicane::String& inName);
            void applyGizmo(const Chicane::String& inKind);
            Chicane::Grid::Viewport* gameViewport() const;
            void bindPlayCursor();
            void bindCursor();
            void unbindCursor();
            void bindInput(Chicane::Controller* inController);
            void refreshAttributes();
            void rebuildAttributes();
            void syncAttributeValues();
            void syncSessionView();
            const Chicane::ReflectionTypeInfo* selectedAttributeType() const;

        public:
            CH_FIELD()
            bool bIsViewPreviewOpen;

            CH_FIELD()
            bool bIsItemSelected;

            CH_FIELD()
            Chicane::String translateState;

            CH_FIELD()
            Chicane::String rotateState;

            CH_FIELD()
            Chicane::String scaleState;

            CH_FIELD()
            AttributeField::List attributeFields;

            CH_FIELD()
            AttributeGroup::List attributeGroups;

        private:
            bool                                   m_bIsLeft;
            Chicane::Object*                       m_previewSource;
            Chicane::Object*                       m_attributeItem;
            CoordinateSpace                        m_coordinateSpace;
            const Chicane::ReflectionTypeInfo*     m_attributesType;
            Chicane::Vec2                          m_cursor;
            Chicane::Input::KeyboardButtonModifier m_modifiers;
            std::shared_ptr<bool>                  m_bIsListening;
            Chicane::ControllerPawnSubscription    m_pawnSubscription;
            Chicane::WindowEventSubscription       m_windowSubscription;
        };

        Viewport* findViewport(Chicane::Grid::Component* inComponent);
    }
}
