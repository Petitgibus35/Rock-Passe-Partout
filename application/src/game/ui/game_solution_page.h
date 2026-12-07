#pragma once

#include "settings.h"
#include "game/ui/game_ui_manager.h"

typedef struct Scene Scene;

typedef struct GameSolutionPage
{
    Scene* m_scene;
    GameUIManager* m_manager;
    UIFocusManager* m_focusManager;
    UILabel* m_numberLabel;
    UILabel* m_moveLabel;
    GameUIAction m_nextAction;
    UIObject* m_mainPanel;
    bool m_solutionInitialized;
} GameSolutionPage;

GameSolutionPage* GameSolutionPage_create(Scene* scene, GameUIManager* manager);
void GameSolutionPage_update(GameSolutionPage* self, UIInput* input);
void GameSolutionPage_destroy(GameSolutionPage* self);
