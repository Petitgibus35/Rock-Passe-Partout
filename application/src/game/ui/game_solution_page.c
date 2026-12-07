#include "game/ui/game_solution_page.h"
#include "game/ui/game_ui_manager.h"
#include "game/scene.h"
#include "game/game_config.h"
#include "game/core/solver.h"
#include "common/ui_style.h"

static void GameSolutionPage_onClick(void* selectable)
{
    GameSolutionPage* self = (GameSolutionPage*)UISelectable_getUserData(selectable);
    assert(self && "self must not be NULL");

    int action = UISelectable_getUserId(selectable);
    assert(action >= 0 && action < GAME_UI_ACTION_COUNT && "Invalid action id");

    self->m_nextAction = action;

}

static void GameSolutionPage_updateLabels(GameSolutionPage* self)
{
    SolutionState* sv = &g_gameConfig.solutionViewer;
    char buffer[32];

    // Mettre à jour le label de numéro d'étape
    snprintf(buffer, sizeof(buffer), "%d / %d", sv->currentStep, sv->totalSteps);
    UILabel_setTextString(self->m_numberLabel, buffer);

    // Mettre à jour le label du mouvement actuel
    if (sv->currentStep < sv->totalSteps)
    {
        const char* moveDesc = GameConfig_getMoveDescription(sv->moves[sv->currentStep]);
        UILabel_setTextString(self->m_moveLabel, moveDesc);
    }
    else
    {
        UILabel_setTextString(self->m_moveLabel, "FIN");
    }
}

