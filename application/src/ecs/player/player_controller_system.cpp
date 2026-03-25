
/*
    Copyright (c) Arnaud BANNIER and Nicolas BODIN.
    Licensed under the MIT License.
    See LICENSE.md in the project root for license information.
*/

#include "ecs/player/player_controller_system.h"
#include "ecs/player/player_utils.h"
#include "ecs/common/damage_utils.h"
#include "ecs/common/terrain_utils.h"

void PlayerControllerSystem::OnFixedUpdate(EntityCommandBuffer &ecb)
{
    float delta = m_scene->GetDelta();

    auto oneWayView = m_registry.view<const PlayerControllerInput, OneWayPass>();
    for (auto [entity, input, oneWayPass] : oneWayView.each())
    {
        if (input.oneWayPassDown) oneWayPass.delay = 0.2f;
    }

    auto view = m_registry.view<
        Rigidbody,
        Damageable,
        const PlayerControllerInput,
        PlayerController,
        const GroundContact,
        const PlayerAffiliation,
        PlayerAnimInfo
    >();
    for (auto [entity, rigidbody, damageable, input, controller, ground, affiliation, animInfo] : view.each())
    
    {
        b2Vec2 position = b2Body_GetPosition(rigidbody.bodyId);
        b2Vec2 velocity = b2Body_GetLinearVelocity(rigidbody.bodyId) - ground.groundVelocity;

        controller.isStateUpdated = false;
        controller.prevState = controller.currState;

        // Fall
        if (position.y < -5.f || fabsf(position.x) > 40.f || position.y > 25.f)
        {
            bool destroyPlayer = OnPlayerFall(entity, rigidbody, affiliation, damageable, controller);
            if (destroyPlayer)
            {
                ecb.DestroyEntity(entity);
             }
            continue;
        }

        // Ground
        if (ground.wasGrounded == false && ground.isGrounded)
        {
            controller.bonusJumpCount = controller.maxBonusJumpCount;
            m_scene->GetAssetManager()->PlaySoundFX(SFX_LAND);

            // TODO - Appeler la fonction PlayerUtils::EmitLandDust pour émettre de la poussière.
            //      - La scène est accessible via le membre m_scene
            //      - On peut savoir si le personnage regarde vers la droite avec le champ facingRight du controller.
            PlayerUtils::EmitLandDust(m_scene,position, controller.facingRight) ;
        }

        // Shield & Damage
        FixedUpdateShieldAndDamage(affiliation, ground, controller, damageable);

        // State
        FixedUpdateState(rigidbody, damageable, input, controller, ground, animInfo);

        if (controller.isStateUpdated)
        {
            FixedUpdateOnStateChanged(rigidbody, damageable, input, controller, ground);
        }

        // Physics
        FixedUpdateAutoVelocity(controller, rigidbody, ground, animInfo);
        FixedUpdatePhysics(entity, rigidbody, damageable, input, controller, ground, animInfo);

        // Finalise step
        DamageUtils::ResetLastDamager(damageable);
        DamageUtils::ResetCumulativeDamage(damageable);

        animInfo.type = PlayerAnimInfo::Event::NONE;

        damageable.lockTime -= delta;
        damageable.lockAttackTime -= delta;
        controller.delayAttack -= delta;
        controller.delayEarlyJump -= delta;

        // TODO - Décommentez le code suivant qui met à jour des délais
        //        dont vous aurez éventuellement besoin pour la partie libre.

        controller.delayBonusJump -= delta;
        controller.delayCoyoteJump -= delta;
        controller.delayRoll -= delta;
        controller.delaySmashReleaseMin -= delta;
        controller.delaySmashReleaseMax -= delta;
        if (ground.isGrounded) controller.delayClearLastDamager -= delta;
    }
}

void PlayerControllerSystem::OnUpdate(EntityCommandBuffer &ecb)
{
    auto view = m_registry.view<const PlayerControllerInput, PlayerController, Sprite>();
    for (auto [entity, input, controller, sprite] : view.each())
    {
        if (input.attackPressed)
        {
            controller.delayAttack = 0.2f;
        }
        if (input.jumpPressed)
        {
            // TODO - Donnez la valeur 0.1f au champ delayEarlyJump du controller.
            controller.delayEarlyJump = 0.1f;
        }
        if (input.rollPressed)
        {
            controller.delayRoll = 0.1f;
        }

        sprite.flip = controller.facingRight ? SDL_FLIP_NONE : SDL_FLIP_HORIZONTAL;
    }
}

