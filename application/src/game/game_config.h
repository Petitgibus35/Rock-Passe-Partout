/*
    Copyright (c) Arnaud BANNIER, Nicolas BODIN.
    Licensed under the MIT License.
    See LICENSE.md in the project root for license information.
*/

#pragma once

#include "settings.h"
#include "common/common.h"
#include "game/core/game_core.h"

#define MAX_SOLUTION_STEPS 256

typedef enum GameDifficulty
{
    GAME_DIFFICULTY_STARTER = 0,
    GAME_DIFFICULTY_JUNIOR,
    GAME_DIFFICULTY_EXPERT,
    GAME_DIFFICULTY_MASTER,
    GAME_DIFFICULTY_WIZARD,
    GAME_DIFFICULTY_COUNT
} GameDifficulty;

typedef struct SolutionState
{
    GameCore states[MAX_SOLUTION_STEPS];
    char moves[MAX_SOLUTION_STEPS];
    int totalSteps;
    int currentStep;
    float savedElapsedTime;
} SolutionState;

typedef struct GameConfig
{
    GameScene nextScene;
    GameCore core;
    bool showElapsedTime;
    bool inLevel;
    bool usePlayInput;
    GameDifficulty difficulty;
    int numPillars;
    int numCrates;
    int numCrystals;
    char* currentSolution;
    int currentSolutionIndex;
    SolutionState solutionViewer;
    bool inSolutionViewer;
    bool victory;
} GameConfig;

void GameConfig_init();
void GameConfig_setSolution(char* solution);
void GameConfig_clearSolution();
char GameConfig_getNextMove();

// Fonctions pour le visualiseur de solution
void GameConfig_initSolutionViewer();
void GameConfig_solutionViewerNextStep();
void GameConfig_solutionViewerPrevStep();
void GameConfig_exitSolutionViewer();
const char* GameConfig_getMoveDescription(char move);

extern GameConfig g_gameConfig;
