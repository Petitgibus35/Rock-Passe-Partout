/*
    Copyright (c) Arnaud BANNIER, Nicolas BODIN.
    Licensed under the MIT License.
    See LICENSE.md in the project root for license information.
*/

#include "game_core.h"
#include "hashmap.h"
#include "solver.h"
#include "game/game_config.h"
#include <stdlib.h>
#include <time.h>

const char* faceNames[] = { "Clé", "Casque", "Tête", "Sac", "Bouclier", "Hâche" };

//@brief Initialise l'état du cube avec les faces par défaut.
void initCubeState(CubeState* state)
{
    state->bottom = FACE_BOTTOM;
    state->top = FACE_TOP;
    state->front = FACE_FRONT;
    state->back = FACE_BACK;
    state->left = FACE_LEFT;
    state->right = FACE_RIGHT;
}

//@brief Initialise la base du jeu sans obstacles.
void initGameBase(GameCore* game)
{
    for (int i = 0; i < GAME_GRID_ROW_SIZE; i++)
    {
        for (int j = 0; j < GAME_GRID_COL_SIZE; j++)
        {
            game->grid[i][j] = CELL_EMPTY;
        }
    }

    game->heroPos.x = rand() % (GAME_GRID_COL_SIZE - 2) + 1;
    game->heroPos.y = rand() % (GAME_GRID_ROW_SIZE - 2) + 1;
    initCubeState(&game->heroState);

    game->keyPickedUp = false;
    game->weaponPickedUp = false;
    game->elapsedTime = 0.0f;

    contour(game);

    // Placer la clé aléatoirement
    placeRandomElement(game, CELL_KEY);
    

    // Position de la porte de sortie
    game->gatePos.x = 3;
    game->gatePos.y = 1;
}

//@brief Initialise le jeu avec une génération procédurale utilisant les paramètres de g_gameConfig.
void initGame(GameCore* game)
{
    clock_t startTime = clock();

    int maxRetries = 10000000;
    int retry = 0;

    // Récupérer les paramètres de génération depuis g_gameConfig
    int numPillars = g_gameConfig.numPillars;
    int numCrates = g_gameConfig.numCrates;
    int numCrystals = g_gameConfig.numCrystals;

    // Déterminer les bornes de coups selon la difficulté
    int minMoves, maxMoves;
    switch (g_gameConfig.difficulty)
    {
    case GAME_DIFFICULTY_STARTER:
        minMoves = 6;
        maxMoves = 10;
        break;
    case GAME_DIFFICULTY_JUNIOR:
        minMoves = 10;
        maxMoves = 16;
        break;
    case GAME_DIFFICULTY_EXPERT:
        minMoves = 16;
        maxMoves = 24;
        break;
    case GAME_DIFFICULTY_MASTER:
        minMoves = 24;
        maxMoves = 34;
        break;
    case GAME_DIFFICULTY_WIZARD:
        minMoves = 34;
        maxMoves = 100000;
        break;
    default:
        minMoves = 6;
        maxMoves = 10;
        break;
    }



    do
    {
        retry++;

        // Génération aléatoire à chaque appel
        initGameBase(game);

        bool placementSuccess = true;

        // Placer les colonnes (pillars)
        for (int i = 0; i < numPillars; i++)
        {
            if (!placeRandomElement(game, CELL_PILLAR))
            {
                placementSuccess = false;
                break;
            }
        }

        if (!placementSuccess)
            continue;

        // Placer les caisses (crates)
        for (int i = 0; i < numCrates; i++)
        {
            if (!placeRandomElement(game, CELL_CRATE))
            {
                placementSuccess = false;
                break;
            }
        }

        if (!placementSuccess)
            continue;

        if (rand() % 10 < 5)
        {
            if (placeRandomElement(game, CELL_MONSTER))
            {
                placeRandomElement(game, CELL_WEAPON);
            }
        }

        // Placer les cristaux
        for (int i = 0; i < numCrystals; i++)
        {
            if (!placeRandomElement(game, CELL_CRYSTAL))
            {
                placementSuccess = false;
                break;
            }
        }

        if (!placementSuccess)
            continue;



        // Vérifier que le niveau est réellement solvable avec le solveur complet
        SolvabilityResult solvability = checkLevelSolvability(game);
        if (solvability.solvable &&
            solvability.solutionLength >= minMoves &&
            solvability.solutionLength <= maxMoves)
        {
            clock_t endTime = clock();
            double elapsedTime = (double)(endTime - startTime) / CLOCKS_PER_SEC;
            break;
        }

    } while (retry < maxRetries);

    // Si on n'a pas réussi après maxRetries, créer un niveau minimal garanti valide
    if (retry >= maxRetries)
    {
        clock_t endTime = clock();
        double elapsedTime = (double)(endTime - startTime) / CLOCKS_PER_SEC;
        initGameBase(game);
    }

    for (int i = 0; i < GAME_GRID_ROW_SIZE; i++)
    {
        for (int j = 0; j < GAME_GRID_COL_SIZE; j++)
        {
            game->initGrid[i][j] = game->grid[i][j];
        }
    }
    game->initHeroPos = game->heroPos;
}

