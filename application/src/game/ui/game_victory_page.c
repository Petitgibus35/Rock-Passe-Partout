/*
    Copyright (c) Arnaud BANNIER, Nicolas BODIN.
    Licensed under the MIT License.
    See LICENSE.md in the project root for license information.
*/

#include "game/ui/game_victory_page.h"
#include "game/ui/game_ui_manager.h"
#include "game/scene.h"
#include "common/ui_style.h"

static void GameVictoryPage_onClick(void* selectable)
{
    GameVictoryPage* self = (GameVictoryPage*)UISelectable_getUserData(selectable);
    assert(self && "self must not be NULL");

    int action = UISelectable_getUserId(selectable);
    assert(action >= 0 && action < GAME_UI_ACTION_COUNT && "Invalid action id");

    self->m_nextAction = action;

}

GameVictoryPage* GameVictoryPage_create(Scene* scene, GameUIManager* manager)
{
    UICanvas* canvas = manager->m_canvas;
    AssetManager* assets = Scene_getAssetManager(scene);
    UIRect rect = { 0 };
    TTF_Font* font = NULL;

    GameVictoryPage* self = (GameVictoryPage*)calloc(1, sizeof(GameVictoryPage));
    AssertNew(self);

    self->m_manager = manager;
    self->m_scene = scene;
    self->m_mainPanel = UIObject_create("main-panel");
    self->m_nextAction = GAME_UI_ACTION_NONE;
    self->m_focusManager = UIFocusManager_create();
    UIFocusManager_setCanvas(self->m_focusManager, canvas);

    UIObject_setParent(self->m_mainPanel, canvas);

    rect.anchorMin = Vec2_set(0.5f, 0.25f);
    rect.anchorMax = Vec2_set(0.5f, 0.25f);
    rect.offsetMin = Vec2_set(-150.f, 20.f);
    rect.offsetMax = Vec2_set(+150.f, 150.f);
    UIObject_setRect(self->m_mainPanel, rect);

    UIGridLayout* layout = UIGridLayout_create("main-layout", 3, 1);
    UIObject_setParent(layout, self->m_mainPanel);
    UIGridLayout_setRowSizes(layout, 25.0f);
    UIGridLayout_setRowSpacings(layout, 20.f);

    font = AssetManager_getFont(assets, FONT_BIG_BOLD);
    UILabel* titleLabel = UILabel_create("title-label", font);
    UILabel_setTextString(titleLabel, "VICTORY");
    UILabel_setAnchor(titleLabel, Vec2_anchor_center);
    UILabel_setColor(titleLabel, g_colors.orange2);
    UIGridLayout_addObject(layout, titleLabel, 0, 0, 1, 1);

    UIButton* restartButton = UIButton_create("restart-button", font);
    UIButton_setLabelString(restartButton, "Restart");
    UIButton_setOnClickCallback(restartButton, GameVictoryPage_onClick);
    UISelectable_setUserData(restartButton, self);
    UISelectable_setUserId(restartButton, (int)GAME_UI_ACTION_RETURN_TO_GAME);
    UIGridLayout_addObject(layout, restartButton, 1, 0, 1, 1);
    UIFocusManager_addSelectable(self->m_focusManager, restartButton);

    UIButton* backButton = UIButton_create("back-button", font);
    UIButton_setLabelString(backButton, "Return to menu");
    UIButton_setOnClickCallback(backButton, GameVictoryPage_onClick);
    UISelectable_setUserData(backButton, self);
    UISelectable_setUserId(backButton, (int)GAME_UI_ACTION_OPEN_MAIN);
    UIGridLayout_addObject(layout, backButton, 2, 0, 1, 1);
    UIFocusManager_addSelectable(self->m_focusManager, backButton);
    return self;
}

void GameVictoryPage_destroy(GameVictoryPage* self)
{
    if (!self) return;

    UIObject_destroy(self->m_mainPanel);
    UIFocusManager_destroy(self->m_focusManager);

    free(self);
}

void GameVictoryPage_update(GameVictoryPage* self, UIInput* input)
{

    UIFocusManager_update(self->m_focusManager, input);

    switch (self->m_nextAction)
    {
    case GAME_UI_ACTION_OPEN_MAIN:
        self->m_manager->m_nextAction = GAME_UI_ACTION_OPEN_MAIN;
        break;
    case GAME_UI_ACTION_RETURN_TO_GAME:
        self->m_manager->m_nextAction = GAME_UI_ACTION_RETURN_TO_GAME;
    default:
        break;
    }
    self->m_nextAction = GAME_UI_ACTION_NONE;
}
