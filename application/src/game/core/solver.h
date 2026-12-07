/*
    Copyright (c) Arnaud BANNIER, Nicolas BODIN.
    Licensed under the MIT License.
    See LICENSE.md in the project root for license information.
*/

#pragma once

#include "settings.h"
#include "game_core.h"

#define HASH_CAPACITY 100003
#define MAX_MOVES 10000

//@brief Structure d'un noeud de la Queue
typedef struct QueueNode
{
    GameCore state;
    char moves[MAX_MOVES];
    int depth;
    struct QueueNode* next;
} QueueNode;

//@brief Structure de la Queue
typedef struct
{
    QueueNode* front;
    QueueNode* rear;
} Queue;

//@brief Structure d'une solution
typedef struct
{
    bool solvable;
    int solutionLength;
} SolvabilityResult;


// Queue functions
Queue* Queue_New();
void Queue_Enqueue(Queue* q, GameCore state, const char* moves, int depth);
bool Queue_Dequeue(Queue* q, GameCore* state, char* moves, int* depth);
void Queue_Delete(Queue* q);

// Solver functions
char* stateToKey(GameCore* game);
char* solveGame(GameCore* initial);
 

// Level generation
SolvabilityResult checkLevelSolvability(GameCore* game);
bool placeRandomElementForLevel(GameCore* game, CellType element);
void generateSolvableLevel(GameCore* game, int minMoves, int maxMoves, int maxAttempts);
void initGameWithRandomLevel(GameCore* game, bool useRandom, int difficulty);
void testRandomLevelGeneration(int numTests, int minMoves, int maxMoves);
