/*
    Copyright (c) Arnaud BANNIER, Nicolas BODIN.
    Licensed under the MIT License.
    See LICENSE.md in the project root for license information.
*/

#include "hashmap.h"

//@brief Fonction du hashag 
size_t hash(char* str, size_t capacity)
{
    size_t hash = 0;
    size_t c = *str;
    while (c)
    {
        hash = ((hash << 5) - hash) + c;
        str++;
        c = *str;
    }
    return hash % capacity;
}

//@brief Créer la HashMap
HashMap* HashMap_New(size_t capacity)
{
    HashMap* map = (HashMap*)calloc(1, sizeof(HashMap));
    if (!map) exit(1);
    map->capacity = capacity;
    map->entries = (HashEntry**)calloc(capacity, sizeof(HashEntry*));
    if (!map->entries) exit(1);
    return map;
}

//@brief Supprime la HashMap
void HashMap_Delete(HashMap* map)
{
    if (!map) return;
    size_t capacity = map->capacity;
    HashEntry** entries = map->entries;
    for (int h = 0; h < capacity; h++)
    {
        HashEntry* entry = entries[h];
        while (entry != NULL)
        {
            HashEntry* next = entry->next;
            free(entry->key);
            free(entry);
            entry = next;
        }
    }
    free(map->entries);
    free(map);
}

//@brief Récupère  un élément de la HashMap
void* HashMap_Get(HashMap* map, char* key)
{
    if (!map || !key) return NULL;
    size_t index = hash(key, map->capacity);

    HashEntry* entry = map->entries[index];
    while (entry != NULL)
    {
        if (strcmp(entry->key, key) == 0)
        {
            return entry->value;
        }
        entry = entry->next;
    }
    return NULL;
}

//@brief Insert un élément de la hashmap
void* HashMap_Insert(HashMap* map, char* key, void* value)
{
    if (!map || !key) return NULL;
    size_t index = hash(key, map->capacity);

    HashEntry* entry = map->entries[index];
    while (entry != NULL)
    {
        if (strcmp(entry->key, key) == 0)
        {
            void* oldValue = entry->value;
            entry->value = value;
            return oldValue;
        }
        entry = entry->next;
    }

    HashEntry* newEntry = (HashEntry*)malloc(sizeof(HashEntry));
    if (!newEntry) exit(1);
    newEntry->key = (char*)malloc(strlen(key) + 1);
    if (!newEntry->key) exit(1);
    strcpy(newEntry->key, key);

    newEntry->value = value;
    newEntry->next = map->entries[index];
    map->entries[index] = newEntry;

    map->size++;
    return NULL;
}