bool PlayerControllerSystem::OnPlayerFall(
    entt::entity entity,
    const Rigidbody &rigidbody,
    const PlayerAffiliation &affiliation,
    Damageable &damageable,
    PlayerController &controller)
{
    controller.delayAttack = -1.f;
    controller.delayBonusJump = -1.f;
    controller.delayClearLastDamager = -1.f;
    controller.delayCoyoteJump = -1.f;
    controller.delayEarlyJump = -1.f;
    controller.delayRoll = -1.f;
    controller.delaySmashReleaseMax = -1.f;

    DamageUtils::ResetDamageable(damageable);

    int fallCount = INT_MAX;
    int lastDamagerID = controller.lastDamagerAffiliation.playerID;
    PlayerStats *damagerStats = g_gameCommon.GetPlayerStats(lastDamagerID);
    if (damagerStats)
    {
        damagerStats->koCount++;
    }
    PlayerStats *playerStats = g_gameCommon.GetPlayerStats(affiliation.playerID);
    if (playerStats)
    {
        playerStats->ejectionScore = 0.f;
        playerStats->fallCount++;
        fallCount = playerStats->fallCount;
    }

    const StageConfig& stageConfig = g_gameCommon.stageConfig;
    if (stageConfig.mode == StageConfig::Mode::LIMITED_LIVES)
    {
        if (fallCount >= stageConfig.lifeCount)
        {
            return true;
        }
    }
      

    b2Transform xf{ b2Vec2{ 0.f, 8.f }, b2Rot_identity };
    if (m_registry.all_of<FixedUpdateTransform>(entity))
    {
        auto &fixedXf = m_registry.get<FixedUpdateTransform>(entity);
        fixedXf.Set(xf);
    }

    controller.hVelocity = 0.f;
    controller.delayAttack = -1.f;
    controller.delayEarlyJump = -1.f;

    damageable.ejectionScore = 0.f;
    damageable.lockTime = -1.f;
    damageable.lockAttackTime = -1.f;

    b2Body_SetTransform(rigidbody.bodyId, xf.p, xf.q);
    b2Body_SetLinearVelocity(rigidbody.bodyId, b2Vec2_zero);

    return false;
}

void PlayerControllerSystem::FixedUpdateShieldAndDamage(
    const PlayerAffiliation &affiliation, const GroundContact &ground, PlayerController &controller, Damageable &damageable)
{
    const float score = damageable.cumulativeDamage.amount;
    if (controller.currState == PlayerState::ROLL || score < 1.f)
    {
        return;
    }

    controller.lastDamagerEntity = damageable.lastDamagerEntity;
    controller.lastDamagerAffiliation = damageable.lastDamagerAffiliation;

    if (controller.currState == PlayerState::DEFEND)
    {

        //Utilisation du pouvoir du bouclier
        float shieldEffectiveness = controller.shieldPower / 100.0f; // Normaliser entre 0 et 1
        float reducedDamage = score * (1.0f - shieldEffectiveness);

        // Réduire les dégâts selon la puissance du bouclier
        damageable.ejectionScore += reducedDamage;

        // Réduire la puissance du bouclier après utilisation
        controller.shieldPower = fmaxf(0.f, controller.shieldPower - (score * 10.f));

        // Effet visuel et sonore
        // TODO: Ajouter effet de blocage
        return;
    }
	 if (controller.currState != PlayerState::DEFEND && ground.isGrounded)
     {
        controller.shieldPower = fminf(100.f, controller.shieldPower + (20.f * m_scene->GetDelta()));
     }

    if (controller.currState != PlayerState::LAUNCHED)
    {
        PlayerUtils::SetState(controller, PlayerState::TAKE_DAMAGE);
        controller.isStateUpdated = true;
    }

    damageable.ejectionScore += score;
    damageable.lockTime = fmaxf(
        damageable.lockTime,
        damageable.cumulativeDamage.lockTime);
    damageable.lockAttackTime = fmaxf(
        damageable.lockAttackTime,
        damageable.cumulativeDamage.lockAttackTime);

    // Stats
    int lastDamagerID = controller.lastDamagerAffiliation.playerID;
    PlayerStats *damagerStats = g_gameCommon.GetPlayerStats(lastDamagerID);
    PlayerStats *playerStats = g_gameCommon.GetPlayerStats(affiliation.playerID);
    if (damagerStats)
    {
        // BONUS - Modifier les stats du damager
    }
    if (playerStats)
    {
        playerStats->ejectionScore = damageable.ejectionScore;
        // BONUS - Modifier les stats du player
    }
}

