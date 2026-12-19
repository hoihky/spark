#pragma once

/** Public gameplay conventions: teams, damage, interaction, inventory hooks. */

#include "afire/gameplay/Combat2D.hpp"
#include "afire/gameplay/Combat3D.hpp"
#include "afire/gameplay/DamageTypes.hpp"
#include "afire/gameplay/FloatingCombatTextPresenter.hpp"
#include "afire/gameplay/GameplayDamageApplier.hpp"
#include "afire/gameplay/GameplayDamageDeal.hpp"
#include "afire/gameplay/GameplayDamageEvent.hpp"
#include "afire/gameplay/GameplaySubsystem.hpp"
#include "afire/gameplay/GameplayInteractionCandidate.hpp"
#include "afire/gameplay/GameplayInteractionProcessor.hpp"
#include "afire/gameplay/GameplayInteractionQuery.hpp"
#include "afire/gameplay/GameplayItemStack.hpp"
#include "afire/gameplay/GameplayItemTypes.hpp"
#include "afire/gameplay/GameplayPickupDelivery.hpp"
#include "afire/gameplay/GameplayTeamAffiliation.hpp"
#include "afire/gameplay/GameplayTeamId.hpp"
#include "afire/gameplay/GameplayTeamPolicy.hpp"
#include "afire/gameplay/GameplayTeamRelation.hpp"
#include "afire/gameplay/IGameplayInventorySink.hpp"
