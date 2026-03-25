
   // Copyright (c) Arnaud BANNIER and Nicolas BODIN.
    //Licensed under the MIT License.
    //See LICENSE.md in the project root for license information.


#include "ecs/player/metal_bladekeeper.h"
#include "ecs/player/player_controller_system.h"
#include "ecs/player/player_utils.h"
#include "ecs/player/metal_projectile.h"


void MetalBladeKeeperSystem::OnFixedUpdate(EntityCommandBuffer& ecb)
{
    auto viewAnim = m_registry.view<
        const MetalBladeKeeperTag,
        const PlayerAffiliation,
        PlayerController,
        SpriteAnimState>();
    for (auto [entity, affiliation, controller, anim] : viewAnim.each())
    {
        if (controller.isStateUpdated == false) continue;

        PlayerConfig* config = g_gameCommon.GetPlayerConfig(affiliation.playerID);
        if (config == nullptr) continue;

        AnimCategory animCat = config->category;
        AnimType type = AnimType::UNDEFINED;
        switch (controller.currState)
        {
        case PlayerState::IDLE: type = AnimType::IDLE; break;
        case PlayerState::RUN: type = AnimType::RUN; break;
        case PlayerState::JUMP: type = AnimType::JUMP_UP; break;
        case PlayerState::FALL: type = AnimType::JUMP_TOP; break;
        case PlayerState::DEFEND: type = AnimType::DEFEND_START; break;
        case PlayerState::LAUNCHED: type = AnimType::JUMP_UP; break;
        case PlayerState::TAKE_DAMAGE: type = AnimType::TAKE_HIT; break;
        case PlayerState::ATTACK_COMBO: type = AnimType::ATTACK_1; break;
        case PlayerState::SMASH_HOLD: type = AnimType::SMASH_HOLD; printf("Metal Guard\n"); break;
        case PlayerState::SMASH_RELEASE: type = AnimType::SMASH_RELEASE; printf("Blade Strike\n"); break;
        case PlayerState::ROLL: type = AnimType::ROLL; break;
        case PlayerState::ATTACK_AIR: type = AnimType::ATTACK_AIR; break;
        case PlayerState::ATTACK_AIR_END: type = AnimType::ATTACK_AIR_END; break;
        default: break;
        }

        if (type != AnimType::UNDEFINED)
        {
            SpriteAnimUtils::SetAnimation(anim, AnimID_Make(config->category, type));
        }
    }
}

void MetalBladeKeeperSystem::OnUpdate(EntityCommandBuffer& ecb)
{
    auto viewAnim = m_registry.view<
        const MetalBladeKeeperTag,
        const PlayerAffiliation,
        const PlayerControllerInput,
        const Transform,
        SpriteAnimState,
        const PlayerController,
        PlayerAnimInfo
    >();
    for (auto [entity, affiliation, input, transform, spriteAnim, controller, animInfo] : viewAnim.each())
    {
        assert(spriteAnim.saveEvents);
        for (int i = 0; i < spriteAnim.eventCount; i++)
        {
            SpriteAnimEvent& animEvent = spriteAnim.events[i];

            if (animEvent.type == SpriteAnimEvent::Type::CYCLE_END)
            {
                OnAnimCycleEnd(entity, animEvent, spriteAnim, affiliation, input, animInfo);
            }
            else if (animEvent.type == SpriteAnimEvent::Type::FRAME_CHANGED)
            {
                OnAnimFrameChanged(entity, animEvent, transform, affiliation, controller, animInfo, ecb);
            }
        }
    }
}

