#include "game/ui/game_play_page.h"
#include "game/ui/game_ui_manager.h"
#include "game/scene.h"
#include "game/game_config.h"
#include "common/ui_style.h"

static void GamePlayPage_onClick(void* selectable)
{
    GamePlayPage* self = (GamePlayPage*)UISelectable_getUserData(selectable);
    assert(self && "self must not be NULL");

    int action = UISelectable_getUserId(selectable);
    assert(action >= 0 && action < GAME_UI_ACTION_COUNT && "Invalid action id");

    self->m_nextAction = action;

}

GamePlayPage* GamePlayPage_create(Scene* scene, GameUIManager* manager)
{
    UICanvas* canvas = manager->m_canvas;
    AssetManager* assets = Scene_getAssetManager(scene);
    GameCore* core = &(g_gameConfig.core);
    UIRect rect = { 0 };
    TTF_Font* font = NULL;


    GamePlayPage* self = (GamePlayPage*)calloc(1, sizeof(GamePlayPage));
    AssertNew(self);

    self->m_manager = manager;
    self->m_scene = scene;
    self->m_buttonPanel = UIObject_create("button-panel");
    self->m_nextAction = GAME_UI_ACTION_NONE;
    self->m_focusManager = UIFocusManager_create();
    UIFocusManager_setCanvas(self->m_focusManager, canvas);

    //Création des blockers pour la séléction UI/Game
    self->m_gameBlock = UIFillRect_create("game-block", g_colors.black);
    UIObject_setParent(self->m_gameBlock, canvas);
    rect.anchorMin = Vec2_set(0.47f, 0.0f);
    rect.anchorMax = Vec2_set(1.0f, 1.0f);
    rect.offsetMin = Vec2_set(0.0f, 0.0f);
    rect.offsetMax = Vec2_set(0.0f, 0.0f);
    UIObject_setRect(self->m_gameBlock, rect);

    self->m_UIBlock = UIFillRect_create("game-block", g_colors.black);
    UIObject_setParent(self->m_UIBlock, canvas);
    rect.anchorMin = Vec2_set(0.10f, 0.10f);
    rect.anchorMax = Vec2_set(0.34f, 0.60f);
    rect.offsetMin = Vec2_set(0.0f, 0.0f);
    rect.offsetMax = Vec2_set(0.0f, 0.0f);
    UIObject_setRect(self->m_UIBlock, rect);


    //création des labels des informations KEY/WEAPON
    font = AssetManager_getFont(assets, FONT_BIG_BOLD);
    self->m_keyLabel = UILabel_create("key-label", font);
    UILabel_setTextString(self->m_keyLabel, "No key");
    UILabel_setAnchor(self->m_keyLabel, Vec2_anchor_center);
    UILabel_setColor(self->m_keyLabel, g_colors.orange2);
    UIObject_setParent(self->m_keyLabel, canvas);
    rect.anchorMin = Vec2_set(0.35f, 0.75f);
    rect.anchorMax = Vec2_set(0.35f, 0.75f);
    rect.offsetMin = Vec2_set(-110.0f, -150.0f);
    rect.offsetMax = Vec2_set(110.0f, 150.0f);
    UIObject_setRect(self->m_keyLabel, rect);


    self->m_weaponLabel = UILabel_create("weapon-label", font);
    UILabel_setTextString(self->m_weaponLabel, "No weapon");
    UILabel_setAnchor(self->m_weaponLabel, Vec2_anchor_center);
    UILabel_setColor(self->m_weaponLabel, g_colors.orange2);
    UIObject_setParent(self->m_weaponLabel, canvas);
    rect.anchorMin = Vec2_set(0.35f, 0.70f);
    rect.anchorMax = Vec2_set(0.35f, 0.70f);
    rect.offsetMin = Vec2_set(-100.0f, 50.0f);
    rect.offsetMax = Vec2_set(100.0f, 80.0f);
    UIObject_setRect(self->m_weaponLabel, rect);

    // Création du label timer
    font = AssetManager_getFont(assets, FONT_BIG_BOLD);
    self->m_timerLabel = UILabel_create("timer-label", font);
    UILabel_setTextString(self->m_timerLabel, "00:00");
    UILabel_setAnchor(self->m_timerLabel, Vec2_anchor_center);
    UILabel_setColor(self->m_timerLabel, g_colors.orange2);
    UIObject_setParent(self->m_timerLabel, canvas);
    rect.anchorMin = Vec2_set(0.35f, 0.75f);
    rect.anchorMax = Vec2_set(0.35f, 0.75f);
    rect.offsetMin = Vec2_set(-120.0f, -275.f);
    rect.offsetMax = Vec2_set(120.0f, 200.0f);
    UIObject_setRect(self->m_timerLabel, rect);


    //Création de l'information pour lock/unlock
    font = AssetManager_getFont(assets, FONT_NORMAL);
    self->m_infoLabel = UILabel_create("indicatif-label", font);
    UILabel_setTextString(self->m_infoLabel, " Appuyer sur L pour lock/unlock l'UI");
    UILabel_setAnchor(self->m_infoLabel, Vec2_anchor_center);
    UILabel_setColor(self->m_infoLabel, g_colors.orange2);
    UIObject_setParent(self->m_infoLabel, canvas);
    rect.anchorMin = Vec2_set(0.20f, 0.6f);
    rect.anchorMax = Vec2_set(0.20f, 0.6f);
    rect.offsetMin = Vec2_set(10.0f, -190.0f);
    rect.offsetMax = Vec2_set(20.0f, -195.0f);
    UIObject_setRect(self->m_infoLabel, rect);


    //Création des boutons
    UIObject_setParent(self->m_buttonPanel, canvas);
    rect.anchorMin = Vec2_set(0.2f, 0.2f);
    rect.anchorMax = Vec2_set(0.2f, 0.2f);
    rect.offsetMin = Vec2_set(-100.f, -0.0f);
    rect.offsetMax = Vec2_set(110.f, 250.0f);
    UIObject_setRect(self->m_buttonPanel, rect);

    const char* buttonNames[5] = {
        "restart-button", "solution-button", "create_level_button",
        "settings-button", "quit-button"
    };
    GameUIAction buttonActions[5] = {
        GAME_UI_ACTION_RESTART_LEVEL,
        GAME_UI_ACTION_SHOW_SOLUTION,
        GAME_UI_ACTION_GENERATE_LEVEL,
        GAME_UI_ACTION_SHOW_GENERATION_SETTINGS,
        GAME_UI_ACTION_QUIT
    };
    const char* buttonLabels[5] = {
        "Restart", "Solution", "Generate", "Settings", "Return to menu"
    };

    font = AssetManager_getFont(assets, FONT_NORMAL);

    for (int i = 0; i < 5; ++i)
    {
        UIButton* button = UIButton_create(buttonNames[i], font);
        UIButton_setLabelString(button, buttonLabels[i]);
        UIButton_setOnClickCallback(button, GamePlayPage_onClick);
        UISelectable_setUserData(button, self);
        UISelectable_setUserId(button, (int)buttonActions[i]);
        UIStyle_setDefaultButton(button);

        UIObject_setParent(button, self->m_buttonPanel);

        rect.anchorMin = Vec2_set(0.15f, 0.6f);
        rect.anchorMax = Vec2_set(0.15f, 0.6f);
        rect.offsetMin = Vec2_set(10.0f, -180.0f + ((4 - i) * 35.0f));
        rect.offsetMax = Vec2_set(150.0f, -150.0f + ((4 - i) * 35.0f));
        UIObject_setRect(button, rect);

        UIFocusManager_addSelectable(self->m_focusManager, button);

        if (i == 0)
        {
            UIFocusManager_setFocused(self->m_focusManager, button);
        }
    }

    return self;
}

