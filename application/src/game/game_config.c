/*
    Copyright (c) Arnaud BANNIER, Nicolas BODIN.
    Licensed under the MIT License.
    See LICENSE.md in the project root for license information.
*/

#include "game/game_config.h"
#include "common/assets.h"
#include "common/common.h"

GameConfig g_gameConfig = { 0 };

//@brief initialise le GameConfig au valeur souhaiter
void GameConfig_init()
{
    memset(&g_gameConfig, 0, sizeof(GameConfig));
    g_gameConfig.nextScene = GAME_SCENE_MAIN;
    g_gameConfig.inLevel = false;
    g_gameConfig.usePlayInput = false;
    g_gameConfig.difficulty = GAME_DIFFICULTY_STARTER;
    g_gameConfig.numPillars = 1;
    g_gameConfig.numCrates = 1;
    g_gameConfig.numCrystals = 0;
    g_gameConfig.currentSolution = NULL;
    g_gameConfig.currentSolutionIndex = 0;
    g_gameConfig.inSolutionViewer = false;
    g_gameConfig.victory = false;
    memset(&g_gameConfig.solutionViewer, 0, sizeof(SolutionState));
}

//@brief Initialise la solution à la génération du problème
void GameConfig_setSolution(char* solution)
{
    GameConfig_clearSolution();
    g_gameConfig.currentSolution = solution;
    g_gameConfig.currentSolutionIndex = 0;
}

//@brief clear la solution actuel
void GameConfig_clearSolution()
{
    if (g_gameConfig.currentSolution)
    {
        free(g_gameConfig.currentSolution);
        g_gameConfig.currentSolution = NULL;
    }
    g_gameConfig.currentSolutionIndex = 0;
}

//@brief va au prochain mouvement
char GameConfig_getNextMove()
{
    if (!g_gameConfig.currentSolution)
        return '\0';

    int len = (int)strlen(g_gameConfig.currentSolution);
    if (g_gameConfig.currentSolutionIndex >= len)
        return '\0';

    return g_gameConfig.currentSolution[g_gameConfig.currentSolutionIndex];
}

//@brief affiche l'action faites
const char* GameConfig_getMoveDescription(char move)
{
    switch (move)
    {
    case 'z': return "HAUT";
    case 's': return "BAS";
    case 'q': return "GAUCHE";
    case 'd': return "DROITE";
    case 'a': return "ROT. GAUCHE";
    case 'e': return "ROT. DROITE";
    default: return "FIN";
    }
}

//@brief initialise l'affiche de la solution
void GameConfig_initSolutionViewer()
{
    SolutionState* sv = &g_gameConfig.solutionViewer;

    // Sauvegarder le temps écoulé avant d'entrer dans le viewer
    sv->savedElapsedTime = g_gameConfig.core.elapsedTime;

    // Sauvegarder l'état initial
    sv->states[0] = g_gameConfig.core;
    sv->totalSteps = 0;
    sv->currentStep = 0;

    if (!g_gameConfig.currentSolution)
        return;

    int len = (int)strlen(g_gameConfig.currentSolution);
    if (len > MAX_SOLUTION_STEPS - 1)
        len = MAX_SOLUTION_STEPS - 1;

    // Simuler tous les mouvements et sauvegarder chaque état
    GameCore tempCore = g_gameConfig.core;

    for (int i = 0; i < len; i++)
    {
        char move = g_gameConfig.currentSolution[i];
        sv->moves[i] = move;

        // Appliquer le mouvement
        switch (move)
        {
        case 'z': moveHero(&tempCore, 0); break;
        case 's': moveHero(&tempCore, 1); break;
        case 'q': moveHero(&tempCore, 2); break;
        case 'd': moveHero(&tempCore, 3); break;
        case 'a': rotateHero(&tempCore, 0); break;
        case 'e': rotateHero(&tempCore, 1); break;
        }

        // Sauvegarder l'état après le mouvement
        sv->states[i + 1] = tempCore;
    }

    sv->totalSteps = len;
    sv->currentStep = 0;
    g_gameConfig.inSolutionViewer = true;

    // Mettre le jeu à l'état initial de la solution
    g_gameConfig.core = sv->states[0];
}

//@brief permet de voir la prochain étape de la solution
void GameConfig_solutionViewerNextStep()
{
    SolutionState* sv = &g_gameConfig.solutionViewer;

    if (sv->currentStep < sv->totalSteps)
    {
        sv->currentStep++;
        g_gameConfig.core = sv->states[sv->currentStep];
    }
}

//@brief permet de voir l'étape précédente de la solution
void GameConfig_solutionViewerPrevStep()
{
    SolutionState* sv = &g_gameConfig.solutionViewer;

    if (sv->currentStep > 0)
    {
        sv->currentStep--;
        g_gameConfig.core = sv->states[sv->currentStep];
    }
}

//@brief quitte la solution en conservant la progression
void GameConfig_exitSolutionViewer()
{
    SolutionState* sv = &g_gameConfig.solutionViewer;

    g_gameConfig.inSolutionViewer = false;

    // Conserver l'état actuel de la solution (position du joueur, objets ramassés, etc.)
    // au lieu de faire un restart
    g_gameConfig.core = sv->states[sv->currentStep];

    // Restaurer le timer sauvegardé
    g_gameConfig.core.elapsedTime = sv->savedElapsedTime;
}
