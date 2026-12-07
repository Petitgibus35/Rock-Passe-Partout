/*
    Copyright (c) Arnaud BANNIER, Nicolas BODIN.
    Licensed under the MIT License.
    See LICENSE.md in the project root for license information.
*/

#include "game/game_graphics.h"
#include "common/assets.h"
#include "common/common.h"
#include "game/input.h"
#include "game/scene.h"
#include "game/game_config.h"
#include "game/core/game_core.h"
#include "game/core/solver.h"

GameGraphics* GameGraphics_create(Scene* scene)
{
    GameGraphics* self = (GameGraphics*)calloc(1, sizeof(GameGraphics));
    AssertNew(self);

    self->m_scene = scene;
    self->m_padding = Vec2_set(0.0f, 0.0f);
    self->m_spacing = Vec2_set(0.1f, 0.1f);
    self->m_gridAABB.lower = Vec2_add(Vec2_set(-4.f, -4.f), Vec2_set(12.0f, 4.5f));
    self->m_gridAABB.upper = Vec2_add(Vec2_set(+4.f, +4.f), Vec2_set(12.0f, 4.5f));
    self->m_enabled = false;

    //J'initialise le jeux quand on lance la partie
    GameCore* core = &(g_gameConfig.core);
    initGame(core);

    GameGraphics_initCubeNetDisplay(self);

    AssetManager* assets = Scene_getAssetManager(scene);
    SpriteSheet* spriteSheet = AssetManager_getSpriteSheet(assets, SPRITE_GAME);
    AssertNew(spriteSheet);
    self->m_spriteKey = SpriteSheet_getGroupByName(spriteSheet, "key");
    AssertNew(self->m_spriteKey);
    self->m_spritePillar = SpriteSheet_getGroupByName(spriteSheet, "pillar");
    AssertNew(self->m_spritePillar);
    self->m_spriteCrate = SpriteSheet_getGroupByName(spriteSheet, "crate");
    AssertNew(self->m_spriteCrate);
    self->m_spriteGhost = SpriteSheet_getGroupByName(spriteSheet, "ghost");
    AssertNew(self->m_spriteGhost);
    self->m_spriteCrystal = SpriteSheet_getGroupByName(spriteSheet, "crystal");
    AssertNew(self->m_spriteCrystal);
    self->m_spriteAxe = SpriteSheet_getGroupByName(spriteSheet, "weapon_ground");
    AssertNew(self->m_spriteAxe);
    self->m_spriteHeroShield = SpriteSheet_getGroupByName(spriteSheet, "shield");
    AssertNew(self->m_spriteHeroShield);
    self->m_spriteHeroBag = SpriteSheet_getGroupByName(spriteSheet, "bag");
    AssertNew(self->m_spriteHeroBag);
    self->m_spriteHeroHelmet = SpriteSheet_getGroupByName(spriteSheet, "helmet");
    AssertNew(self->m_spriteHeroHelmet);
    self->m_spriteHeroFace = SpriteSheet_getGroupByName(spriteSheet, "hero");
    AssertNew(self->m_spriteHeroFace);
    self->m_spriteHeroKey = SpriteSheet_getGroupByName(spriteSheet, "key_hero");
    AssertNew(self->m_spriteHeroKey);
    self->m_spriteHeroAxe = SpriteSheet_getGroupByName(spriteSheet, "weapon_hero");
    AssertNew(self->m_spriteHeroAxe);

    SpriteSheet* spriteSheet2 = AssetManager_getSpriteSheet(assets, SPRITE_TEXTURE);
    AssertNew(spriteSheet2);
    self->m_spriteDoor = SpriteSheet_getGroupByName(spriteSheet2, "door");
    AssertNew(self->m_spriteDoor);
    self->m_spriteWall = SpriteSheet_getGroupByName(spriteSheet2, "wall");
    AssertNew(self->m_spriteWall);
    return self;
}