void GamePlayPage_destroy(GamePlayPage* self)
{
    if (!self) return;

    UIObject_destroy(self->m_keyLabel);
    UIObject_destroy(self->m_weaponLabel);
    UIObject_destroy(self->m_timerLabel);
    UIObject_destroy(self->m_buttonPanel);
    UIObject_destroy(self->m_infoLabel);
    UIObject_destroy(self->m_gameBlock);
    UIObject_destroy(self->m_UIBlock);
    UIFocusManager_destroy(self->m_focusManager);

    free(self);
}

void GamePlayPage_update(GamePlayPage* self, UIInput* input)
{
    GameCore* core = &(g_gameConfig.core);

    //Change les écritures sur les labels
    if (core->keyPickedUp)
    {
        UILabel_setTextString(self->m_keyLabel, "Key pickup !!");
    }
    else
    {
        UILabel_setTextString(self->m_keyLabel, "No key");
    }

    if (core->weaponPickedUp)
    {
        UILabel_setTextString(self->m_weaponLabel, "Weapon pickup !!");
    }
    else
    {
        UILabel_setTextString(self->m_weaponLabel, "No weapon");
    }

    // Mise à jour et affichage du timer
    if (g_gameConfig.showElapsedTime)
    {
        core->elapsedTime += Timer_getDelta(g_time);
        int totalSeconds = (int)core->elapsedTime;
        int minutes = totalSeconds / 60;
        int seconds = totalSeconds % 60;
        char timerText[16];
        snprintf(timerText, sizeof(timerText), "%02d:%02d", minutes, seconds);
        UILabel_setTextString(self->m_timerLabel, timerText);
    }
    else
    {
        UILabel_setTextString(self->m_timerLabel, "");
    }

    //Change les blocker sur UI et GAME
    if (g_gameConfig.usePlayInput)
    {
        self->m_UIBlock->m_color = (SDL_Color){ 128, 128, 128, 220 };
        self->m_gameBlock->m_color = (SDL_Color){ 128, 128, 128, 0 };
    }
    else
    {
        self->m_UIBlock->m_color = (SDL_Color){ 128, 128, 128, 0 };
        self->m_gameBlock->m_color = (SDL_Color){ 128, 128, 128, 220 };
    }

    //Action des boutons
    switch (self->m_nextAction)
    {
    case GAME_UI_ACTION_RESTART_LEVEL:
        restartGame(core);
        break;
    case GAME_UI_ACTION_GENERATE_LEVEL:
        initGame(core);
        break;
    case GAME_UI_ACTION_SHOW_SOLUTION:
        self->m_manager->m_nextAction = GAME_UI_ACTION_SHOW_SOLUTION;
        break;
    case GAME_UI_ACTION_SHOW_GENERATION_SETTINGS:
        self->m_manager->m_nextAction = GAME_UI_ACTION_OPEN_SETTINGS;
        self->m_manager->m_prevAction = GAME_UI_ACTION_RETURN_TO_GAME;
        break;
    case GAME_UI_ACTION_QUIT:
        self->m_manager->m_nextAction = GAME_UI_ACTION_OPEN_MAIN;
        break;
    default:
        break;
    }
    self->m_nextAction = GAME_UI_ACTION_NONE;

    UIFocusManager_update(self->m_focusManager, input);
}
