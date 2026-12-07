#pragma once

#include "settings.h"
#include "game/ui/game_ui_manager.h"

typedef struct Scene Scene;
typedef struct GamePlayPage
{
    Scene* m_scene;
    GameUIManager* m_manager;
    UIFocusManager* m_focusManager;
    GameUIAction m_nextAction;
    UILabel* m_keyLabel;
    UILabel* m_weaponLabel;
    UILabel* m_timerLabel;
    UIObject* m_buttonPanel;
    UILabel* m_infoLabel;
    UIFillRect* m_gameBlock;
    UIFillRect* m_UIBlock;
} GamePlayPage;

GamePlayPage* GamePlayPage_create(Scene* scene, GameUIManager* manager);
void GamePlayPage_destroy(GamePlayPage* self);
void GamePlayPage_update(GamePlayPage* self, UIInput* input);
