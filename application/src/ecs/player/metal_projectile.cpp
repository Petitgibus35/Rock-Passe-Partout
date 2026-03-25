/*
    Copyright (c) Arnaud BANNIER and Nicolas BODIN.
    Licensed under the MIT License.
    See LICENSE.md in the project root for license information.
*/

#include "ecs/player/metal_projectile.h"
#include "ecs/common/damage_utils.h"
#include "ecs/player/player_components.h"

void MetalKnifeCommand::Execute(entt::registry& registry, entt::entity entity)
{
    Create(registry, entity, m_scene, m_affiliation, m_position, m_velocity);
}

void MetalKnifeCommand::Create(
    entt::registry& registry, entt::entity entity,
    Scene* scene, const PlayerAffiliation& affiliation,
    b2Vec2 position, b2Vec2 velocity)
{
    SpriteGroup* spriteGroup = nullptr;
    SpriteAnimManager* animManager = scene->GetAnimManager();

    // Animation
    uint32_t animId = AnimID_Make(AnimCategory::PROJECTILE, AnimType::METAL_KNIFE);

    spriteGroup = animManager->GetSpriteGroup(animId);
    AssertNew(spriteGroup);

    Sprite spriteComponent;
    // Initialisation du sprite
    // 
    spriteComponent.texture = spriteGroup->GetTexture();
    spriteComponent.srcRect = *spriteGroup->GetSourceRect(0);
    spriteComponent.dimensions = {
        spriteComponent.srcRect.w / 22.f,
        spriteComponent.srcRect.h / 22.f
    };
    if (velocity.x < 0)
    {
        spriteComponent.dimensions = {
        -spriteComponent.srcRect.w / 22.f,
        spriteComponent.srcRect.h / 22.f
        };
    }
    spriteComponent.offset = b2Vec2_zero;

    RenderSortingLayer renderLayer;
    // Initialisation du sorting layer
    renderLayer.enabled = true;
    renderLayer.layer = LAYER_PLAYER;
    renderLayer.orderInLayer = 1;

    b2BodyId bodyId = CreateKnifeBody(entity, scene, affiliation, position, velocity);

    registry.emplace<NameComponent>(entity, "Proj");
    registry.emplace<Transform>(entity, b2Body_GetTransform(bodyId));
    registry.emplace<FixedUpdateTransform>(entity, b2Body_GetTransform(bodyId));
    registry.emplace<Rigidbody>(entity, bodyId);
    registry.emplace<Sprite>(entity, spriteComponent);
    registry.emplace<SpriteAnimState>(entity, animId);
    registry.emplace<RenderSortingLayer>(entity, renderLayer);
    registry.emplace<PlayerAffiliation>(entity, affiliation);
    registry.emplace<MetalKnifeTag>(entity);
}

b2BodyId MetalKnifeCommand::CreateKnifeBody(
    entt::entity entity, Scene* scene,
    const PlayerAffiliation& affiliation, b2Vec2 position, b2Vec2 velocity)
{
    b2WorldId worldId = scene->GetWorld();
    b2BodyDef bodyDef = b2DefaultBodyDef();
    bodyDef.type = b2_dynamicBody;
    bodyDef.position = position;
    bodyDef.linearVelocity = velocity;
    bodyDef.gravityScale = 0.f;
    bodyDef.fixedRotation = false;
    b2BodyId bodyId = b2CreateBody(worldId, &bodyDef);
    assert(B2_IS_NON_NULL(bodyId));

    // Shape
    // Créez la forme que vous voulez
    b2Circle circle{};
    circle.center = b2Vec2_zero;
    circle.radius = 0.3f;

    const uint64_t otherTeamMask = g_gameCommon.GetOtherTeamMask(affiliation.playerID);
    b2ShapeDef shapeDef = b2DefaultShapeDef();
    shapeDef.filter.categoryBits = CATEGORY_PROJECTILE; // Très important
    shapeDef.filter.maskBits = otherTeamMask; // Très important
    shapeDef.isSensor = true; // Très important
    shapeDef.enableSensorEvents = true; // Très important
    b2ShapeId shapeId = b2CreateCircleShape(bodyId, &shapeDef, &circle);

    return bodyId;
}

void MetalProjectileSystem::OnFixedUpdate(EntityCommandBuffer& ecb)
{
    b2WorldId worldId = m_scene->GetWorld();
    b2SensorEvents sensorEvents = b2World_GetSensorEvents(worldId);
    for (int i = 0; i < sensorEvents.beginCount; i++)
    {
        // Boucle pour parcourir tous les events du dernier pas du moteur physique

        b2SensorBeginTouchEvent* beginEvent = sensorEvents.beginEvents + i;
        entt::entity sensorEntity = RigidbodyUtils::GetEntity(beginEvent->sensorShapeId);
        entt::entity visitorEntity = RigidbodyUtils::GetEntity(beginEvent->visitorShapeId);
        if (m_registry.valid(sensorEntity) == false) continue;
        if (m_registry.valid(visitorEntity) == false) continue;

        // Vérifiez bien les composants que vous souhaitez
        if (m_registry.all_of<PlayerAffiliation, MetalKnifeTag>(sensorEntity) == false) continue;
        if (m_registry.all_of<Damageable>(visitorEntity) == false) continue;
        auto& affiliation = m_registry.get<PlayerAffiliation>(sensorEntity);
        auto& damageable = m_registry.get<Damageable>(visitorEntity);

        // Exemple pour obtenir la position et la vitesse d'un des deux corps
        b2BodyId sensorBodyId = b2Shape_GetBody(beginEvent->sensorShapeId);
        b2Vec2 position = b2Body_GetPosition(sensorBodyId);
        b2Vec2 velocity = b2Body_GetLinearVelocity(sensorBodyId);

        // Codez la logique de votre jeu ici

        QueryFilter filter(CATEGORY_ALL_TEAMS);
        Damage damage;
        damage.amount = 10.f;
        damage.ejectionType = Damage::Type::CENTER;
        damage.attackCenter = position + b2Vec2{ 0.f, -1.5f };
        damage.ejectionSpeed = 4.f;
        DamageUtils::AttackCircle(m_scene, sensorEntity, affiliation, damage, filter, position, 0.3f);
        ecb.DestroyEntity(sensorEntity);
    }


}

/*
    Pour créer une entité dynamiquement dans un système, vous devez utiliser l'ecb (entity command buffer)
    Par exemple, la commande pour créer le bras de mon golem a le prototype suivant :alignas
    GolemArmCommand(
        EntityCommandBuffer &ecb, Scene *scene,
        const PlayerAffiliation &affiliation, b2Vec2 position, b2Vec2 velocity
    );3


    Dans le BlueGolemSystem, quand je veux créer un bras, j'utilise

    ecb.AddCommand(std::make_unique<GolemArmCommand>(
        ecb, m_scene, affiliation, position, velocity));

*/