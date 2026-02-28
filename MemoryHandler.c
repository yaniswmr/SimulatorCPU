#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "HashMap.h"
#include "MemoryHandler.h"
#include "parser.h"


//Fonction pour initialiser le memory handler
MemoryHandler *memory_init(int size){

    MemoryHandler *newMH=malloc(sizeof(MemoryHandler)); //allocation mémoire du memory handler

    if (!newMH){    // verification de l'allocation 
        printf("Erreur à l'allocation mémoire du Memory Handler !!\n");
        return NULL;
    }

    //Pour l'instant on va juste l'allouer car on ne sait pas encore à quoi il va servir mais on y reviendra par la suite
    newMH->memory = malloc(sizeof(void *) * size);
    //--------------------------------------
    for (int i = 0; i < size; i++) {
        newMH->memory[i] = NULL;
    }
    //--------------------------------------
    if (!newMH->memory) {
        printf("Erreur à l'allocation de la mémoire virtuelle\n");
        free(newMH);
        return NULL;
    }

    newMH->total_size=size;
    Segment *newSeg=malloc(sizeof(Segment)); //création du segment , tel que pour l'instant on va juste utiliser un unique segment libre contenant toute la mémoire

    if (!newSeg){
        printf("Erreur à l'allocation mémoire du segment");
        free(newMH);
        return NULL;
    }

    // initilisation des champs du segment
    newSeg->start=0; 
    newSeg->size=1024;
    newSeg->next=NULL;

    newMH->free_list=newSeg;
    newMH->allocated=hashmap_create(); 

    if (!newMH->allocated){
        free(newMH->free_list);
        free(newMH);
        printf("Erreur lors de l'allocation de la table de hachage");
    }

    return newMH;
}

//Fonction pour trouver un segment libre
Segment *find_free_segment(MemoryHandler *handler, int start, int size, Segment **prev){ 

    if (!handler){
        return NULL;
    }

    Segment *tmp = handler->free_list;
    *prev = NULL;

    //Parcours de la liste des segments libres 
    while (tmp){
        // pour chaque free segment on check si le segment recherché est inclus ou egale au segment courant 
        if (tmp->start <= start && (tmp->start + tmp->size) >= start + size){
            return tmp;
        }
        *prev = tmp;
        tmp = tmp->next;
    }
    return NULL;
}


char *create_name(HashMap *map, const char *base_name) {
    if (!map || !base_name) return NULL;

    char *generated_name = NULL;
    int index = 0;

    char temp[256];

    while (1) {
        if (index == 0) {
            snprintf(temp, sizeof(temp), "%s", base_name);
        } else {
            snprintf(temp, sizeof(temp), "%s_%d", base_name, index);
        }

        if (hashmap_get(map, temp) == NULL) {
            generated_name = strdup(temp);
            break;
        }

        index++;
    }

    return generated_name;
}


int create_segment(MemoryHandler *handler, const char *name, int start, int size){

    if (!handler || !name || size <= 0){
        return -1;
    }

    Segment *prev = NULL;
    Segment *free_seg = find_free_segment(handler, start, size, &prev);

    //Dans le cas ou le segment recherché n'existe pas on retourne -1
    if (!free_seg){
        return -1;
    }

    Segment *new_seg = malloc(sizeof(Segment));

    //Erreur d'allocation
    if (!new_seg){
        return -1;
    }

    new_seg->start = start;
    new_seg->size = size;
    new_seg->next = NULL;

    char *real_name = create_name(handler->allocated, name);

    if (hashmap_insert(handler->allocated, real_name, new_seg) != 0){
        free(new_seg);
        return -1;
    }

    int end = start + size;
    int free_seg_end = free_seg->start + free_seg->size;

    Segment *before = NULL;
    Segment *after = NULL;

    //Dans le cas ou le segment découpé contient une partie avant le segment recherché alors on va créer un nouveau segment before
    if (free_seg->start < start){
        before = malloc(sizeof(Segment));
        before->start = free_seg->start;
        before->size = start - free_seg->start;
        before->next = NULL;
    }

    //Dans le cas ou le segment découpé contient une partie après le segment recherché alors on va créer un nouveau segment after
    if (free_seg_end > end){
        after = malloc(sizeof(Segment));
        after->start = end;
        after->size = free_seg_end - end;
        after->next = NULL;
    }

    // Mise à jour de la liste chaînée

    if (prev == NULL){  // free_seg était en tête
        handler->free_list = before ? before : after; // si before existe alors la tete de la liste sera mise à before ,sinon elle sera mise à after
    } else { 
        prev->next = before ? before : after; 
    }

    if (before){ // free_seg avait une partie avant la partie découpé
        before->next = after;
    }

    if (after){ // free_seg avait une partie apres la partie découpé alors relier after au segment d'après pour garder la liste chainée
        after->next = free_seg->next;
    } else if (before){  //sinon , si on a pas d'after mais malgré tout on a un before , alors ce sera ce dernier qui sera relié au segment suivant
        before->next = free_seg->next;
    } else if (prev){ //enfin , si on a plus rien qui reste , on va directement relier le segment précédent et le suivant
        prev->next = free_seg->next;
    }

    // Libérer l'ancien segment devenu obsolète
    free(free_seg);

    return 0; // succès

}


int remove_segment(MemoryHandler *handler, const char *name) {
    if (!handler || !name) return -1;

    // Récupérer le segment depuis la HashMap
    Segment *seg = hashmap_get(handler->allocated, name);
    if (!seg) return -1; // Segment introuvable

    // Supprimer de la HashMap
    hashmap_remove(handler->allocated, name);

    Segment *fl_prev = NULL;
    Segment *fl_curr = handler->free_list;

    // Trouver l’endroit où insérer dans la free_list (ordre croissant de start)
    while (fl_curr && fl_curr->start < seg->start) {
        fl_prev = fl_curr;
        fl_curr = fl_curr->next;
    }

    // Fusion avec le segment suivant si adjacent
    if (fl_curr && seg->start + seg->size == fl_curr->start) {
        seg->size += fl_curr->size;
        seg->next = fl_curr->next;
        free(fl_curr);
    } else {
        seg->next = fl_curr;
    }

    // Fusion avec le segment précédent si adjacent
    if (fl_prev && fl_prev->start + fl_prev->size == seg->start) {
        fl_prev->size += seg->size;
        fl_prev->next = seg->next;
        free(seg);
    } else {
        if (fl_prev) {
            fl_prev->next = seg;
        } else {
            handler->free_list = seg;
        }
    }

    return 0;

}


void destroy_segment(Segment *seg) {
    while (seg) {
        Segment *tmp = seg;
        seg = seg->next;
        free(tmp);
    }
}
