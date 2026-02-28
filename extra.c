#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <regex.h>
#include "HashMap.h"
#include "MemoryHandler.h"
#include "cpu.h"
#include "extra.h"



// Fonction pour gérer l'adressage avec préfixe de segment explicite
void* segment_override_addressing(CPU* cpu, const char* operand) {
    // Validation du format [SEGMENT:REGISTRE] avec une expression régulière
    regex_t regex;
    regmatch_t matches[3];  // Pour capturer le segment et le registre
    //Tel que l'intêret d'utiliser une variable de type regmatch_t est de pouvoir accéder aux sous-champs représentant le type
    //de segment et le type de registre.
    //On aurait pu utiliser la fonction matches qu'on nous a donné mais faudra derrière extraire
    //les sous chaines du registre et du segment , alors qu'avec une capture on peut accéder directement aux sous-champs.
    // Format attendu: [XX:YY] où XX est un segment (ES,DS,CS,SS) et YY un registre (AX,BX,CX,DX)
    //Là on prépare un regex pour comparer le format attendu
    if (regcomp(&regex, "\\[(ES|DS|CS|SS):(AX|BX|CX|DX)\\]", REG_EXTENDED) != 0) {
        fprintf(stderr, "Erreur lors de la compilation de l'expression régulière\n");
        return NULL;
    }
    
    // Vérification que l'opérande correspond au format attendu
    //tel que le paramètre 3 indique le nombre de sous-chaines capturées
    //Avec la première contenant la chaine entière , et les cases suivantes les sous-chaines capturées
    if (regexec(&regex, operand, 3, matches, 0) != 0) {
        regfree(&regex);
        return NULL;  // Format non valide
    }

    
    // Extraction du segment et du registre
    char segment_name[3];
    char register_name[3];
    
    /*En gros comment ça marche est que le type regmatch_t contient 2 champs :

    rm_so; // Start offset (Position du début de la sous-chaine capturée)
    rm_eo; // End offset (Position de fin de la sous-chaine capturée)

    et nous on va utiliser cela pour gérer nos strncpy

    */
    strncpy(segment_name, operand + matches[1].rm_so, matches[1].rm_eo - matches[1].rm_so);
    segment_name[matches[1].rm_eo - matches[1].rm_so] = '\0';
    
    strncpy(register_name, operand + matches[2].rm_so, matches[2].rm_eo - matches[2].rm_so);
    register_name[matches[2].rm_eo - matches[2].rm_so] = '\0';
    
    regfree(&regex);
    
    // Récupération de la valeur du registre (adresse dans le segment)
    void* reg_value = hashmap_get(cpu->context, register_name);
    if (reg_value == NULL) {
        fprintf(stderr, "Registre %s non trouvé\n", register_name);
        return NULL;
    }
    
    int address = *((int*)reg_value);
    
    // Chargement de la donnée depuis le segment spécifié à l'adresse contenue dans le registre
    void* data = load(cpu->memory_handler, segment_name, address);
    
    return data;
}

// Fonction pour trouver une adresse libre selon la stratégie spécifiée
int find_free_address_strategy(MemoryHandler* handler, int size, int strategy) {
    if (!handler || size <= 0) {
        return -1;  // Paramètres invalides
    }
    
    Segment* current = handler->free_list;
    //Segment* best_segment = NULL;
    int best_address = -1;
    
    // Pour Best Fit et Worst Fit
    int best_size_diff = (strategy == 1) ? handler->total_size + 1 : -1;
    
    while (current != NULL) {
        // Vérifier si le segment est assez grand
        if (current->size >= size) {
            // First Fit (0): prendre le premier segment assez grand
            if (strategy == 0) {
                return current->start;
            }
            // Best Fit (1): prendre le segment avec la différence de taille minimale
            else if (strategy == 1) {
                int size_diff = current->size - size;
                if (size_diff < best_size_diff) {
                    best_size_diff = size_diff;
                    //best_segment = current;
                    best_address = current->start;
                }
            }
            // Worst Fit (2): prendre le segment avec la différence de taille maximale
            else if (strategy == 2) {
                int size_diff = current->size - size;
                if (size_diff > best_size_diff) {
                    best_size_diff = size_diff;
                    //best_segment = current;
                    best_address = current->start;
                }
            }
        }
        current = current->next;
    }
    
    return best_address;  // Retourne -1 si aucun segment libre n'est trouvé
}

// Fonction pour allouer dynamiquement un segment ES
int alloc_es_segment(CPU* cpu) {
    // Récupération de la taille requise depuis AX
    int* ax_value = (int*)hashmap_get(cpu->context, "AX");
    if (!ax_value) {
        fprintf(stderr, "Registre AX non trouvé\n");
        return 0;
    }
    int size = *ax_value;
    
    // Récupération de la stratégie depuis BX
    int* bx_value = (int*)hashmap_get(cpu->context, "BX");
    if (!bx_value) {
        fprintf(stderr, "Registre BX non trouvé\n");
        return 0;
    }
    int strategy = *bx_value;
    
    // Récupération du drapeau ZF
    int* zf = (int*)hashmap_get(cpu->context, "ZF");
    if (!zf) {
        fprintf(stderr, "Drapeau ZF non trouvé\n");
        return 0;
    }
    
    // Vérification si un segment ES existe déjà
    int* es_value = (int*)hashmap_get(cpu->context, "ES");
    if (*es_value != -1) {
        // Libérer le segment ES existant avant d'en allouer un nouveau
        free_es_segment(cpu);
    }
    
    // Recherche d'une adresse libre selon la stratégie
    int start_address = find_free_address_strategy(cpu->memory_handler, size, strategy);
    
    if (start_address == -1) {
        // Échec de l'allocation
        *zf = 1;  // ZF = 1 indique un échec
        return 0;
    }
    
    // Création du segment ES
    if (!create_segment(cpu->memory_handler, "ES", start_address, size)) {
        *zf = 1;  // Échec de la création du segment
        return 0;
    }
    
    // Initialisation du segment avec des zéros
    for (int i = 0; i < size; i++) {
        int* zero = (int*)malloc(sizeof(int));
        if (!zero) {
            fprintf(stderr, "Erreur d'allocation mémoire lors de l'initialisation du segment ES\n");
            *zf = 1;
            return 0;
        }
        *zero = 0;
        store(cpu->memory_handler, "ES", i, zero);
    }
    
    // Mise à jour du registre ES avec l'adresse de base
    *es_value = start_address;
    
    *zf = 0;  // ZF = 0 indique un succès
    return 1;
}

// Fonction pour libérer le segment ES
int free_es_segment(CPU* cpu) {
    // Vérification de l'existence du segment ES
    int* es_value = (int*)hashmap_get(cpu->context, "ES");
    if (!es_value || *es_value == -1) {
        // Pas de segment ES à libérer
        return 0;
    }
    
    // Récupération des informations sur le segment ES
    Segment* es_segment = (Segment*)hashmap_get(cpu->memory_handler->allocated, "ES");
    if (!es_segment) {
        // Le segment n'existe pas dans la table des segments alloués
        *es_value = -1;  // Réinitialisation du registre ES
        return 0;
    }
    
    // Libération de chaque valeur allouée dans le segment
    for (int i = 0; i < es_segment->size; i++) {
        void* data = load(cpu->memory_handler, "ES", i);
        if (data) {
            free(data);
        }
    }
    
    // Suppression du segment de la table des segments alloués
    remove_segment(cpu->memory_handler, "ES");
    
    // Réinitialisation du registre ES à -1
    *es_value = -1;
    
    return 1;
}
