/*
    Copyright (c) Arnaud BANNIER, Nicolas BODIN.
    Licensed under the MIT License.
    See LICENSE.md in the project root for license information.
*/

#include "solver.h"
#include "hashmap.h"
 

//=========== Fonctions Queue ===========


//@brief Crée une nouvelle Queue.   
Queue* Queue_New()
{
    Queue* q = (Queue*)malloc(sizeof(Queue));
    if (!q) exit(1);
    q->front = q->rear = NULL;
    return q;
}

//@brief Ajoute un état du jeu à la Queue.
void Queue_Enqueue(Queue* q, GameCore state, const char* moves, int depth)
{
    QueueNode* node = (QueueNode*)malloc(sizeof(QueueNode));
    if (!node) exit(1);
    node->state = state;
    strcpy(node->moves, moves);
    node->depth = depth;
    node->next = NULL;

    if (q->rear == NULL)
    {
        q->front = q->rear = node;
        return;
    }

    q->rear->next = node;
    q->rear = node;
}

//@brief Retire et retourne l'état du jeu en tête de la Queue.
bool Queue_Dequeue(Queue* q, GameCore* state, char* moves, int* depth)
{
    if (q->front == NULL) return false;

    QueueNode* temp = q->front;
    *state = temp->state;
    strcpy(moves, temp->moves);
    *depth = temp->depth;

    q->front = q->front->next;
    if (q->front == NULL) q->rear = NULL;

    free(temp);
    return true;
}

//@brief Supprime la Queue et libère la mémoire.
void Queue_Delete(Queue* q)
{
    if (!q) return;
    while (q->front != NULL)
    {
        QueueNode* temp = q->front;
        q->front = q->front->next;
        free(temp);
    }
    free(q);
}

//=========== Fonctions du solveur ===========


//@brief Génère une clé unique pour l'état du jeu.
char* stateToKey(GameCore* game)
{
    static char key[256];
    sprintf(key, "%d,%d,%d,%d,%d,%d,%d,%d,%d,%d",
        game->heroPos.x, game->heroPos.y,
        game->heroState.bottom, game->heroState.top,
        game->heroState.front, game->heroState.back,
        game->heroState.left, game->heroState.right,
        game->keyPickedUp ? 1 : 0,
        game->weaponPickedUp ? 1 : 0);
    return key;
}

//@brief Résout le jeu en utilisant une recherche en largeur 
char* solveGame(GameCore* initial)
{
    HashMap* visited = HashMap_New(HASH_CAPACITY);
    Queue* queue = Queue_New();

    char initialMoves[MAX_MOVES] = "";
    Queue_Enqueue(queue, *initial, initialMoves, 0);
    HashMap_Insert(visited, stateToKey(initial), (void*)1);

    int explored = 0;

    while (queue->front != NULL)
    {
        GameCore current;
        char moves[MAX_MOVES];
        int depth;

        Queue_Dequeue(queue, &current, moves, &depth);
        explored++;

        if (explored % 1000 == 0)
        {

        }

        if (isSolved(&current))
        {

            char* solution = (char*)malloc(strlen(moves) + 1);

            strcpy(solution, moves);


            HashMap_Delete(visited);
            Queue_Delete(queue);
            return solution;
        }

        // Essayer tous les mouvements possibles
        for (size_t move = 0; move < 6; move++)
        {
            GameCore next = current;
            bool success = false;

            if (move < 4)
            {
                success = moveHero(&next, move);
            }
            else
            {
                success = rotateHero(&next, move - 4);
            }

            if (success)
            {
                char* key = stateToKey(&next);
                if (HashMap_Get(visited, key) == NULL)
                {
                    HashMap_Insert(visited, key, (void*)1);

                    char newMoves[MAX_MOVES];
                    strcpy(newMoves, moves);
                    char moveChar = (move == 0) ? 'z' : (move == 1) ? 's' :(move == 2) ? 'q' : (move == 3) ? 'd' :(move == 4) ? 'a' : 'e';
                    size_t len = strlen(newMoves);
                    newMoves[len] = moveChar;
                    newMoves[len + 1] = '\0';

                    Queue_Enqueue(queue, next, newMoves, depth + 1);
                }
            }
        }
    }


    HashMap_Delete(visited);
    Queue_Delete(queue);
    return NULL;
}

//=========== Génération de niveaux ===========

//@brief Vérifie si le niveau est solvable et retourne la longueur de la solution.
SolvabilityResult checkLevelSolvability(GameCore* game)
{
    SolvabilityResult result = { false, 0 };

    HashMap* visited = HashMap_New(HASH_CAPACITY);
    Queue* queue = Queue_New();

    char initialMoves[MAX_MOVES] = "";
    Queue_Enqueue(queue, *game, initialMoves, 0);
    HashMap_Insert(visited, stateToKey(game), (void*)1);

    int explored = 0;
    int maxDepth = 10000;

    while (queue->front != NULL && explored < 50000)
    {
        GameCore current;
        char moves[MAX_MOVES];
        int depth;

        Queue_Dequeue(queue, &current, moves, &depth);
        explored++;

        if (depth > maxDepth)
        {
            continue;
        }

        if (isSolved(&current))
        {
            result.solvable = true;
            result.solutionLength = depth;
            break;
        }

        for (int move = 0; move < 6; move++)
        {
            GameCore next = current;
            bool success = false;

            if (move < 4)
            {
                success = moveHero(&next, move);
            }
            else
            {
                success = rotateHero(&next, move - 4);
            }

            if (success)
            {
                char* key = stateToKey(&next);
                if (HashMap_Get(visited, key) == NULL)
                {
                    HashMap_Insert(visited, key, (void*)1);

                    char newMoves[MAX_MOVES];
                    strcpy(newMoves, moves);
                    char moveChar = (move == 0) ? 'z' : (move == 1) ? 's' :
                        (move == 2) ? 'q' : (move == 3) ? 'd' :
                        (move == 4) ? 'a' : 'e';
                    size_t len = strlen(newMoves);
                    newMoves[len] = moveChar;
                    newMoves[len + 1] = '\0';

                    Queue_Enqueue(queue, next, newMoves, depth + 1);
                }
            }
        }
    }

    HashMap_Delete(visited);
    Queue_Delete(queue);
    return result;
}