void PlayerControllerSystem::FixedUpdateState( 
    const Rigidbody& rigidbody,
    Damageable& damageable,
    const PlayerControllerInput& input,
    PlayerController& controller,
    const GroundContact& ground,
    PlayerAnimInfo& event)
{
    b2BodyId bodyId = rigidbody.bodyId;
    b2Vec2 velocity = b2Body_GetLinearVelocity(bodyId) - ground.groundVelocity;

    switch (event.type)
    {
    case PlayerAnimInfo::Event::SMASH_END:
    case PlayerAnimInfo::Event::COMBO_END:
    case PlayerAnimInfo::Event::SPECIAL_END:
    case PlayerAnimInfo::Event::ATTACK_AIR_END:
        PlayerUtils::SetState(controller, PlayerState::IDLE);
        break;
    case PlayerAnimInfo::Event::ROLL_END:
        controller.delayRoll = 20.f;
        PlayerUtils::SetState(controller, PlayerState::IDLE);
        break;
    default: 
        break;
    }

    //----------------------------------------------------------------------
    // Conditions de sortie

    if (damageable.cumulativeDamage.ejectionType != Damage::Type::NO_EJECTION)
    {
        // Début d'une éjection
        PlayerUtils::SetState(controller, PlayerState::LAUNCHED);
        damageable.lockTime = -1.f;
        controller.isStateUpdated = true;
        return;
    }
    if (controller.currState == PlayerState::LAUNCHED)
    {
        // Suite d'une éjection
        if (velocity.y > -4.f && b2Length(velocity) > 1.f)
            return;
    }
    if (controller.currState == PlayerState::ROLL)
    {
            return;
    }
    if (damageable.lockTime > 0.f)
    {
        // Personnage bloqué (parce qu'il vient de subir des dommages)
        return;
    }
    if (PlayerUtils::IsAttacking(controller) == false && input.defendDown && ground.isGrounded)
    {
        if (controller.delayRoll < 0.f && input.direction != 0.f)
        {
            PlayerUtils::SetState(controller, PlayerState::ROLL); 
            return;
        }
        else
        {
            PlayerUtils::SetState(controller, PlayerState::DEFEND);  
            return;
        }
        // Bouclier 
    }
    if (ground.isGrounded)
    {
        //----------------------------------------------------------------------
        // État au sol

        if (PlayerUtils::IsAttacking(controller))
        {
            if (controller.currState == PlayerState::SMASH_HOLD)
            {
                if (input.attackDown == false || controller.delaySmashReleaseMax <= 0.f)
                {
                    PlayerUtils::SetState(controller, PlayerState::SMASH_RELEASE);
                    controller.isStateUpdated = true;
                }
            }
            // CORRECTION: Ajoutez une condition pour sortir des attaques bloquées
            else if (controller.delayAttack <= 0.f && !input.attackDown)
            {
                // Si l'attaque n'est plus maintenue, retourner à l'état approprié
                if (fabsf(velocity.x) < 0.5f)
                {
                    PlayerUtils::SetState(controller, PlayerState::IDLE);
                }
                else
                {
                    PlayerUtils::SetState(controller, PlayerState::RUN);
                }
            }
           
        }
        else
        {
            if (controller.delayAttack > 0.f && damageable.lockAttackTime <= 0.f)
            {
                controller.delayAttack = -1.f;
                if (input.attackType == AttackType::COMBO)
                {
                    PlayerUtils::SetState(controller, PlayerState::ATTACK_COMBO);
                }
                else if (input.attackType == AttackType::SPECIAL)
                {
                    PlayerUtils::SetState(controller, PlayerState::ATTACK_SPECIAL);
                }
                else if (input.attackType == AttackType::SMASH)
                {
                    PlayerUtils::SetState(controller, PlayerState::SMASH_HOLD);
                    // Initialisez les délais pour l'attaque smash
                    controller.delaySmashReleaseMin = 0.5f;
                    controller.delaySmashReleaseMax = 1.5f;
                }
            }
            else
            {
                if (fabsf(velocity.x) < 0.5f)
                {
                    PlayerUtils::SetState(controller, PlayerState::IDLE);
                }
                else
                {
                    PlayerUtils::SetState(controller, PlayerState::RUN);
                }
            }
        }
    }
    else
    {
        //----------------------------------------------------------------------
        // État en l'air

        if (PlayerUtils::IsAttacking(controller) == false)
        {
            if (controller.currState != PlayerState::JUMP &&
                controller.currState != PlayerState::FALL)
            {
                PlayerUtils::SetState(controller, PlayerState::JUMP);
            }

            if (controller.currState == PlayerState::JUMP && velocity.y <= 2.f)
            {
                PlayerUtils::SetState(controller, PlayerState::FALL);
            }
            else if (controller.currState == PlayerState::FALL && velocity.y > 6.f)
            {
                PlayerUtils::SetState(controller, PlayerState::JUMP);
            }
        }

        // Attaque aérienne
        if (controller.delayAttack > 0.f && damageable.lockAttackTime <= 0.f)
        {
            PlayerUtils::SetState(controller, PlayerState::ATTACK_AIR);
            controller.delayAttack = -1.f;
        }
    }

    // Orientation du personnage
    if ((PlayerUtils::IsAttacking(controller) == false) && damageable.lockTime <= 0.f)
    {
        if ((input.direction > 0.f && !controller.facingRight) ||
            (input.direction < 0.f && controller.facingRight))
        {
            controller.facingRight = !controller.facingRight;
        }
    }
}

