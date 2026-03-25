/*
    Copyright (c) Arnaud BANNIER and Nicolas BODIN.
    Licensed under the MIT License.
    See LICENSE.md in the project root for license information.
*/

#pragma once

#include "common/game_settings.h"
#include "common/game_common.h"
#include "ecs/common/damage_utils.h"

enum class AttackType { COMBO, SPECIAL, SMASH, AIR };

struct PlayerControllerInput
{
    PlayerControllerInput();

    float direction;
    bool jumpPressed;
    bool jumpDown;
    bool attackPressed;
    bool attackDown;
    bool defendDown;
    bool oneWayPassDown;
    bool rollPressed;
	bool rollDown;
    AttackType attackType;
};

enum class PlayerState
{
    IDLE, RUN, SKID, ROLL, JUMP, FALL,
    ATTACK_COMBO, ATTACK_AIR, ATTACK_SPECIAL,
    SMASH_HOLD, SMASH_RELEASE,ATTACK_AIR_END,
    DEFEND, TAKE_DAMAGE, LAUNCHED,
};

struct PlayerController
{
    PlayerController(PlayerType type);

    PlayerState currState;
    PlayerState prevState;
    bool isStateUpdated;

    b2Vec2 externalVelocity;
    float hVelocity;
    bool hasAutoVelocity;
    bool facingRight;
    float shieldPower;
    float smashMultiplier;
    int airAttackCount;
    int bonusJumpCount;

    float delayEarlyJump;
    float delayAttack;
    float delayRoll;
    float delaySmashReleaseMin;
    float delaySmashReleaseMax;
    float delayCoyoteJump;
    float delayBonusJump;
    float delayClearLastDamager;
	int maxAirAttackCount;
	float specialEnergy; 

    float groundAcc;
    float airAcc;
    float maxSpeed;
    float jumpImpulse;
    int maxBonusJumpCount;

    entt::entity lastDamagerEntity;
    PlayerAffiliation lastDamagerAffiliation;
};

struct PlayerAnimInfo
{
    PlayerAnimInfo();

    enum class Event
    {
        NONE, ROLL_END, COMBO_END, SPECIAL_END, SMASH_END, AIR_ATTACK_END, TAKE_HIT_END,ATTACK_AIR_END,
    };
    Event type;
    float autoVelocity;
};

struct FireKnightTag {};
struct WaterPriestessTag {};
struct YuflowTag {};
struct MetalBladeKeeperTag {};
