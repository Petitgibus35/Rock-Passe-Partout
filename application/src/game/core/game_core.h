/*
    Copyright (c) Arnaud BANNIER, Nicolas BODIN.
    Licensed under the MIT License.
    See LICENSE.md in the project root for license information.
*/

#pragma once

#include "settings.h"

#define GAME_GRID_COL_SIZE 7
#define GAME_GRID_ROW_SIZE 6


typedef enum
{
    FACE_BOTTOM = 0,
    FACE_TOP = 1,
    FACE_FRONT = 2,
    FACE_BACK = 3,
    FACE_LEFT = 4,
    FACE_RIGHT = 5
} CubeFace;

typedef struct
{
    CubeFace bottom;
    CubeFace top;
    CubeFace front;
    CubeFace back;
    CubeFace left;
    CubeFace right;
} CubeState;

typedef enum
{
    CELL_EMPTY = 0,
    CELL_CRATE,
    CELL_PILLAR,
    CELL_CRYSTAL,
    CELL_MONSTER,
    CELL_KEY,
    CELL_WEAPON,
    CELL_GATE,
    CELL_WALL,
} CellType;

typedef struct
{
    int x;
    int y;
} Position;

typedef struct GameCore
{
    CellType grid[GAME_GRID_ROW_SIZE][GAME_GRID_COL_SIZE];
    CellType initGrid[GAME_GRID_ROW_SIZE][GAME_GRID_COL_SIZE];
    Position initHeroPos;
    Position heroPos;
    CubeState heroState;
    bool keyPickedUp;
    bool weaponPickedUp;
    Position gatePos;
    float elapsedTime;
} GameCore;


void initCubeState(CubeState* state);
void contour(GameCore* game);
void initGame(GameCore* game);
void initGameBase(GameCore* game);
void restartGame(GameCore* game);
void rotateCubeRight(CubeState* state);
void rotateCubeLeft(CubeState* state);
void rotateCubeUp(CubeState* state);
void rotateCubeDown(CubeState* state);
void rollUp(CubeState* state);
void rollDown(CubeState* state);
void rollRight(CubeState* state);
void rollLeft(CubeState* state);
bool isValidPos(int x, int y);
bool canMoveTo(GameCore* game, int newX, int newY, CubeState* newState);
bool canRotate(GameCore* game);
bool moveHero(GameCore* game, int direction);
bool rotateHero(GameCore* game, int direction);
bool isSolved(GameCore* game);
bool isLevelValid(GameCore* game);
bool placeRandomElement(GameCore* game, CellType element);
bool isPositionAccessible(GameCore* game, int targetX, int targetY, int startX, int startY);
int countAccessibleCells(GameCore* game, int startX, int startY);