//@brief Redémarre le jeu en réinitialisant l'état.
void restartGame(GameCore* game)
{
    for (int i = 0; i < GAME_GRID_ROW_SIZE; i++)
    {
        for (int j = 0; j < GAME_GRID_COL_SIZE; j++)
        {
            game->grid[i][j] = game->initGrid[i][j];
        }
    }
    initCubeState(&game->heroState);
    game->keyPickedUp = false; 
    game->weaponPickedUp = false;
    game->heroPos = game->initHeroPos;
    game->elapsedTime = 0.0f;
}

//@brief Vérifie si une position est accessible depuis une autre position.
bool isPositionAccessible(GameCore* game, int targetX, int targetY, int startX, int startY)
{
    // BFS simple pour vérifier l'accessibilité
    bool visited[GAME_GRID_ROW_SIZE][GAME_GRID_COL_SIZE] = { false };
    int queue[GAME_GRID_ROW_SIZE * GAME_GRID_COL_SIZE][2] = { { 0 } };
    int front = 0, rear = 0;

    queue[rear][0] = startX;
    queue[rear][1] = startY;
    rear++;
    visited[startY][startX] = true;

    int dx[] = { 0, 0, -1, 1 };
    int dy[] = { -1, 1, 0, 0 };

    while (front < rear)
    {
        int x = queue[front][0];
        int y = queue[front][1];
        front++;

        if (x == targetX && y == targetY)
            return true;

        for (int i = 0; i < 4; i++)
        {
            int nx = x + dx[i];
            int ny = y + dy[i];

            if (nx >= 1 && nx < GAME_GRID_COL_SIZE - 1 &&
                ny >= 1 && ny < GAME_GRID_ROW_SIZE - 1 &&
                !visited[ny][nx])
            {
                CellType cell = game->grid[ny][nx];
                // On peut traverser les cases vides, clés, armes, cristaux, portes
                if (cell == CELL_EMPTY || cell == CELL_KEY ||
                    cell == CELL_WEAPON || cell == CELL_CRYSTAL ||
                    cell == CELL_GATE || cell == CELL_MONSTER)
                {
                    visited[ny][nx] = true;
                    queue[rear][0] = nx;
                    queue[rear][1] = ny;
                    rear++;
                }
            }
        }
    }

    return false;
}

//@brief Vérifie si le niveau est valide selon les critères définis.
bool isLevelValid(GameCore* game)
{
    // Vérifier que le héros peut accéder à la clé
    int keyX = -1, keyY = -1;
    for (int i = 0; i < GAME_GRID_ROW_SIZE; i++)
    {
        for (int j = 0; j < GAME_GRID_COL_SIZE; j++)
        {
            if (game->grid[i][j] == CELL_KEY)
            {
                keyX = j;
                keyY = i;
                break;
            }
        }
        if (keyX != -1) break;
    }

    if (keyX == -1) return false;

    if (!isPositionAccessible(game, keyX, keyY, game->heroPos.x, game->heroPos.y))
        return false;

    // Vérifier que le héros peut accéder à la porte
    if (!isPositionAccessible(game, game->gatePos.x, game->gatePos.y,
        game->heroPos.x, game->heroPos.y))
        return false;

    // Compter le nombre de cases accessibles autour du héros
    int dx[] = { 0, 0, -1, 1 };
    int dy[] = { -1, 1, 0, 0 };
    int accessibleCount = 0;

    for (int i = 0; i < 4; i++)
    {
        int nx = game->heroPos.x + dx[i];
        int ny = game->heroPos.y + dy[i];

        if (isValidPos(nx, ny))
        {
            CellType cell = game->grid[ny][nx];
            if (cell != CELL_CRATE && cell != CELL_PILLAR && cell != CELL_WALL)
                accessibleCount++;
        }
    }

    // Le héros doit avoir au moins 2 cases accessibles adjacentes
    if (accessibleCount < 2) return false;

    // Compter le nombre total de cases accessibles depuis la position du héros
    int totalAccessible = countAccessibleCells(game, game->heroPos.x, game->heroPos.y);

    // Le niveau doit avoir au moins 8 cases accessibles au total pour avoir de la liberté
    if (totalAccessible < 8) return false;

    return true;
}

