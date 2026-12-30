#include "Chicane/Runtime/Scene/Component/Sound.reflected.hpp"

#include "Chicane/Box.hpp"
#include "Chicane/Box/Engine.hpp"
#include "Chicane/Box/Sound.hpp"
#include "Chicane/Screech/Engine.hpp"

namespace Chicane
{
    CSound::CSound()
        : Component(),
          sound(),
          m_instance(),
          m_flags(SoundComponentFlags::None)
    {
        applyDefaultBounds();
    }

    void CSound::onAttachment(Object* inParent)
    {
        if (!inParent)
        {
            return;
        }

        inParent->addBounds(getBounds());

        if (!has(m_flags, SoundComponentFlags::Loaded) && !sound.isEmpty())
        {
            load(sound);
        }
    }

    void CSound::onPropertyEdited(const String& inName)
    {
        if (inName.equals(SOUND_ATTRIBUTE_NAME))
        {
            load(sound);
        }
    }

    void CSound::load(const FileSystem::Path& inFilePath)
    {
        sound = inFilePath;
        m_flags &= ~SoundComponentFlags::Loaded;

        if (inFilePath.isEmpty())
        {
            return;
        }

        Box::Engine*     box     = getBox();
        Screech::Engine* screech = getScreech();

        if (!box || !screech)
        {
            return;
        }

        if (const Box::Sound* asset = box->load<Box::Sound>(inFilePath))
        {
            m_instance.setData(asset->getData(), *screech);

            m_flags |= SoundComponentFlags::Loaded;
        }
    }

    void CSound::play()
    {
        if (!has(m_flags, SoundComponentFlags::Loaded) && !sound.isEmpty())
        {
            load(sound);
        }

        if (!has(m_flags, SoundComponentFlags::Loaded))
        {
            return;
        }

        m_instance.play();
    }

    void CSound::stop()
    {
        m_instance.stop();
    }

    void CSound::onUnload()
    {
        m_instance.shutdown();

        m_flags &= ~SoundComponentFlags::Loaded;
    }
}