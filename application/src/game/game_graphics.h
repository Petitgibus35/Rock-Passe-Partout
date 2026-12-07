/*
    Copyright (c) Arnaud BANNIER, Nicolas BODIN.
    Licensed under the MIT License.
    See LICENSE.md in the project root for license information.
*/

#pragma once

#include "settings.h"
#include "game/game_config.h"
#include "game/core/game_core.h"

// @brief Structure pour une face du patron à l'écran
typedef struct NetFace
{
    AABB position;
    SpriteGroup* texture;
} NetFace;

// @brief Structure pour gérer l'affichage du patron
typedef struct CubeNetDisplay
{
    NetFace faces[6];   // Les 6 faces : [0]=Bottom, [1]=Top, [2]=Front, [3]=Back, [4]=Left, [5]=Right
    float faceSize;
} CubeNetDisplay;


typedef struct Scene Scene;

#define GAME_GRID_COL_SIZE 7
#define GAME_GRID_ROW_SIZE 6


/// @brief Structure représentant la scène du menu principal du jeu.
typedef struct GameGraphics
{
    Scene* m_scene;
    AABB m_gridAABB;
    Vec2 m_padding;
    Vec2 m_spacing;

    AABB m_cells[GAME_GRID_ROW_SIZE][GAME_GRID_COL_SIZE];

    int m_selectedRowIndex;
    int m_selectedColIndex;

    SpriteGroup* m_spriteKey;
    SpriteGroup* m_spritePillar;
    SpriteGroup* m_spriteCrate;
    SpriteGroup* m_spriteCrystal;
    SpriteGroup* m_spriteGhost;
    SpriteGroup* m_spriteHeroFace;
    SpriteGroup* m_spriteHeroShield;
    SpriteGroup* m_spriteAxe;
    SpriteGroup* m_spriteHeroAxe;
    SpriteGroup* m_spriteHeroBag;
    SpriteGroup* m_spriteHeroKey;
    SpriteGroup* m_spriteHeroHelmet;
    SpriteGroup* m_spriteDoor;
    SpriteGroup* m_spriteWall;

    bool m_enabled;
    CubeNetDisplay m_cubeNetDisplay;
} GameGraphics;

GameGraphics* GameGraphics_create(Scene* scene);
void GameGraphics_destroy(GameGraphics* self);
void GameGraphics_update(GameGraphics* self);
void GameGraphics_render(GameGraphics* self);
static void GameGraphics_renderCubeNet(GameGraphics* self);
static void GameGraphics_updateCubeNetTexture(GameGraphics* self);
static SpriteGroup* GameGraphics_getFaceTexture(GameGraphics* self, int faceIndex);
static void GameGraphics_initCubeNetDisplay(GameGraphics* self);

INLINE void GameGraphics_setEnabled(GameGraphics* self, bool enabled)
{
    assert(self && "self must not be NULL");
    self->m_enabled = enabled;
}

