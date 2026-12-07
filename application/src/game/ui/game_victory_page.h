/*
    Copyright (c) Arnaud BANNIER, Nicolas BODIN.
    Licensed under the MIT License.
    See LICENSE.md in the project root for license information.
*/

#pragma once

#include "settings.h"
#include "game/ui/game_ui_manager.h"

typedef struct Scene Scene;

typedef struct GameVictoryPage
{
    Scene* m_scene;
    GameUIManager* m_manager;
    UIFocusManager* m_focusManager;

    GameUIAction m_nextAction;
    UIObject* m_mainPanel;
} GameVictoryPage;

GameVictoryPage* GameVictoryPage_create(Scene* scene, GameUIManager* manager);
void GameVictoryPage_destroy(GameVictoryPage* self);
void GameVictoryPage_update(GameVictoryPage* self, UIInput* input);

