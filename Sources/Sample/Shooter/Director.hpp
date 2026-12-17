#pragma once

#include <cstdint>
#include <functional>

#include <Chicane/Core/Event/Observable.hpp>
#include <Chicane/Core/Event/Subscription.hpp>
#include <Chicane/Core/Reflection.hpp>
#include <Chicane/Runtime/Scene/Director.hpp>

#include "Sample/Export.hpp"

CH_TYPE(Type = (Manual), Alias = (ShooterDirector))
class CHICANE_SAMPLE_API ShooterDirector : public Chicane::Director
{
public:
    CH_CONSTRUCTOR()
    ShooterDirector();

    ~ShooterDirector() override;

public:
    void play() override;
    void stop() override;

    Chicane::String sessionView() const override;
    void onSessionPresented() override;

    std::uint32_t getScore() const;
    void incrementScore(std::uint32_t inScore);

    Chicane::EventSubscription<std::uint32_t> watchScore(std::function<void(std::uint32_t)> inNext);

    std::uint32_t getMaxScore() const;
    bool didReachMaxScore() const;

    void publishScore();

protected:
    void onAttached() override;

private:
    void beginMatch();
    void spawnApples();
    void possessPlayer();
    void releasePlayer();
    void focusWindow();
    void blurWindow();
    void configureWorld();

private:
    std::uint32_t                                 m_score;
    std::uint32_t                                 m_maxScore;
    Chicane::EventObservable<std::uint32_t>       m_scoreObservable;
    std::uint64_t                                 m_restartToken;
};
