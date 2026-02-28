#ifndef HASHMAP_H
#define HASHMAP_H




#include <stddef.h> 
#define TOMBSTONE ((void *)-1)


typedef struct hashentry {
    char *key;     
    void *value;     
} HashEntry;


typedef struct hashmap {
    int size;        
    HashEntry *table; 
} HashMap;





unsigned long simple_hash(const char *str);

HashMap *hashmap_create();

int hashmap_insert(HashMap *map, const char *key, void *value);

void *hashmap_get(HashMap *map, const char *key);

int hashmap_remove(HashMap *map, const char *key);

void hashmap_destroy(HashMap *map);

#endif 