void PlayerControllerSystem::FixedUpdateOnStateChanged(
    const Rigidbody &rigidbody,
    Damageable &damageable,
    const PlayerControllerInput &input, 
    PlayerController &controller,
    const GroundContact &ground)
{
    const b2Vec2 position = b2Body_GetPosition(rigidbody.bodyId);
    switch (controller.currState)
    {
    case PlayerState::ATTACK_COMBO:

    case PlayerState::SMASH_RELEASE:
        controller.smashMultiplier = 1.f;
        controller.delaySmashReleaseMax = -1.f;
        break;

    case PlayerState::DEFEND:
        controller.delayRoll =  0.1f;
        break;
	case PlayerState::ROLL:    
        controller.delayRoll = -1.f;
        controller.delayAttack = -1.f; 
        controller.delayEarlyJump = -1.f; 
        controller.delayCoyoteJump = -1.f;
        controller.delayBonusJump = -1.f;
        controller.hasAutoVelocity = false;
        controller.hVelocity = 0.f;
        m_scene->GetAssetManager()->PlaySoundFX(SFX_ROLL);
        PlayerUtils::EmitRollDust(m_scene, position, controller.facingRight);
        break;
    case PlayerState::ATTACK_AIR:
        controller.delayAttack = -1.f;
        controller.delayEarlyJump = -1.f;
        controller.delayCoyoteJump = -1.f;
        controller.delayBonusJump = -1.f;
        controller.delayRoll = -1.f;

        break;
    case PlayerState::ATTACK_SPECIAL:
        controller.delayAttack = -1.f;
        controller.delayEarlyJump = -1.f;
        controller.delayCoyoteJump = -1.f;
        controller.delayBonusJump = -1.f;
        controller.delayRoll = -1.f;
        if (controller.specialEnergy >= 25.f) 
        {
            controller.specialEnergy -= 25.f;
        }
        break;
        break;


    default:
        break;
    }
}