//@brief Compte le nombre de cases accessibles depuis une position donnée.
int countAccessibleCells(GameCore* game, int startX, int startY)
{
    bool visited[GAME_GRID_ROW_SIZE][GAME_GRID_COL_SIZE] = { false };
    int queue[GAME_GRID_ROW_SIZE * GAME_GRID_COL_SIZE][2] = { { 0 } };
    int front = 0, rear = 0;
    int count = 0;

    queue[rear][0] = startX;
    queue[rear][1] = startY;
    rear++;
    visited[startY][startX] = true;
    count++;

    int dx[] = { 0, 0, -1, 1 };
    int dy[] = { -1, 1, 0, 0 };

    while (front < rear)
    {
        int x = queue[front][0];
        int y = queue[front][1];
        front++;

        for (int i = 0; i < 4; i++)
        {
            int nx = x + dx[i];
            int ny = y + dy[i];

            if (nx >= 1 && nx < GAME_GRID_COL_SIZE - 1 &&
                ny >= 1 && ny < GAME_GRID_ROW_SIZE - 1 &&
                !visited[ny][nx])
            {
                CellType cell = game->grid[ny][nx];
                if (cell == CELL_EMPTY || cell == CELL_KEY ||
                    cell == CELL_WEAPON || cell == CELL_CRYSTAL ||
                    cell == CELL_GATE || cell == CELL_MONSTER)
                {
                    visited[ny][nx] = true;
                    queue[rear][0] = nx;
                    queue[rear][1] = ny;
                    rear++;
                    count++;
                }
            }
        }
    }

    return count;
}

//@brief Place un élément aléatoire
bool placeRandomElement(GameCore* game, CellType element)
{
    int attempts = 0;
    int maxAttempts = 1000000;

    while (attempts < maxAttempts)
    {
        int x = rand() % (GAME_GRID_COL_SIZE - 2) + 1;
        int y = rand() % (GAME_GRID_ROW_SIZE - 2) + 1;

        // Vérifier que la case est vide et pas la position du héros ou de la clé
        if (game->grid[y][x] == CELL_EMPTY &&
            !(x == game->heroPos.x && y == game->heroPos.y))
        {
            // Placer temporairement l'élément
            game->grid[y][x] = element;

            // Vérifier que le niveau reste valide
            if (isLevelValid(game))
            {
                return true;
            }

            // Sinon, retirer l'élément et réessayer
            game->grid[y][x] = CELL_EMPTY;
        }
        attempts++;
    }
    return false;
}

//@brief Crée le contour du niveau avec des murs et une porte.
void contour(GameCore* game)
{
    for (int x = 0; x < GAME_GRID_COL_SIZE; x++)
    {
        game->grid[0][x] = CELL_WALL;
        game->grid[GAME_GRID_ROW_SIZE - 1][x] = CELL_WALL;
    }

    for (int y = 0; y < GAME_GRID_ROW_SIZE; y++)
    {
        game->grid[y][0] = CELL_WALL;
        game->grid[y][GAME_GRID_COL_SIZE - 1] = CELL_WALL;
    }
    game->grid[0][3] = CELL_GATE;
}

//@brief Fait pivoter le cube vers la droite.
void rotateCubeRight(CubeState* state)
{
    CubeFace temp = state->front;
    state->front = state->left;
    state->left = state->back;
    state->back = state->right;
    state->right = temp;
}

//@brief Fait pivoter le cube vers la gauche.
void rotateCubeLeft(CubeState* state)
{
    CubeFace temp = state->front;
    state->front = state->right;
    state->right = state->back;
    state->back = state->left;
    state->left = temp;
}

//@brief Fait pivoter le cube vers le haut.
void rotateCubeUp(CubeState* state)
{
    CubeFace temp = state->front;
    state->front = state->bottom;
    state->bottom = state->back;
    state->back = state->top;
    state->top = temp;
}

//@brief Fait pivoter le cube vers le bas.
void rotateCubeDown(CubeState* state)
{
    CubeFace temp = state->front;
    state->front = state->top;
    state->top = state->back;
    state->back = state->bottom;
    state->bottom = temp;
}

//@brief Fait rouler le cube vers le haut.
void rollUp(CubeState* state)
{
    rotateCubeUp(state);
}

//@brief Fait rouler le cube vers le bas.
void rollDown(CubeState* state)
{
    rotateCubeDown(state);
}

//@brief Fait rouler le cube vers la droite.
void rollRight(CubeState* state)
{
    CubeFace temp = state->right;
    state->right = state->bottom;
    state->bottom = state->left;
    state->left = state->top;
    state->top = temp;
}