/// @brief Initialise l'affichage du patron du cube
static void GameGraphics_initCubeNetDisplay(GameGraphics* self)
{
    assert(self && "self must not be NULL");

    self->m_cubeNetDisplay.faceSize = 0.8f;

    SpriteGroup* faceTextures[6] = {
        self->m_spriteHeroKey,
        self->m_spriteHeroHelmet,
        self->m_spriteHeroFace,
        self->m_spriteHeroBag,
        self->m_spriteHeroAxe,
        self->m_spriteHeroShield
    };

    float sx = 0.0f;
    float sy = 0.0f;
    float fs = self->m_cubeNetDisplay.faceSize;

    // [0] Bottom 
    self->m_cubeNetDisplay.faces[0].position.lower = Vec2_set(sx + fs, sy + 2 * fs);
    self->m_cubeNetDisplay.faces[0].position.upper = Vec2_set(sx + 2 * fs, sy + 3 * fs);
    self->m_cubeNetDisplay.faces[0].texture = faceTextures[0];

    // [1] Top 
    self->m_cubeNetDisplay.faces[1].position.lower = Vec2_set(sx + fs, sy);
    self->m_cubeNetDisplay.faces[1].position.upper = Vec2_set(sx + 2 * fs, sy + fs);
    self->m_cubeNetDisplay.faces[1].texture = faceTextures[1];

    // [2] Front 
    self->m_cubeNetDisplay.faces[2].position.lower = Vec2_set(sx + fs, sy + fs);
    self->m_cubeNetDisplay.faces[2].position.upper = Vec2_set(sx + 2 * fs, sy + 2 * fs);
    self->m_cubeNetDisplay.faces[2].texture = faceTextures[2];

    // [3] Back 
    self->m_cubeNetDisplay.faces[3].position.lower = Vec2_set(sx + 3 * fs, sy + fs);
    self->m_cubeNetDisplay.faces[3].position.upper = Vec2_set(sx + 4 * fs, sy + 2 * fs);
    self->m_cubeNetDisplay.faces[3].texture = faceTextures[3];

    // [4] Left 
    self->m_cubeNetDisplay.faces[4].position.lower = Vec2_set(sx, sy + fs);
    self->m_cubeNetDisplay.faces[4].position.upper = Vec2_set(sx + fs, sy + 2 * fs);
    self->m_cubeNetDisplay.faces[4].texture = faceTextures[4];

    // [5] Right 
    self->m_cubeNetDisplay.faces[5].position.lower = Vec2_set(sx + 2 * fs, sy + fs);
    self->m_cubeNetDisplay.faces[5].position.upper = Vec2_set(sx + 3 * fs, sy + 2 * fs);
    self->m_cubeNetDisplay.faces[5].texture = faceTextures[5];
}

void GameGraphics_destroy(GameGraphics* self)
{
    if (!self) return;
    free(self);
}

//@brief Met à jour les cases du jeux
static void GameGraphics_updateCells(GameGraphics* self)
{
    float totalPaddingX = self->m_padding.x * 2.f;
    float totalPaddingY = self->m_padding.y * 2.f;
    float totalSpacingX = self->m_spacing.x * (GAME_GRID_COL_SIZE - 1);
    float totalSpacingY = self->m_spacing.y * (GAME_GRID_COL_SIZE - 1);
    Vec2 gridSize = AABB_getSize(&(self->m_gridAABB));
    float cellW = (gridSize.x - totalPaddingX - totalSpacingX) / GAME_GRID_COL_SIZE;
    float cellH = (gridSize.y - totalPaddingY - totalSpacingY) / GAME_GRID_ROW_SIZE;

    for (int i = 0; i < GAME_GRID_ROW_SIZE; i++)
    {
        for (int j = 0; j < GAME_GRID_COL_SIZE; j++)
        {
            float cellX = self->m_gridAABB.lower.x + self->m_padding.x + j * (cellW + self->m_spacing.x);
            float cellY = self->m_gridAABB.lower.y + self->m_padding.y + i * (cellH + self->m_spacing.y);
            self->m_cells[GAME_GRID_ROW_SIZE - 1 - i][j].lower = Vec2_set(cellX, cellY);
            self->m_cells[GAME_GRID_ROW_SIZE - 1 - i][j].upper = Vec2_set(cellX + cellW, cellY + cellH);
        }
    }
}