void PlayerControllerSystem::FixedUpdateAutoVelocity(
    PlayerController &controller,
    const Rigidbody &rigidbody,
    const GroundContact &ground,
    PlayerAnimInfo &animInfo)
{
    switch (controller.currState)
    {
    case PlayerState::ATTACK_COMBO:

    case PlayerState::SMASH_HOLD:
    case PlayerState::SMASH_RELEASE:
    case PlayerState::ROLL:
        controller.hasAutoVelocity = true;
        break;
    case PlayerState::DEFEND:
    case PlayerState::TAKE_DAMAGE:
        controller.hasAutoVelocity = true;
        animInfo.autoVelocity = 0.f;
        break;
    case PlayerState::ATTACK_SPECIAL:
        controller.hasAutoVelocity = true;
        // Vitesse spéciale : plus lente que l'attaque combo mais avec plus de portée
        animInfo.autoVelocity = controller.facingRight ?
            controller.maxSpeed * 0.8f : -controller.maxSpeed * 0.8f;
        break;
    default:
        controller.hasAutoVelocity = false;
        animInfo.autoVelocity = 0.f;
        break;

    }

    // Il est possible d'effectuer ici une détection des bords du terrain
    // pour ne pas tomber en effectuant une attaque ou une roulade

}


void PlayerControllerSystem::FixedUpdatePhysics(
    entt::entity entity,
    Rigidbody& rigidbody,
    const Damageable& damageable,
    const PlayerControllerInput& input,
    PlayerController& controller,
    const GroundContact& ground,
    PlayerAnimInfo& animInfo)
{
    b2BodyId bodyId = rigidbody.bodyId;
    b2Vec2 position = b2Body_GetPosition(bodyId);
    b2Vec2 velocity = b2Body_GetLinearVelocity(bodyId) - ground.groundVelocity;
    float targetHVelocity = 0.f;

    b2Body_SetGravityScale(bodyId, 1.f);

    //--------------------------------------------------------------------------
    // Conditions de sorties

    if (damageable.cumulativeDamage.ejectionType != Damage::Type::NO_EJECTION)
    {
        b2Vec2 ejection = DamageUtils::GetEjection(damageable, position);
        b2Body_SetLinearVelocity(bodyId, ejection);
        PlayerUtils::EmitEjectionParticles(m_scene, position, ejection);
        return;
    }

    if (controller.currState == PlayerState::LAUNCHED)
    {
        b2Body_SetGravityScale(bodyId, 0.5f);
        controller.hVelocity = velocity.x;
        return;
    }

    if (damageable.lockTime > 0.f)
        return;

    //--------------------------------------------------------------------------
    // Début d'un saut - LOGIQUE CORRIGÉE

    if (ground.isGrounded && controller.delayEarlyJump > 0.f)
    {
        velocity.y = controller.jumpImpulse;
        controller.delayEarlyJump = -1.f;

        m_scene->GetAssetManager()->PlaySoundFX(SFX_JUMP_GROUND);
        PlayerUtils::EmitJumpDust(m_scene, position, controller.facingRight);
    }


    if (controller.currState == PlayerState::ATTACK_SPECIAL)
    {
        // L'attaque spéciale peut avoir des propriétés physiques particulières
        // Par exemple, réduire la gravité pendant l'attaque
        b2Body_SetGravityScale(bodyId, 0.7f);

        // Ou donner un petit boost horizontal
        if (ground.isGrounded && controller.delayAttack <= 0.f)
        {
            float specialBoost = controller.facingRight ? 2.0f : -2.0f;
            velocity.x += specialBoost;
        }
    }
    //--------------------------------------------------------------------------
    // Saut long

    if (ground.isGrounded == false && velocity.y > 0.f)
    {
        if (input.jumpDown)
        {
            float scale = 0.5f;
            b2Body_SetGravityScale(bodyId, scale);
        }
        else
        {
            float scale = 1.f;
            b2Body_SetGravityScale(bodyId, scale);
        }
    }

    //--------------------------------------------------------------------------
    // Double saut - LOGIQUE CORRIGÉE

    if (controller.delayEarlyJump > 0.f && controller.bonusJumpCount > 0 &&
        controller.delayBonusJump <= 0.f && !ground.isGrounded)
    {
        velocity.y = controller.jumpImpulse;
        controller.bonusJumpCount--;
        controller.delayBonusJump = 0.1f;
        controller.delayEarlyJump = -1.f;

        m_scene->GetAssetManager()->PlaySoundFX(SFX_JUMP_AIR);
        PlayerUtils::EmitJumpDust(m_scene, position, controller.facingRight);
    }

    //--------------------------------------------------------------------------
    // Définit la vitesse horizontale avec système de dérapage

    if (controller.currState != PlayerState::DEFEND)
    {
        targetHVelocity = controller.maxSpeed * input.direction;
    }

    // Paramètres d'inertie
    float acceleration = 25.f;
    float deceleration = 30.f;
    float airAcceleration = 15.f;
    float airDeceleration = 20.f;

    // Utiliser des valeurs différentes selon si le joueur est au sol ou en l'air
    float currentAcceleration = ground.isGrounded ? acceleration : airAcceleration;
    float currentDeceleration = ground.isGrounded ? deceleration : airDeceleration;

    // Calculer la nouvelle vitesse avec inertie et détection de dérapage
    if (controller.hasAutoVelocity)
    {
        velocity.x = animInfo.autoVelocity;
    }
    else
    {
        float currentHVelocity = controller.hVelocity;
        float velocityDifference = targetHVelocity - currentHVelocity;

        // Variables pour détecter le dérapage
        bool shouldEmitSkidDust = false;
        float minSpeedForSkid = 3.0f; // Vitesse minimale pour déclencher le dérapage
        float minDirectionChange = 2.0f; // Changement de direction minimal

        if (fabsf(velocityDifference) > 0.1f)
        {
            float deltaTime = m_scene->GetDelta();
            bool isAccelerating = false;

            if (targetHVelocity == 0.f)
            {
                // Le joueur veut s'arrêter -> décélération
                isAccelerating = false;
                // Dérapage si le joueur était assez rapide
                if (ground.isGrounded && fabsf(currentHVelocity) > minSpeedForSkid)
                {
                    shouldEmitSkidDust = true;
                }
            }
            else if (currentHVelocity == 0.f)
            {
                // Le joueur démarre -> accélération
                isAccelerating = true;
            }
            else if ((targetHVelocity > 0.f && currentHVelocity > 0.f) ||
                (targetHVelocity < 0.f && currentHVelocity < 0.f))
            {
                // Même direction -> accélération si on n'a pas atteint la vitesse max
                isAccelerating = (fabsf(currentHVelocity) < fabsf(targetHVelocity));
            }
            else
            {
                // Directions opposées -> changement de direction brusque
                isAccelerating = false;
                // Dérapage lors d'un changement de direction brusque
                if (ground.isGrounded &&
                    fabsf(currentHVelocity) > minSpeedForSkid &&
                    fabsf(velocityDifference) > minDirectionChange)
                {
                    shouldEmitSkidDust = true;
                }
            }

            // Appliquer l'accélération ou la décélération appropriée
            float rateOfChange = isAccelerating ? currentAcceleration : currentDeceleration;
            float maxChange = rateOfChange * deltaTime;

            if (fabsf(velocityDifference) <= maxChange)
            {
                controller.hVelocity = targetHVelocity;
            }
            else
            {
                float direction = (velocityDifference > 0.f) ? 1.f : -1.f;
                controller.hVelocity += direction * maxChange;
            }

            // Émettre la poussière de dérapage si nécessaire
            if (shouldEmitSkidDust)
            {
                PlayerUtils::EmitSkidDust(m_scene, position, controller.facingRight);
            }
        }
        else
        {
            controller.hVelocity = targetHVelocity;
        }

        // Appliquer la vitesse finale
        if (ground.isGrounded || !(ground.inContact))
        {
            velocity.x = controller.hVelocity;
        }
    }

    if (controller.currState == PlayerState::ROLL)
    {
        // Vitesse de roulade plus rapide
        float rollSpeed = controller.maxSpeed * 1.5f;
        velocity.x = controller.facingRight ? rollSpeed : -rollSpeed;

        
        PlayerUtils::EmitRollDust(m_scene, position, controller.facingRight);
    }

    // Mise à jour de la vitesse
    b2Body_SetLinearVelocity(bodyId, velocity);
}
