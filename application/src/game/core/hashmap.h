/*
    Copyright (c) Arnaud BANNIER, Nicolas BODIN.
    Licensed under the MIT License.
    See LICENSE.md in the project root for license information.
*/

#pragma once

#include "settings.h"

//@brief structur d'une entrée de la HashMap
typedef struct HashEntry
{
    char* key;
    void* value;
    struct HashEntry* next;
} HashEntry;

//@brief structure de la HashMap
typedef struct
{
    HashEntry** entries;
    unsigned long long int capacity;
    unsigned long long int size;
} HashMap;

size_t hash(char* str, size_t capacity);
HashMap* HashMap_New(size_t capacity);
void HashMap_Delete(HashMap* map);
void* HashMap_Get(HashMap* map, char* key);
void* HashMap_Insert(HashMap* map, char* key, void* value);