/// @brief Met à jour les couleurs du patron selon l'état du cube
static void GameGraphics_updateCubeNetTexture(GameGraphics* self)
{
    assert(self && "self must not be NULL");

    GameCore* core = &(g_gameConfig.core);
    CubeState* heroState = &(core->heroState);

    int faceAtPosition[6] = {
        heroState->bottom,
        heroState->top,
        heroState->front,
        heroState->back,
        heroState->left,
        heroState->right
    };

    for (int i = 0; i < 6; i++)
    {
        int faceHere = faceAtPosition[i];
        self->m_cubeNetDisplay.faces[i].texture = GameGraphics_getFaceTexture(self, faceHere);
    }
}

/// @brief Retourne la couleur associée à une face du cube
static SpriteGroup* GameGraphics_getFaceTexture(GameGraphics* self, int faceIndex)
{
    SpriteGroup* faceTextures[6] = {
        self->m_spriteHeroKey,
        self->m_spriteHeroHelmet,
        self->m_spriteHeroFace,
        self->m_spriteHeroBag,
        self->m_spriteHeroAxe,
        self->m_spriteHeroShield
    };

    return faceTextures[faceIndex];
}

/// @brief Affiche le patron du cube en haut à gauche avec les transformations de la caméra
static void GameGraphics_renderCubeNet(GameGraphics* self)
{
    assert(self && "self must not be NULL");

    Scene* scene = self->m_scene;
    Camera* camera = Scene_getCamera(scene);
    float scale = Camera_getWorldToViewScale(camera);

    Vec2 topLeftWorld = { 0 };
    float marginPixelsX = 50.0f;
    float marginPixelsY = 100.0f;
    Camera_viewToWorld(camera, marginPixelsX, marginPixelsY, &topLeftWorld);

    SDL_FRect rect = { 0 };
    for (int i = 0; i < 6; i++)
    {
        NetFace* face = &(self->m_cubeNetDisplay.faces[i]);

        float worldX = topLeftWorld.x + face->position.lower.x;
        float worldY = topLeftWorld.y - face->position.lower.y;
        float width = face->position.upper.x - face->position.lower.x;
        float height = face->position.upper.y - face->position.lower.y;

        rect.x = Camera_worldToViewX(camera, worldX);
        rect.y = Camera_worldToViewY(camera, worldY);
        rect.w = width * scale;
        rect.h = height * scale;

        SpriteGroup_render(face->texture, 0, &rect, Vec2_anchor_north_west, 1.0f);

        SDL_SetRenderDrawColor(g_renderer, 0, 0, 0, 255);
        SDL_RenderRect(g_renderer, &rect);
    }
}

//@brief met à jour tous les composants graphiques
void GameGraphics_update(GameGraphics* self)
{
    assert(self && "self must not be NULL");
    Scene* scene = self->m_scene;
    Input* input = Scene_getInput(scene);
    Camera* camera = Scene_getCamera(scene);
    GameCore* core = &(g_gameConfig.core);

    GameGraphics_updateCells(self);

    if (isSolved(core))
    {
        g_gameConfig.victory = true;
    }
    if (g_gameConfig.usePlayInput)
    {
        if (self->m_enabled == false)
        {
            return;
        }
        bool moved = false;
        if (input->players->dPressed)
        {
            printf("d");
            if (moveHero(core, 3)) moved = true;
        }
        if (input->players->qPressed)
        {
            printf("q");
            if (moveHero(core, 2)) moved = true;
        }
        if (input->players->zPressed)
        {
            printf("z");
            if (moveHero(core, 0)) moved = true;
        }
        if (input->players->sPressed)
        {
            printf("s");
            if (moveHero(core, 1)) moved = true;
        }
        if (input->players->aPressed)
        {
            printf("a");
            if (rotateHero(core, 0)) moved = true;
        }
        if (input->players->ePressed)
        {
            printf("e");
            if (rotateHero(core, 1)) moved = true;
        }
        // Recalculer la solution si le joueur a bougé
        if (moved)
        {
            GameConfig_clearSolution();
            char* newSolution = solveGame(core);
            if (newSolution)
            {
                GameConfig_setSolution(newSolution);
            }
        }
    }
    if (input->players->pausePressed)
    {
        g_gameConfig.usePlayInput = g_gameConfig.usePlayInput ? false : true;
    }

    GameGraphics_updateCubeNetTexture(self);
}