void MetalBladeKeeperSystem::OnAnimFrameChanged(
    entt::entity entity,
    const SpriteAnimEvent& animEvent,
    const Transform& transform,
    const PlayerAffiliation& affiliation,
    const PlayerController& controller,
    PlayerAnimInfo& animInfo,
    EntityCommandBuffer& ecb
    )
{
    const int playerID = affiliation.playerID; 
    PlayerConfig* config = g_gameCommon.GetPlayerConfig(playerID);
    if (config == nullptr) return;

    QueryFilter filter;
    filter.categoryBits = CATEGORY_ATTACK;
    filter.maskBits = config->otherTeamMask | CATEGORY_ITEM;
    filter.solidOnly = true;

    const float lockTime = 0.25f; // Slightly longer lock time for heavier metal attacks
    float s = controller.facingRight ? 1.f : -1.f;
    AnimType animType = AnimID_GetType(animEvent.id);

    if (animType == AnimType::ROLL)
    {
        animInfo.autoVelocity = 10.0f * s;
    }

    if (animType == AnimType::ATTACK_1)
    {
        animInfo.autoVelocity = 0.0f;
        
        if (animEvent.index == 0)
        {
            PlayerUtils::PlaySFXAttack(m_scene, playerID, SFX_SWORD_ATTACK_3, SFXIntensity::NORMAL);
        }
        
        if (animEvent.index == 1)
        {
            b2Vec2 velocity = {5.f, 0.f};
            const b2Vec2 boxCenter = transform.position + b2Vec2(0.f, 0.7f);
            ecb.AddCommand(std::make_unique<MetalKnifeCommand>(
                ecb, m_scene, affiliation, boxCenter, s*velocity));
        }
    }
    else if (animType == AnimType::ATTACK_2)
    {
        // Metal Blade Keeper has more controlled movement
        

        const b2Vec2 position = transform.position;
        Damage damage;
        damage.attackCenter = transform.position;
        damage.amount = 4.f; // Consistent higher damage
        damage.ejectionType = Damage::Type::NO_EJECTION;
        damage.lockTime = lockTime;
        damage.lockAttackTime = 6.0f * PLAYER_ATTACK_FRAME_TIME;

        if (animEvent.index == 0)
        {
            animInfo.autoVelocity = s * 1.5f; // Slower but more controlled

            const b2Vec2 vertices[4] = {
                position + b2Vec2(s * 0.7f, 1.4f),
                position + b2Vec2(s * 0.7f, 0.4f),
                position + b2Vec2(s * 2.5f, 0.7f),
                position + b2Vec2(s * 2.4f, 1.2f),
            };
            bool hit = DamageUtils::AttackPolygon(m_scene, entity, affiliation, damage, filter, vertices, 4);
            PlayerUtils::PlaySFXHit(m_scene, playerID, SFX_SWORD_HIT_B1, SFXIntensity::WEAK, hit);
        }
        if (animEvent.index == 2)
        {
            PlayerUtils::PlaySFXAttack(m_scene, playerID, SFX_SWORD_ATTACK_2, SFXIntensity::NORMAL);
        }
    }

    // Modification pour AnimType::ATTACK_3 - Heavy downward strike with metal shards
    else if (animType == AnimType::ATTACK_3)
    {
        animInfo.autoVelocity = 0.f;

        const b2Vec2 position = transform.position;
        Damage damage;
        damage.attackCenter = transform.position;
        damage.amount = 4.f; // Consistent higher damage
        damage.ejectionType = Damage::Type::NO_EJECTION;
        damage.lockTime = lockTime;
        damage.lockAttackTime = 6.0f * PLAYER_ATTACK_FRAME_TIME;

        if (animEvent.index == 3)
        {
            PlayerUtils::PlaySFXAttack(m_scene, playerID, SFX_FIRE_2, SFXIntensity::STRONG);
        }
        else if (animEvent.index == 2) // Heavy downward strike
        {
            b2Vec2 position = transform.position;
            Damage damage;
            damage.attackCenter = position;
            damage.amount = 12.f; 
            damage.ejectionType = Damage::Type::FIXED_DIRECTION;
            damage.direction = math::UnitVectorDeg(270.f);
            damage.ejectionSpeed = 10.f;
            damage.lockTime = lockTime;
            damage.lockAttackTime = 12.0f * PLAYER_ATTACK_FRAME_TIME;

            const b2Vec2 boxCenter = transform.position + b2Vec2{ s * 1.5f, 1.0f };
            bool hit = DamageUtils::AttackBox(m_scene, entity, affiliation, damage, filter, boxCenter, 2.5f, 2.0f);
            PlayerUtils::PlaySFXHit(m_scene, playerID, SFX_SWORD_HIT_A1, SFXIntensity::STRONG, hit);       
        }
        else if (animEvent.index == 5) // Heavy downward strike
        {
            const b2Vec2 vertices[4] = {
                position + b2Vec2(s * 0.5f, 1.5f),
                position + b2Vec2(s * 0.6f, 0.3f),
                position + b2Vec2(s * 2.5f, 1.1f),
                position + b2Vec2(s * 2.2f, 2.1f),
            };
            bool hit = DamageUtils::AttackPolygon(m_scene, entity, affiliation, damage, filter, vertices, 4);
            PlayerUtils::PlaySFXHit(m_scene, playerID, SFX_SWORD_HIT_A1, SFXIntensity::STRONG, hit);
        }
        else if (animEvent.index == 6) // Heavy downward strike
        {


            const b2Vec2 vertices[4] = {
                position + b2Vec2(s * 0.f, 1.9f),
                position + b2Vec2(s * 2.3f, 0.f),
                position + b2Vec2(s * 3.0f, 1.4f),
                position + b2Vec2(s * 0.5f, 3.0f),
            };
            bool hit = DamageUtils::AttackPolygon(m_scene, entity, affiliation, damage, filter, vertices, 4);
            PlayerUtils::PlaySFXHit(m_scene, playerID, SFX_SWORD_HIT_A1, SFXIntensity::STRONG, hit);
        }
        else if (animEvent.index == 7) // Heavy downward strike
        {

            const b2Vec2 vertices[4] = {
                position + b2Vec2(s * 0.5f, 2.1f),
                position + b2Vec2(s * 0.4f, 0.2f),
                position + b2Vec2(s * 2.4f, 0.1f),
                position + b2Vec2(s * 2.1f, 2.5f),
            };
            bool hit = DamageUtils::AttackPolygon(m_scene, entity, affiliation, damage, filter, vertices, 4);
            PlayerUtils::PlaySFXHit(m_scene, playerID, SFX_SWORD_HIT_A1, SFXIntensity::STRONG, hit);
        }
        else if (animEvent.index == 8) // Heavy downward strike
        {


            const b2Vec2 vertices[4] = {
                position + b2Vec2(s * 0.4f, 1.2f),
                position + b2Vec2(s * 0.6f, 0.2f),
                position + b2Vec2(s * 2.7f, 0.3f),
                position + b2Vec2(s * 2.5f, 1.2f),
            };
            bool hit = DamageUtils::AttackPolygon(m_scene, entity, affiliation, damage, filter, vertices, 4);
            PlayerUtils::PlaySFXHit(m_scene, playerID, SFX_SWORD_HIT_A1, SFXIntensity::STRONG, hit);
        }
        else if (animEvent.index == 9) // Heavy downward strike
        {
            const b2Vec2 vertices[4] = {
                position + b2Vec2(s * 0.4f, 1.9f),
                position + b2Vec2(s * 0.5f, 0.2f),
                position + b2Vec2(s * 2.8f, 1.4f),
                position + b2Vec2(s * 2.5f, 2.2f),
            };
            bool hit = DamageUtils::AttackPolygon(m_scene, entity, affiliation, damage, filter, vertices, 4);
            PlayerUtils::PlaySFXHit(m_scene, playerID, SFX_SWORD_HIT_A1, SFXIntensity::STRONG, hit);
        }
        else if (animEvent.index == 10) // Heavy downward strike
        {
            const b2Vec2 vertices[4] = {
                position + b2Vec2(s * 0.3f, 1.3f),
                position + b2Vec2(s * 0.6f, 0.3f),
                position + b2Vec2(s * 2.8f, 0.5f),
                position + b2Vec2(s * 2.4f, 1.4f),
            };
            bool hit = DamageUtils::AttackPolygon(m_scene, entity, affiliation, damage, filter, vertices, 4);
            PlayerUtils::PlaySFXHit(m_scene, playerID, SFX_SWORD_HIT_A1, SFXIntensity::STRONG, hit);
            }
    }
    else if (animType == AnimType::ATTACK_AIR)
    {
        animInfo.autoVelocity = 0.0f;

        if (animEvent.index == 0)
        {
            PlayerUtils::PlaySFXAttack(m_scene, playerID, SFX_SWORD_ATTACK_3, SFXIntensity::NORMAL);
        }

        if (animEvent.index >= 2 && animEvent.index <= 5)
        {
            b2Vec2 position = transform.position;

            Damage damage;
            damage.attackCenter = position;
            damage.amount = 4.f; // Slightly higher damage for metal blade
            damage.ejectionType = Damage::Type::NO_EJECTION;
            damage.lockTime = lockTime;
            damage.lockAttackTime = 12.0f * PLAYER_ATTACK_FRAME_TIME; // Longer attack lock


            const b2Vec2 vertices[4] = {
                 position + b2Vec2(s * 1.1f, 2.1f),
                 position + b2Vec2(s * 1.0f, 1.2f),
                 position + b2Vec2(s * 2.7f, 1.2f),
                 position + b2Vec2(s * 2.7f, 2.0f),

            };
            bool hit = DamageUtils::AttackPolygon(m_scene, entity, affiliation, damage, filter, vertices, 4);
            PlayerUtils::PlaySFXHit(m_scene, playerID, SFX_SWORD_HIT_A1, SFXIntensity::NORMAL, hit);

        }

        }

    // Modification pour AnimType::SMASH_RELEASE - Metal Guard Crush with blade volley
    else if (animType == AnimType::SMASH_RELEASE)
    {
        // Velocity control remains the same
        switch (animEvent.index)
        {
        case 0:  animInfo.autoVelocity = s * +0.0f; break;
        case 1:  animInfo.autoVelocity = s * +3.0f; break;
        case 3:  animInfo.autoVelocity = s * +8.0f; break;
        case 4:  animInfo.autoVelocity = s * 12.0f; break;
        case 5:  animInfo.autoVelocity = s * +6.0f; break;
        case 6:  animInfo.autoVelocity = s * +0.0f; break;
        case 9:  animInfo.autoVelocity = s * -6.0f; break;
        case 11: animInfo.autoVelocity = s * +0.0f; break;
        default: break;
        }

        if (animEvent.index == 3)
        {
            PlayerUtils::PlaySFXAttack(m_scene, playerID, SFX_FIRE_2, SFXIntensity::MAX);
        }
        else if (animEvent.index == 6) // Devastating shield bash + blade combo
        {
            Damage damage;
            damage.attackCenter = transform.position + b2Vec2{ s * -1.f , -0.5f };
            damage.amount = controller.smashMultiplier * 12.f;
            damage.ejectionType = Damage::Type::CENTER;
            damage.ejectionSpeed = controller.smashMultiplier * 15.f;
            damage.lockTime = lockTime * 1.5f;
            damage.lockAttackTime = 7.0f * PLAYER_ATTACK_FRAME_TIME;

            const b2Vec2 center = transform.position + b2Vec2{ s * 0.6f, 1.4f };
            bool hit = DamageUtils::AttackCircle(m_scene, entity, affiliation, damage, filter, center, 2.2f);
            PlayerUtils::PlaySFXHit(m_scene, playerID, SFX_SWORD_HIT_A2, SFXIntensity::MAX, hit);

            // NOUVEAU: Lancer une volée de lames métalliques après l'attaque spéciale
            float baseDirection = controller.facingRight ? 0.0f : 180.0f;
            b2Vec2 volleyPosition = transform.position + b2Vec2{ s * 2.0f, 1.0f };
        }
    }

    else if (animType == AnimType::RUN)
    {
        switch (animEvent.index)
        {
        case 1:
            PlayerUtils::EmitSmallDust(m_scene, transform.position, controller.facingRight, s * 0.6f);
            break;
        case 5:
            PlayerUtils::EmitSmallDust(m_scene, transform.position, controller.facingRight, s * 0.1f);
            break;
        default: break;
        }
    }
}

