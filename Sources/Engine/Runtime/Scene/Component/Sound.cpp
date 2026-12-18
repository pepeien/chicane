#include "Chicane/Runtime/Scene/Component/Sound.reflected.hpp"

#include "Chicane/Box.hpp"
#include "Chicane/Box/Engine.hpp"
#include "Chicane/Box/Sound.hpp"
#include "Chicane/Screech/Manager.hpp"

namespace Chicane
{
    CSound::CSound()
        : Component(),
          sound(),
          m_instance(),
          m_bIsLoaded(false)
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

        if (!m_bIsLoaded && !sound.isEmpty())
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
        sound       = inFilePath;
        m_bIsLoaded = false;

        if (inFilePath.isEmpty())
        {
            return;
        }

        Box::Engine*      box     = getBox();
        Screech::Manager* screech = getScreech();
        if (!box || !screech)
        {
            return;
        }

        if (const Box::Sound* asset = box->load<Box::Sound>(inFilePath))
        {
            m_instance.setData(asset->getData(), *screech);
            m_bIsLoaded = true;
        }
    }

    void CSound::play()
    {
        if (!m_bIsLoaded && !sound.isEmpty())
        {
            load(sound);
        }

        if (!m_bIsLoaded)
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
        m_bIsLoaded = false;
    }
}