//@brief Fait rouler le cube vers la gauche.
void rollLeft(CubeState* state)
{
    CubeFace temp = state->left;
    state->left = state->bottom;
    state->bottom = state->right;
    state->right = state->top;
    state->top = temp;
}

//@brief Vérifie si une position est valide dans la grille de jeu.
bool isValidPos(int x, int y)
{
    return (x >= 1) && (x < GAME_GRID_COL_SIZE - 1) && (y >= 1) && (y < GAME_GRID_ROW_SIZE - 1);
}

//@brief Vérifie si le héros peut se déplacer vers une nouvelle position avec un nouvel état.
bool canMoveTo(GameCore* game, int newX, int newY, CubeState* newState)
{
    if (!isValidPos(newX, newY))
    {
        return false;
    }

    CellType cell = game->grid[newY][newX];

    if (cell == CELL_CRATE || cell == CELL_PILLAR)
    {
        return false;
    }

    if (cell == CELL_MONSTER && !game->weaponPickedUp)
    {
        return false;
    }

    // Cristaux : franchissables seulement si la face clé (FACE_BOTTOM) est vers le sol
    // ET si la clé n'a pas encore été ramassée
    if (cell == CELL_CRYSTAL)
    {
        if (game->keyPickedUp || newState->bottom != FACE_BOTTOM)
        {
            return false;
        }
    }

    if (cell == CELL_KEY && !game->keyPickedUp)
    {
        if (newState->bottom != FACE_BOTTOM) return false;
    }

    return true;
}

//@brief Vérifie si le héros peut effectuer une rotation.
bool canRotate(GameCore* game)
{
    if (game->heroState.bottom != FACE_RIGHT) return false;

    int x = game->heroPos.x;
    int y = game->heroPos.y;

    int dx[] = { -1, 1, 0, 0 };
    int dy[] = { 0, 0, -1, 1 };

    for (int i = 0; i < 4; i++)
    {
        int nx = x + dx[i];
        int ny = y + dy[i];

        if (isValidPos(nx, ny))
        {
            CellType cell = game->grid[ny][nx];

            if (cell == CELL_CRATE) return false;
            if (cell == CELL_MONSTER && !game->weaponPickedUp) return false;
        }
    }

    return true;
}

//@brief Déplace le héros dans une direction donnée.
bool moveHero(GameCore* game, int direction)
{
    int dx[] = { 0, 0, -1, 1 };
    int dy[] = { -1, 1, 0, 0 };

    int newX = game->heroPos.x + dx[direction];
    int newY = game->heroPos.y + dy[direction];

    CubeState newState = game->heroState;

    switch (direction)
    {
    case 0: rollUp(&newState); break;
    case 1: rollDown(&newState); break;
    case 2: rollLeft(&newState); break;
    case 3: rollRight(&newState);  break;
    }

    if (!canMoveTo(game, newX, newY, &newState))
    {
        return false;
    }

    CellType cell = game->grid[newY][newX];

    if (cell == CELL_KEY && !game->keyPickedUp && newState.bottom == FACE_BOTTOM)
    {
        game->keyPickedUp = true;
        game->grid[newY][newX] = CELL_EMPTY;
    }

    if (cell == CELL_WEAPON && !game->weaponPickedUp && newState.right == FACE_RIGHT)
    {
        game->weaponPickedUp = true;
        game->grid[newY][newX] = CELL_EMPTY;

        for (int i = 0; i < GAME_GRID_ROW_SIZE; i++)
        {
            for (int j = 0; j < GAME_GRID_COL_SIZE; j++)
            {
                if (game->grid[i][j] == CELL_MONSTER)
                {
                    game->grid[i][j] = CELL_EMPTY;
                }
            }
        }
    }

    game->heroPos.x = newX;
    game->heroPos.y = newY;
    game->heroState = newState;

    return true;
}

//@brief Fait pivoter le héros dans une direction donnée.
bool rotateHero(GameCore* game, int direction)
{
    if (!canRotate(game)) return false;

    if (direction == 0)
    {
        rotateCubeLeft(&game->heroState);
    }
    else
    {
        rotateCubeRight(&game->heroState);
    }

    return true;
}

//@brief Vérifie si le jeu est résolu.
bool isSolved(GameCore* game)
{
    if (!game->keyPickedUp) return false;

    if (game->heroPos.x != game->gatePos.x ||
        game->heroPos.y != game->gatePos.y) return false;

    if (game->heroState.bottom != FACE_BOTTOM || game->heroState.front != FACE_FRONT) return false;

    return true;
}