//@brief met à jour graphiquement
void GameGraphics_render(GameGraphics* self)
{
    assert(self && "self must not be NULL");

    Scene* scene = self->m_scene;
    GameCore* core = &(g_gameConfig.core);
    Camera* camera = Scene_getCamera(scene);
    float scale = Camera_getWorldToViewScale(camera);


    SDL_FRect rect = { 0 };
    for (int i = 0; i < GAME_GRID_ROW_SIZE; i++)
    {
        for (int j = 0; j < GAME_GRID_COL_SIZE; j++)
        {
            AABB* cellAABB = &(self->m_cells[i][j]);
            rect.x = Camera_worldToViewX(camera, cellAABB->lower.x);
            rect.y = Camera_worldToViewY(camera, cellAABB->upper.y);
            rect.w = (cellAABB->upper.x - cellAABB->lower.x) * scale;
            rect.h = (cellAABB->upper.y - cellAABB->lower.y) * scale;
            SDL_Color color = g_colors.black;


            color = g_colors.gray8;
            SDL_SetRenderDrawColor(g_renderer, color.r, color.g, color.b, 255);
            SDL_RenderFillRect(g_renderer, &rect);
            //On met les couleur pour chaque éléments sur la grille
            if (j == core->heroPos.x && i == core->heroPos.y)
            {

                SpriteGroup_render(self->m_spriteHeroFace, 0, &rect, Vec2_anchor_north_west, 1.0f);
            }
            else
            {
                switch (core->grid[i][j])
                {
                case (CELL_WALL):
                    SpriteGroup_render(self->m_spriteWall, 0, &rect, Vec2_anchor_north_west, 1.0f);
                    break;
                case (CELL_GATE):
                    SpriteGroup_render(self->m_spriteDoor, 0, &rect, Vec2_anchor_north_west, 1.0f);
                    break;
                case (CELL_CRYSTAL):
                    SpriteGroup_render(self->m_spriteCrystal, 0, &rect, Vec2_anchor_north_west, 1.0f);
                    break;
                case (CELL_PILLAR):
                    SpriteGroup_render(self->m_spritePillar, 0, &rect, Vec2_anchor_north_west, 1.0f);
                    break;
                case (CELL_CRATE):
                    SpriteGroup_render(self->m_spriteCrate, 0, &rect, Vec2_anchor_north_west, 1.0f);
                    break;
                case (CELL_KEY):
                    SpriteGroup_render(self->m_spriteKey, 0, &rect, Vec2_anchor_north_west, 1.0f);
                    break;
                case (CELL_MONSTER):
                    SpriteGroup_render(self->m_spriteGhost, 0, &rect, Vec2_anchor_north_west, 1.0f);
                    break;
                case (CELL_WEAPON):
                    SpriteGroup_render(self->m_spriteAxe, 0, &rect, Vec2_anchor_north_west, 1.0f);
                    break;
                }
            }
            bool isSelected = (i == self->m_selectedRowIndex && j == self->m_selectedColIndex);
        }
    }
    // Afficher le patron du cube
    GameGraphics_renderCubeNet(self);
}
