#ifndef HASH_TABLE_H
#define HASH_TABLE_H

#include <stdint.h>
#include <stdlib.h>
#include "value.h"

typedef struct entry {
    OBJ_STRING *key;
    Value value;
} ENTRY;

typedef struct hash_table {
    int count;
    int capacity;
    ENTRY *entries;
} HashTable;



void hash_table_init(HashTable *hs);
void hash_table_put(HashTable *hs, OBJ_STRING *key, Value value);
ENTRY *find_entry(HashTable *hs, OBJ_STRING *key);

#if defined(HASH_TABLE_IMPLEMENTATION)



void hash_table_init(HashTable *hs) {
    const int initial_capacity = 8;

    hs->count = 0;
    hs->capacity = initial_capacity;
    hs->entries = (ENTRY *)calloc(initial_capacity, sizeof(ENTRY));
}

ENTRY *find_entry(HashTable *hs, OBJ_STRING *key) {
    int index = key->hash_value % hs->capacity;
    ENTRY *first_tomb = NULL;

    while (1) {
        //assume there is always empty slot
        ENTRY *entry = hs->entries + index;

        if (entry->key == key)
            return entry;

        if (entry->key == NULL) {
            if (IS_TOMB(entry->value) && first_tomb == NULL) {
                first_tomb = entry; //only update on first encounter to keep distance to original hash position short
            } else {
                return first_tomb == NULL ? entry : first_tomb;
            }
        }

        index = (index + 1) % hs->capacity;
    }
}

void hash_table_insert(HashTable *hs, OBJ_STRING *key, Value value) {
    key->hash_value = hash_string(key->constant_string, key->len);

    ENTRY *new_entry = find_entry(hs, key);

    if (new_entry->key == NULL && !IS_TOMB(new_entry->value))
        hs->count++;

    new_entry->key = key;
    new_entry->value = value;
}

void hash_table_grow(HashTable *hs) {
    if (hs->count + 1 <= hs->capacity * 0.75)
        return;

    int new_capacity = hs->capacity * 2;

    ENTRY *new_entries = (ENTRY *)calloc(new_capacity, sizeof(ENTRY));

    HashTable new_hs = { .count = 0, .capacity = new_capacity, .entries = new_entries};

    for (int old_index = 0; old_index < hs->capacity; old_index++) {
        ENTRY *old_entry = hs->entries + old_index;

        if (old_entry->key == NULL)
            continue;

        hash_table_insert(&new_hs, old_entry->key, old_entry->value);
    }

    free(hs->entries);

    hs->count = new_hs.count;
    hs->capacity = new_hs.capacity;
    hs->entries = new_hs.entries;
}

void hash_table_put(HashTable *hs, OBJ_STRING *key, Value value) {
    hash_table_grow(hs); //guarantee there is always empty slot
    hash_table_insert(hs, key, value);
}

void hash_set_put(HashTable *hs, OBJ_STRING *element) {
    hash_table_put(hs, element, NIL_INIT);
}

int hash_table_get(HashTable *hs, OBJ_STRING *key, Value *value) {
    if (hs->count == 0)
        return 0;

    ENTRY *entry = find_entry(hs, key);

    if (entry->key == NULL) 
        return 0;

    *value = entry->value;
    return 1;
}

void hash_table_delete(HashTable *hs, OBJ_STRING *key) {
    if (hs->count == 0)
        return;

    ENTRY *entry = find_entry(hs, key);

    if (entry->key == NULL)
        return;

    entry->key = NULL;
    entry->value = TOMB_INIT;
}




#endif // HASH_TABLE_IMPLEMENTATION
#endif // HASH_TABLE_H