GameSolutionPage* GameSolutionPage_create(Scene* scene, GameUIManager* manager)
{
    UICanvas* canvas = manager->m_canvas;
    AssetManager* assets = Scene_getAssetManager(scene);
    UIRect rect = { 0 };
    TTF_Font* font = NULL;

    GameSolutionPage* self = (GameSolutionPage*)calloc(1, sizeof(GameSolutionPage));
    AssertNew(self);

    self->m_manager = manager;
    self->m_scene = scene;
    self->m_mainPanel = UIObject_create("main-panel");
    self->m_nextAction = GAME_UI_ACTION_NONE;
    self->m_focusManager = UIFocusManager_create();
    self->m_solutionInitialized = false;
    UIFocusManager_setCanvas(self->m_focusManager, canvas);

    UIObject_setParent(self->m_mainPanel, canvas);

    rect.anchorMin = Vec2_set(0.25f, 0.2f);
    rect.anchorMax = Vec2_set(0.25f, 0.2f);
    rect.offsetMin = Vec2_set(-150.f, 20.f);
    rect.offsetMax = Vec2_set(+150.f, 180.f);
    UIObject_setRect(self->m_mainPanel, rect);

    UIGridLayout* layout = UIGridLayout_create("main-layout", 4, 1);
    UIObject_setParent(layout, self->m_mainPanel);
    UIGridLayout_setRowSizes(layout, 20.0f);
    UIGridLayout_setRowSpacings(layout, 10.f);

    font = AssetManager_getFont(assets, FONT_BIG_BOLD);
    UILabel* titleLabel = UILabel_create("title-label", font);
    UILabel_setTextString(titleLabel, "Solution");
    UILabel_setAnchor(titleLabel, Vec2_anchor_center);
    UILabel_setColor(titleLabel, g_colors.orange2);
    UIGridLayout_addObject(layout, titleLabel, 0, 0, 1, 1);

    UIObject* navContainer = UIObject_create("nav-container");
    UIGridLayout_addObject(layout, navContainer, 1, 0, 1, 1);

    UIGridLayout* navLayout = UIGridLayout_create("nav-layout", 1, 4);
    UIObject_setParent(navLayout, navContainer);
    UIGridLayout_setColumnSizes(navLayout, 40.0f);
    UIGridLayout_setColumnSpacings(navLayout, 10.f);

    font = AssetManager_getFont(assets, FONT_BOLD);
    UILabel* stepsLabel = UILabel_create("steps-label", font);
    UILabel_setTextString(stepsLabel, "Steps");
    UILabel_setAnchor(stepsLabel, Vec2_anchor_center);
    UILabel_setColor(stepsLabel, g_colors.white);
    UIGridLayout_addObject(navLayout, stepsLabel, 0, 0, 1, 1);

    UIButton* leftButton = UIButton_create("left-button", font);
    UIButton_setLabelString(leftButton, "<");
    UIButton_setOnClickCallback(leftButton, GameSolutionPage_onClick);
    UISelectable_setUserData(leftButton, self);
    UISelectable_setUserId(leftButton, (int)GAME_UI_ACTION_PREV_STEP);
    UIGridLayout_addObject(navLayout, leftButton, 0, 1, 1, 1);

    self->m_numberLabel = UILabel_create("number-label", font);
    UILabel_setTextString(self->m_numberLabel, "0 / 0");
    UILabel_setAnchor(self->m_numberLabel, Vec2_anchor_center);
    UILabel_setColor(self->m_numberLabel, g_colors.white);
    UIGridLayout_addObject(navLayout, self->m_numberLabel, 0, 2, 1, 1);

    UIButton* rightButton = UIButton_create("right-button", font);
    UIButton_setLabelString(rightButton, ">");
    UIButton_setOnClickCallback(rightButton, GameSolutionPage_onClick);
    UISelectable_setUserData(rightButton, self);
    UISelectable_setUserId(rightButton, (int)GAME_UI_ACTION_NEXT_STEP);
    UIGridLayout_addObject(navLayout, rightButton, 0, 3, 1, 1);

    // Label pour afficher le mouvement actuel
    self->m_moveLabel = UILabel_create("move-label", font);
    UILabel_setTextString(self->m_moveLabel, "...");
    UILabel_setAnchor(self->m_moveLabel, Vec2_anchor_center);
    UILabel_setColor(self->m_moveLabel, g_colors.white);
    UIGridLayout_addObject(layout, self->m_moveLabel, 2, 0, 1, 1);

    UIButton* backButton = UIButton_create("back-button", font);
    UIButton_setLabelString(backButton, "Back to game");
    UIButton_setOnClickCallback(backButton, GameSolutionPage_onClick);
    UISelectable_setUserData(backButton, self);
    UISelectable_setUserId(backButton, (int)GAME_UI_ACTION_RETURN_TO_GAME);
    UIGridLayout_addObject(layout, backButton, 3, 0, 1, 1);

    UIFocusManager_addSelectable(self->m_focusManager, leftButton);
    UIFocusManager_addSelectable(self->m_focusManager, rightButton);
    UIFocusManager_addSelectable(self->m_focusManager, backButton);

    // Calculer la solution à partir de l'état actuel du jeu
    GameConfig_clearSolution();
    char* solution = solveGame(&g_gameConfig.core);
    if (solution)
    {
        GameConfig_setSolution(solution);
        GameConfig_initSolutionViewer();
        self->m_solutionInitialized = true;
        GameSolutionPage_updateLabels(self);
    }

    return self;
}

void GameSolutionPage_destroy(GameSolutionPage* self)
{
    if (!self) return;

    if (self->m_solutionInitialized)
    {
        GameConfig_exitSolutionViewer();
    }

    UIObject_destroy(self->m_mainPanel);
    UIFocusManager_destroy(self->m_focusManager);

    free(self);
}

void GameSolutionPage_update(GameSolutionPage* self, UIInput* input)
{
    UIFocusManager_update(self->m_focusManager, input);

    switch (self->m_nextAction)
    {
    case GAME_UI_ACTION_NEXT_STEP:
        GameConfig_solutionViewerNextStep();
        GameSolutionPage_updateLabels(self);
        break;
    case GAME_UI_ACTION_PREV_STEP:
        GameConfig_solutionViewerPrevStep();
        GameSolutionPage_updateLabels(self);
        break;
    case GAME_UI_ACTION_RETURN_TO_GAME:
         
        self->m_manager->m_nextAction = GAME_UI_ACTION_RETURN_TO_GAME;
        
        break;
    default:
        break;
    }
    self->m_nextAction = GAME_UI_ACTION_NONE;
}
