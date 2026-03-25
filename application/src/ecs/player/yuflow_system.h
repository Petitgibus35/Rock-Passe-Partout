#pragma once

#include "common/game_settings.h"
#include "common/game_common.h"

#include "ecs/common/damage_utils.h"
#include "ecs/player/player_components.h"



class YuflowSystem : public System
{

public:
	YuflowSystem(Scene* scene) : System(scene, "Yuflow system") {}

	virtual void OnFixedUpdate(EntityCommandBuffer& ecb) override;
	virtual void OnUpdate(EntityCommandBuffer& ecb) override;

protected:
    void OnAnimFrameChanged(
        entt::entity entity,
        const SpriteAnimEvent& animEvent,
        const Transform& transform,
        const PlayerAffiliation& affiliation,
        const PlayerController& controller,
        PlayerAnimInfo& animInfo
    );

    void OnAnimCycleEnd(
        entt::entity entity,
        const SpriteAnimEvent& animEvent,
        SpriteAnimState& anim,
        const PlayerAffiliation& affiliation,
        const PlayerControllerInput& input,
        PlayerAnimInfo& animInfo);
};