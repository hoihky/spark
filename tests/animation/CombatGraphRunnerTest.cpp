#include <gtest/gtest.h>

#include "afire/animation/combat/CombatActionKind.hpp"
#include "afire/animation/combat/CombatActionSpec.hpp"
#include "afire/animation/combat/CombatGraphRunner.hpp"
#include "afire/animation/combat/CombatPhaseKind.hpp"
#include "afire/animation/LocomotionClipSet.hpp"

TEST(CombatGraphRunner, StaggerDoesNotInterruptAttackWindup) {
    Afire::CombatGraphRunner runner{};

    Afire::CombatActionSpec attack{};
    attack.SetKind(Afire::CombatActionKind{Afire::CombatActionKind::Value::Attack});
    attack.SetClipIndex(1);
    attack.SetInterruptPriority(1);
    runner.RegisterAction(attack);

    Afire::CombatActionSpec stagger{};
    stagger.SetKind(Afire::CombatActionKind{Afire::CombatActionKind::Value::Stagger});
    stagger.SetClipIndex(2);
    stagger.SetInterruptPriority(3);
    runner.RegisterAction(stagger);

    EXPECT_TRUE(runner.Request(Afire::CombatActionKind{Afire::CombatActionKind::Value::Attack}));
    runner.AdvanceOverlayPlayback(0.05F, false);
    EXPECT_EQ(runner.GetActivePhase().GetValue(), Afire::CombatPhaseKind::Value::Windup);

    EXPECT_FALSE(runner.Request(Afire::CombatActionKind{Afire::CombatActionKind::Value::Stagger}));
    EXPECT_EQ(runner.GetPendingAction().GetValue(), Afire::CombatActionKind::Value::Stagger);
}

TEST(CombatGraphRunner, StaggerInterruptsDuringRecovery) {
    Afire::CombatGraphRunner runner{};

    Afire::CombatActionSpec attack{};
    attack.SetKind(Afire::CombatActionKind{Afire::CombatActionKind::Value::Attack});
    attack.SetClipIndex(1);
    attack.SetInterruptPriority(1);
    runner.RegisterAction(attack);

    Afire::CombatActionSpec stagger{};
    stagger.SetKind(Afire::CombatActionKind{Afire::CombatActionKind::Value::Stagger});
    stagger.SetClipIndex(2);
    stagger.SetInterruptPriority(3);
    runner.RegisterAction(stagger);

    runner.Request(Afire::CombatActionKind{Afire::CombatActionKind::Value::Attack});
    runner.AdvanceOverlayPlayback(0.8F, false);
    EXPECT_EQ(runner.GetActivePhase().GetValue(), Afire::CombatPhaseKind::Value::Recovery);

    EXPECT_TRUE(runner.Request(Afire::CombatActionKind{Afire::CombatActionKind::Value::Stagger}));
    EXPECT_EQ(runner.GetActiveAction().GetValue(), Afire::CombatActionKind::Value::Stagger);
}
