#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "HashMap.h"

#define TABLE_SIZE 128


unsigned long simple_hash(const char *str){
    unsigned long res=0;

    while(*str){
        res = res + *str;
        str++;
    }

    return res % TABLE_SIZE ;
}



HashMap *hashmap_create(){

    HashMap * newHM=malloc(sizeof(HashMap));
    if (newHM == NULL) {
        printf("Erreur a l'allocation de la structure HashMap !! \n");
        return NULL;
    }

    newHM->size=TABLE_SIZE;

    newHM->table=malloc(sizeof(HashEntry)*newHM->size);
    if (newHM->table == NULL) {
        printf("Erreur a l'allocation du tableau !! \n");
        free(newHM);  
        return NULL; 
    }

    for (int i = 0; i < TABLE_SIZE; i++) {
        newHM->table[i].key = NULL;
        newHM->table[i].value = NULL;
    }

    return newHM;
} 


int hashmap_insert(HashMap *map, const char *key, void *value){
    
    // si une cle déja existante , on met a jour value
    // traiter le cas de key == NULL , et map == NULL 
    if ( map==NULL || key==NULL || map->table==NULL){
        return -1;
    }
    
    unsigned long i = simple_hash(key);
    unsigned long idx = i;

    while( map->table[idx].key!=NULL && map->table[idx].key!=TOMBSTONE ){
        idx = (idx+1)%map->size;
        if (idx == i){
            return -1;
        }
    }
    map->table[idx].key=strdup(key);
    map->table[idx].value=value;
    
    return 0;

}


void *hashmap_get(HashMap *map, const char *key) {

    unsigned long i = simple_hash(key);
    unsigned long idx = i;


    while (map->table[idx].key != NULL ) {
  
        if (map->table[idx].key != TOMBSTONE && strcmp(map->table[idx].key, key) == 0){
            return map->table[idx].value;
        }

        idx = (idx + 1) % map->size;
  
        if (idx == i) {
            break;
        }

    }

    return NULL;

}



int hashmap_remove(HashMap *map, const char *key){

    unsigned long i = simple_hash(key);
    unsigned long idx = i;

    while (map->table[idx].key != NULL) {  

        if ( (map->table[idx].key != TOMBSTONE) && (strcmp(map->table[idx].key, key) == 0) ) {  
            free(map->table[idx].key);  
            map->table[idx].key = TOMBSTONE;  
            map->table[idx].value = NULL;  
            return 0;
        }

        idx = (idx + 1) % map->size;

        if (idx == i) {  
            return -1;
        }
    }

    return -1; 
}


void hashmap_destroy(HashMap *map){

    if(map){
        
        if(map->table){

            for(int i=0;i<map->size;i++){

                if (map->table[i].key && map->table[i].key != TOMBSTONE) {
                    free(map->table[i].key);
                }

            }

        }

        free(map->table);

        free(map);

    }

}