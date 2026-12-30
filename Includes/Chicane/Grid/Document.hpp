#pragma once

#include <cstdint>
#include <typeinfo>
#include <unordered_map>
#include <vector>

#include "Chicane/Core/FileSystem.hpp"
#include "Chicane/Core/String.hpp"

#include "Chicane/Grid.hpp"
#include "Chicane/Grid/Attr.hpp"
#include "Chicane/Grid/Factory.hpp"
#include "Chicane/Grid/Frame.hpp"
#include "Chicane/Grid/Glyph/Run.hpp"
#include "Chicane/Grid/Include.hpp"
#include "Chicane/Grid/Kind.hpp"
#include "Chicane/Grid/Node.hpp"
#include "Chicane/Grid/Repeat.hpp"
#include "Chicane/Grid/Watch.hpp"

namespace Chicane
{
    namespace Grid
    {
        class Component;

        class CHICANE_GRID Document
        {
        public:
            static constexpr inline const char* EXTENSION = ".grid";

        public:
            static void registerType(const String& inTag, Factory inFactory);

            static void registerInclude(
                const String& inTag, const FileSystem::Path& inGrid, const FileSystem::Path& inDecal
            );
            static void registerIncludeSource(const String& inTag, const String& inGridXml);
            static const Include* findInclude(const String& inTag);
            static Include* findIncludeMut(const String& inTag);

        public:
            Document();

        public:
            void reset();
            void grow(std::uint32_t inSize);
            NodeId create(Frame& outFrame, const String& inTag);
            void destroyTree(Frame& outFrame, NodeId inId);
            void applyFactory(NodeId inId);
            Node handle(NodeId inId);

            String lookup(NodeId inId, const String& inKey, const Frame& inFrame) const;
            const std::vector<String>* list(const String& inKey) const;
            void set(const String& inKey, const String& inValue);
            void setList(const String& inKey, const std::vector<String>& inValues);

            void bindHost(const void* inInstance, const std::type_info& inType);

            template <typename T>
            void bindHost(const T* inInstance)
            {
                bindHost(static_cast<const void*>(inInstance), typeid(T));
            }

            AttrKey intern(const String& inName);
            AttrKey findKey(const String& inName) const;
            const String& keyName(AttrKey inKey) const;
            String attr(NodeId inId, const String& inName) const;
            String attr(NodeId inId, AttrKey inKey) const;
            void setAttr(NodeId inId, AttrKey inKey, const String& inValue, bool bRaw);
            void assignAttrs(NodeId inId, const std::unordered_map<String, String>& inAttrs);
            void addWatch(NodeId inId, WatchSlot inSlot, AttrKey inKey, const String& inSource);
            bool hasClass(NodeId inId, const String& inClass) const;
            void setClassToken(NodeId inId, const String& inToken, bool bOn);

        public:
            std::vector<Kind>                                              kind;
            std::vector<String>                                            tag;
            std::vector<String>                                            elementId;
            std::vector<String>                                            className;

            std::vector<std::vector<Attr>>                                 rawAttrs;
            std::vector<std::vector<Attr>>                                 boundAttrs;

            std::vector<String>                                            rawText;
            std::vector<String>                                            boundText;
            std::vector<String>                                            dirIf;

            std::vector<GlyphRun>                                          glyphs;

            std::vector<std::vector<Watch>>                                watches;
            std::vector<std::uint8_t>                                      grafted;
            std::vector<Component*>                                        hosts;
            std::vector<NodeId>                                            watchNodes;

            std::unordered_map<NodeId, Repeat>                             repeats;
            std::unordered_map<NodeId, std::unordered_map<String, String>> locals;

            std::unordered_map<String, String>                             properties;
            std::unordered_map<String, std::vector<String>>                lists;

            String                                                         flagSource;

            const void*                                                    hostInstance = nullptr;
            const void*                                                    hostType     = nullptr;

            std::vector<FileSystem::Path>                                  extraDecals;

            AttrKey                                                        idKey      = 0;
            AttrKey                                                        classKey   = 0;
            AttrKey                                                        styleKey   = 0;
            AttrKey                                                        isOpenKey  = 0;
            AttrKey                                                        onClickKey = 0;
            AttrKey                                                        targetKey  = 0;

        private:
            void resetNode(NodeId inId);

            static const Attr* findAttr(const std::vector<Attr>& inList, AttrKey inKey);
            static Attr* findAttr(std::vector<Attr>& inList, AttrKey inKey);

            static std::unordered_map<String, Factory>& factories();
            static std::unordered_map<String, Include>& includes();

        private:
            std::unordered_map<String, AttrKey> m_names;
            std::vector<String>                 m_keys;
        };
    }
}
