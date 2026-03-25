/*
    Copyright (c) Arnaud BANNIER and Nicolas BODIN.
    Licensed under the MIT License.
    See LICENSE.md in the project root for license information.
*/

#pragma once

#include "common/game_settings.h"
#include "common/game_common.h"
#include "ecs/common/damage_utils.h"
#include "ecs/player/player_components.h"

// ========== Components ==========

struct MetalKnifeTag {};

enum class MetalBladeType
{
    BLADE_B1,
    BLADE_B2,
    BLADE_B3,
    BLADE_B4
};

// ========== Commands ==========

class MetalKnifeCommand : public EntityCommand
{
public:
    MetalKnifeCommand(
        EntityCommandBuffer& ecb, Scene* scene,
        const PlayerAffiliation& affiliation, b2Vec2 position, b2Vec2 velocity
    ) : EntityCommand(ecb, ecb.CreateEntity())
        , m_scene(scene)
        , m_affiliation(affiliation)
        , m_position(position)
        , m_velocity(velocity) {
    } 

    virtual void Execute(entt::registry& registry, entt::entity entity) override;

    static void Create(
        entt::registry& registry, entt::entity entity,
        Scene* scene, const PlayerAffiliation& affiliation,
        b2Vec2 position, b2Vec2 velocity);

private:
    static b2BodyId CreateKnifeBody(
        entt::entity entity, Scene* scene,
        const PlayerAffiliation& affiliation, b2Vec2 position, b2Vec2 velocity);

    Scene* m_scene;
    PlayerAffiliation m_affiliation;
    b2Vec2 m_position;
    b2Vec2 m_velocity;
};

// ========== System ==========

class MetalProjectileSystem : public System
{
public:
    MetalProjectileSystem(Scene* scene) : System(scene, "Metal projectile system") {}

    virtual void OnFixedUpdate(EntityCommandBuffer& ecb) override;

};