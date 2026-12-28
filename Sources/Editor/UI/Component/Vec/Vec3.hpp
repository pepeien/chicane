#pragma once

#include <Chicane/Core/Math/Vec/Vec3.hpp>
#include <Chicane/Core/Reflection.hpp>
#include <Chicane/Core/Xml.hpp>
#include <Chicane/Grid/Component/Container.hpp>

namespace Editor
{
    CH_GRID_TYPE(
        Template = "Assets/Editor/UI/Components/Vec/Vec3/Index.grid",
        Style    = "Assets/Editor/UI/Components/Vec/Vec3/Index.decal",
        Alias    = (Editor::Vec3)
    )
    class Vec3 : public Chicane::Grid::Container
    {
    public:
        static constexpr inline const char* VALUE_ATTRIBUTE_NAME    = "value";
        static constexpr inline const char* ON_INPUT_ATTRIBUTE_NAME = "onInput";

    public:
        CH_CONSTRUCTOR()
        Vec3(const Chicane::XmlNode& inNode);

    protected:
        void onTick(float inDeltaTime) override;

    public:
        CH_FUNCTION()
        void commit();

    private:
        bool isEditing() const;
        bool resolveBinding(Chicane::ReflectionFieldAccessor& outAccessor, void*& outInstance);
        void refreshValue();
        void applyValue();
        void emitInput();

    public:
        CH_FIELD()
        Chicane::Vec3 value;
    };
}