void MetalBladeKeeperSystem::OnAnimCycleEnd(
    entt::entity entity,
    const SpriteAnimEvent& animEvent,
    SpriteAnimState& anim,
    const PlayerAffiliation& affiliation,
    const PlayerControllerInput& input,
    PlayerAnimInfo& animInfo)
{
    PlayerConfig* config = g_gameCommon.GetPlayerConfig(affiliation.playerID);
    if (config == nullptr) return;

    AnimType nextAnimType = AnimType::UNDEFINED;
    switch (AnimID_GetType(animEvent.id))
    {
    case AnimType::DEFEND_START:
    {
        nextAnimType = AnimType::DEFEND;
        break;
    }
    case AnimType::JUMP_TOP:
    {
        nextAnimType = AnimType::JUMP_DOWN;
        break;
    }
    case AnimType::ATTACK_1:
    {
        if (input.attackDown)
        {
            nextAnimType = AnimType::ATTACK_2;
        }
        else
        {
            nextAnimType = AnimType::ATTACK_1_END;
        }
        break;
    }
    case AnimType::ATTACK_2:
    {
        if (input.attackDown)
        {
            nextAnimType = AnimType::ATTACK_3;
        }
        else
        {
            nextAnimType = AnimType::ATTACK_2_END;
        }
        break;
    }
    case AnimType::ATTACK_1_END:
    case AnimType::ATTACK_2_END:
    case AnimType::ROLL:
    {
        animInfo.type = PlayerAnimInfo::Event::ROLL_END;
        break;
    }
    case AnimType::ATTACK_3:
    {
        animInfo.type = PlayerAnimInfo::Event::COMBO_END;
        break;
    }
    case AnimType::TAKE_HIT:
    {
        animInfo.type = PlayerAnimInfo::Event::TAKE_HIT_END;
        break;
    }
    case AnimType::SMASH_START:
    {
        nextAnimType = AnimType::SMASH_HOLD;
        break;
    }
    case AnimType::SMASH_RELEASE:
    {
        animInfo.type = PlayerAnimInfo::Event::SMASH_END;
        break;
    }
    default: break;
    }

    if (nextAnimType != AnimType::UNDEFINED)
    {
        SpriteAnimUtils::SetAnimation(anim, AnimID_Make(config->category, nextAnimType));
    }
}