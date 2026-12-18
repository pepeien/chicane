#pragma once

#include <atomic>
#include <cstdint>
#include <vector>

#include <Chicane/Core/FileSystem.hpp>
#include <Chicane/Runtime/Scene.hpp>

#include "Preview/Scene/Phase.hpp"

class PreviewScene : public Chicane::Scene
{
private:
    static void sEnsurePresentable();

public:
    explicit PreviewScene(const std::vector<Chicane::FileSystem::Path>& inAssets);
    ~PreviewScene() override;

public:
    void onLoad() override;
    void onTick(float inDeltaTime) override;

public:
    void onFrame();

private:
    void loadCurrent();

private:
    bool                                   m_bIsCameraActive;
    std::vector<Chicane::FileSystem::Path> m_assets;
    std::size_t                            m_index;
    std::atomic<std::uint32_t>             m_frames;
    std::atomic<PreviewScenePhase>         m_phase;
};
