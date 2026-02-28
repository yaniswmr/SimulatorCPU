#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <regex.h>
#include "HashMap.h"
#include "MemoryHandler.h"
#include "parser.h"
#include "cpu.h"

#define BEST 896


// Modification de cpu_init pour ajouter le registre ES
CPU* cpu_init(int memory_size) {

    CPU* cpu = (CPU*)malloc(sizeof(CPU));
    if (!cpu) {
        fprintf(stderr, "Erreur d'allocation mémoire pour le CPU\n");
        return NULL;
    }
    
    cpu->memory_handler = memory_init(memory_size);
    if (!cpu->memory_handler) {
        free(cpu);
        return NULL;
    }
    
    cpu->context = hashmap_create();
    if (!cpu->context) {
        free(cpu);
        return NULL;
    }
    
    cpu->constant_pool = hashmap_create();
    if (!cpu->constant_pool) {
        hashmap_destroy(cpu->context);
        free(cpu);
        return NULL;
    }
    
    // Initialisation des registres
    int* ax = (int*)malloc(sizeof(int));
    int* bx = (int*)malloc(sizeof(int));
    int* cx = (int*)malloc(sizeof(int));
    int* dx = (int*)malloc(sizeof(int));

    int *ip = malloc(sizeof(int));
    int *zf = malloc(sizeof(int));
    int *sf = malloc(sizeof(int));

    int* sp = (int*)malloc(sizeof(int));
    int* bp = (int*)malloc(sizeof(int));

    int* es = (int*)malloc(sizeof(int));  // Nouveau registre ES
    
    if (!ax || !bx || !cx || !dx || !ip || !zf || !sf || !sp || !bp || !es) {
        fprintf(stderr, "Erreur d'allocation mémoire pour les registres\n");
        free(ax); free(bx); free(cx); free(dx); free(es); free(ip); free(zf); free(sf);free(sp); free(bp);
        hashmap_destroy(cpu->constant_pool);
        hashmap_destroy(cpu->context);
        free(cpu);
        return NULL;
    }
    
    
    *ax = 0;
    *bx = 0;
    *cx = 0;
    *dx = 0;

    *ip = 0;
    *zf = 0;
    *sf = 0;

    *sp = 127;
    *bp = 127;

    *es = -1;  // Initialisation du registre ES à -1
    
    hashmap_insert(cpu->context, "AX", ax);
    hashmap_insert(cpu->context, "BX", bx);
    hashmap_insert(cpu->context, "CX", cx);
    hashmap_insert(cpu->context, "DX", dx);

    hashmap_insert(cpu->context, "IP", ip);
    hashmap_insert(cpu->context, "ZF", zf);
    hashmap_insert(cpu->context, "SF", sf);
    
    hashmap_insert(cpu->context, "SP", sp);
    hashmap_insert(cpu->context, "BP", bp);

    hashmap_insert(cpu->context, "ES", es);
    

    if (create_segment(cpu->memory_handler, "SS", 0, 128) != 0) {
        printf("Error creating SS segment\n");
        cpu_destroy(cpu);
        return NULL;
    }

    return cpu;
}



//On libère assez simplement l'ensemble des ressources allouées par le CPU et on détruit les segments et hashmap
void cpu_destroy(CPU *cpu) {
    free(cpu->memory_handler->memory);
    destroy_segment(cpu->memory_handler->free_list);
    hashmap_destroy(cpu->memory_handler->allocated);
    free(cpu->memory_handler);
    hashmap_destroy(cpu->context);
    hashmap_destroy(cpu->constant_pool);
    free(cpu);
}


//On va chercher le segment correspondant et vérifier si la position est correcte, auquel cas on le dépose à la position
void *store(MemoryHandler *handler, const char *segment_name, int pos, void *data) {
    Segment *segment = hashmap_get(handler->allocated, segment_name);
    if (!segment || pos < 0 || pos >= segment->size) {
        return NULL;
    }
    handler->memory[segment->start + pos] = data;
    return handler->memory[segment->start + pos];
}

void *load(MemoryHandler *handler, const char *segment_name, int pos) {
    Segment *segment = (Segment*)hashmap_get(handler->allocated, segment_name);

    if (!segment || pos < 0 || pos >= segment->size) {
        return NULL;
    }
    
    return handler->memory[segment->start + pos];
}


void allocate_variables(CPU *cpu, Instruction **data_instructions, int data_count) {
    int total_size = 0;
    int virgule_count=0;
    int tab_count[data_count];
    for (int i = 0; i < data_count; i++) {
        virgule_count=0;
        tab_count[i]=0;
        for (int j=0;j<strlen(data_instructions[i]->operand2);j++){
            if(data_instructions[i]->operand2[j] == ','){
                virgule_count++;
                tab_count[i]=virgule_count;
            }
        }
        total_size+=virgule_count+1;
    }

    int success = create_segment(cpu->memory_handler, "DS", 128, total_size);
    if (success != 0) {
        printf("Erreur lors de la création du segment DS\n");
        return;
    }
    int pos = 0;
    for (int i = 0; i < data_count; i++) {
        Instruction *instr = data_instructions[i];
        if (tab_count[i]==0) {
            int *value = malloc(sizeof(int));
            *value = atoi(instr->operand2);
            store(cpu->memory_handler, "DS", pos, value);
            pos++;
        } else {
            char *copy = strdup(instr->operand2); 
            char *token = strtok(copy, ",");
            while (token) {
                int *value = malloc(sizeof(int));
                *value = atoi(token);
                store(cpu->memory_handler, "DS", pos, value);
                pos++;
                token = strtok(NULL, ",");
            }
            free(copy);
        }
    }
}

void print_data_segment(const CPU *cpu) {
    Segment * ds_segment = (Segment *)hashmap_get(cpu->memory_handler->allocated, "DS");
    if (!ds_segment) {
        printf("Segment DS introuvable\n");
        return;
    }

    printf("Segment DS :\n");

    printf("Start: %d  / Size: %d\n", ds_segment->start, ds_segment->size);

    for (int i = 0; i < ds_segment->size; ++i) {
        int *value = load(cpu->memory_handler, "DS", i);
        if (value == NULL) {
            printf("Erreur lors du chargement de l'adresse %d\n", i);
            continue;
        }
        printf("Memory[%d] : %d\n", i+ds_segment->start,*value);
    }
}


int matches(const char *pattern, const char *string) {
    regex_t regex;
    int result = regcomp(&regex, pattern, REG_EXTENDED);
    if (result) {
        fprintf(stderr, "Regex compilation failed for pattern: %s\n", pattern);
        return 0;
    }
    result = regexec(&regex, string, 0, NULL, 0);
    regfree(&regex);
    return result == 0;
}



void *immediate_adressing(CPU *cpu, const char *operand) {
    if (matches("^-?[0-9]+$", operand)) {
        int value = atoi(operand);
        void *addr = hashmap_get(cpu->constant_pool, operand);
        if (addr == NULL) {
            addr = malloc(sizeof(int));
            *(int *)addr = value;
            hashmap_insert(cpu->constant_pool, operand, addr);
        }
        return addr;
    }
    return NULL;
}




void *register_adressing(CPU *cpu, const char *operand) {
    if (matches("^[A-D]X$", operand)) {
        void *addr = hashmap_get(cpu->context, operand);
        if (addr == NULL) {
            printf("Erreur, registre %s inexistant\n", operand);
        }
        return addr;
    }
    return NULL;
}



void *memory_direct_adressing(CPU *cpu, const char *operand) {
    if (matches("^\\[[0-9]+\\]$", operand)) {
        char temp[16];
        strncpy(temp, operand + 1, strlen(operand) - 2);
        temp[strlen(operand) - 2] = '\0';
        int index = atoi(temp);
        return load(cpu->memory_handler, "DS", index);
    }
    return NULL;
}


void *register_indirect_adressing(CPU *cpu, const char *operand) {
    if (matches("^\\[[A-D]X\\]$", operand)) {
        char reg_name[3];
        strncpy(reg_name, operand + 1, 2);
        reg_name[2] = '\0';

        void *reg_value = hashmap_get(cpu->context, reg_name);
        if (reg_value == NULL) {
            printf("Erreur, registre %s inexistant\n", reg_name);
            return NULL;
        }
        return load(cpu->memory_handler, "DS", *(int *)reg_value);
    }
    return NULL;
}

void handle_MOV(CPU* cpu, void* src, void* dest) {
    // On copie (int) de src vers dest
    //Je vois pas l'intérêt d'avoir un paramètre CPU si on veut juste copier une adresse
    memcpy(dest, src, sizeof(int));
}

CPU* setup_test_environment() {
    // Initialiser le CPU
    CPU* cpu = cpu_init(1024);
    if (!cpu) {
        printf("Error: CPU initialization failed\n");
        return NULL;
    }

    // Initialiser les registres avec des valeurs spécifiques
    int* ax = (int*) hashmap_get(cpu->context, "AX");
    int* bx = (int*) hashmap_get(cpu->context, "BX");
    int* cx = (int*) hashmap_get(cpu->context, "CX");
    int* dx = (int*) hashmap_get(cpu->context, "DX");

    *ax = 3;
    *bx = 6;
    *cx = 100;
    *dx = 0;

    // Créer et initialiser le segment de données
    if (!hashmap_get(cpu->memory_handler->allocated, "DS")) {
        create_segment(cpu->memory_handler, "DS", 128, 20);

        // Initialiser le segment de données avec des valeurs de test
        for (int i = 0; i < 10; i++) {
            int* value = (int*) malloc(sizeof(int));
            *value = i * 10 + 5; // Valeurs 5, 15, 25, 35...
            store(cpu->memory_handler, "DS", i, value);
        }
    }

    printf("Test environment initialized.\n");
    return cpu;
}



void *resolve_adressing(CPU *cpu, const char *operand) {

    void* addr = immediate_adressing(cpu, operand);
    if (addr == NULL) {
        addr = register_adressing(cpu, operand);
    }
    if (addr == NULL) {
        addr = memory_direct_adressing(cpu, operand);
    }
    if (addr == NULL) {
        addr = register_indirect_adressing(cpu, operand);
    }
    if (addr == NULL) {
        addr = segment_override_addressing(cpu, operand);
    }
    if (addr == NULL) {
        fprintf(stderr, "Erreur: l'adressage de l'opérande '%s' a échoué.\n", operand);
    }
    
    return addr;
}



//fonction donné dans l'énonce  
char *trim(char *str) {
    while (*str == ' ' || *str == '\t' || *str == '\n' || *str == '\r') str++;
    

    char *end = str + strlen(str) - 1;
    while (end > str && (*end == ' ' || *end == '\t' || *end == '\n' || *end == '\r')) {
        *end = '\0';
        end--;
    }

    return str;
}

int search_and_replace(char **str, HashMap *values) {
    if (!str || !*str || !values) return 0;

    int replaced = 0;
    char *input = *str;

    // Iterate through all keys in the hashmap
    for (int i = 0; i < values->size; i++) {
        if (values->table[i].key && values->table[i].key != (void *)-1) {
            char *key = values->table[i].key;
            int value = *(int *)values->table[i].value;

            // Find potential substring match
            char *substr = strstr(input, key);
            if (substr) {
                // Construct replacement buffer
                char replacement[64];
                snprintf(replacement, sizeof(replacement), "%d", value);

                // Calculate lengths
                int key_len = strlen(key);
                int repl_len = strlen(replacement);
                //int remain_len = strlen(substr + key_len);

                // Create new string
                char *new_str = (char *)malloc(strlen(input) - key_len + repl_len + 1);
                strncpy(new_str, input, substr - input);
                new_str[substr - input] = '\0';
                strcat(new_str, replacement);
                strcat(new_str, substr + key_len);

                // Free and update original string
                free(input);
                *str = new_str;
                input = new_str;

                replaced = 1;
            }
        }
    }

    // Trim the final string
    if (replaced) {
        char *trimmed = trim(input);
        if (trimmed != input) {
            memmove(input, trimmed, strlen(trimmed) + 1);
        }
    }

    return replaced;
}



int resolve_constants(ParserResult *result) {
    if (!result || !result->code_instructions || !result->memory_locations || !result->labels)
        return 0;

    int modified = 0;


    for (int i = 0; i < result->code_count; i++) {
        Instruction *instr = result->code_instructions[i];

        char* op1 = strdup(instr->operand1);
        char* op2 = strdup(instr->operand2);

        // Remplacer les variables dans operand1 et operand2 avec les adresses mémoire
        if (instr->operand1 && search_and_replace(&op1, result->memory_locations)) {
            modified = 1;
        }
        if (instr->operand2 && search_and_replace(&op2, result->memory_locations)) {
            modified = 1;
        }

        // Remplacer les labels dans operand1 et operand2 avec les adresses de saut
        if (instr->operand1 && search_and_replace(&op1, result->labels)) {
            modified = 1;
        }
        if (instr->operand2 && search_and_replace(&op2, result->labels)) {
            modified = 1;
        }

        free(instr->operand1);
        free(instr->operand2);

        instr->operand1 = op1;
        instr->operand2 = op2;
    }

    return modified;
}



void allocate_code_segment(CPU *cpu, Instruction **code_instructions, int code_count) {
    Segment *ds_segment = hashmap_get(cpu->memory_handler->allocated, "DS");
    int cs_start = 0;

    if (ds_segment) {
        cs_start = ds_segment->start + ds_segment->size;  // Commencer juste après DS
    }

    int success = create_segment(cpu->memory_handler, "CS", cs_start, code_count);
    if (success!=0) {
        printf("Erreur lors de la création du segment CS\n");
        return;
    }

    for (int i = 0; i < code_count; i++) {
    
        Instruction *copy = malloc(sizeof(Instruction));
        if (!copy) {
            printf("Erreur del allocation d un segment\n");
            return;
        }
        
        copy->mnemonic = strdup(code_instructions[i]->mnemonic);
        copy->operand1 = strdup(code_instructions[i]->operand1);
        copy->operand2 = strdup(code_instructions[i]->operand2);
        
        void* value = store(cpu->memory_handler, "CS", i, copy);
        if(value == NULL){
            printf("Erreur lors de la sauvegarde d une instruction \n");
            return;
        }
    }

    int *ip = hashmap_get(cpu->context, "IP");
    if (ip) {
        *ip = 0;
    } else {
        printf("registre IP non trouvé\n");
    }
}


void print_code_segment(const CPU *cpu) {
    Segment * cs_segment = (Segment *)hashmap_get(cpu->memory_handler->allocated, "CS");
    if (!cs_segment) {
        printf("Segment CS introuvable\n");
        return;
    }

    printf("Segment CS :\n");

    printf("Start: %d  / Size: %d\n", cs_segment->start, cs_segment->size);

    for (int i = 0; i < cs_segment->size; ++i) {
        Instruction *value = (Instruction *)load(cpu->memory_handler, "CS", i);
        if (value == NULL) {
            printf("Erreur lors du chargement de l'adresse %d\n", i);
            continue;
        }
        printf("Memory[%d] : %s %s %s\n", i+cs_segment->start, value->mnemonic, value->operand1, value->operand2);
    }
}




int push_value(CPU *cpu, int value) {
    if (!cpu) return -1;
    
    int *sp = hashmap_get(cpu->context, "SP");
    if (!sp) return -1;
    
    Segment *ss = hashmap_get(cpu->memory_handler->allocated, "SS");
    if (!ss) return -1;
    
    if (*sp < ss->start) {
        printf("Erreur: Stack overflow\n");
        return -1;
    }
    
    
    //int stack_pos = *sp - ss->start;
    
    int *stack_value = malloc(sizeof(int));
    if (!stack_value) return -1;
    
    *stack_value = value;
    
    store(cpu->memory_handler, "SS", *sp, stack_value);

    *sp = *sp - 1;
    
    return 0;
}


int pop_value(CPU *cpu, int *dest) {
    if (!cpu || !dest) return -1;
    
    int *sp = hashmap_get(cpu->context, "SP");
    int *bp = hashmap_get(cpu->context, "BP");
    if (!sp || !bp) return -1;

    Segment *ss = hashmap_get(cpu->memory_handler->allocated, "SS");
    if (!ss) return -1;
    
    int stack_end = ss->start + ss->size - 1;
    if (*sp >= stack_end) {
        printf("Erreur: Stack underflow\n");
        return -1;
    }
    

    (*sp)++;
    
    int *stack_value = (int*)load(cpu->memory_handler, "SS", *sp);
    if (!stack_value) return -1;
    
    *dest = *stack_value;
    
    
    
    free(stack_value);
    
    store(cpu->memory_handler, "SS", *sp , NULL);
    
    return 0;
}


int handle_instruction(CPU *cpu, Instruction *instr, void *src, void *dest) {
    if (!cpu || !instr) {
        return -1;
    }
    
    // Récupérer les registres de flags
    int *zf = (int *)hashmap_get(cpu->context, "ZF");
    int *sf = (int *)hashmap_get(cpu->context, "SF");
    int *ip = (int *)hashmap_get(cpu->context, "IP");
    
    if (!zf || !sf || !ip) {
        printf("Erreur: registres de flags non trouvés\n");
        return -1;
    }
    
    // Traiter l'instruction en fonction de son mnémonique
    if (strcmp(instr->mnemonic, "MOV") == 0) {
        // MOV dst, src : transfère la valeur de la source vers la destination
        if (!src || !dest) {
            printf("Erreur: opérandes invalides pour MOV\n");
            return -1;
        }
        *(int *)dest = *(int *)src;
        return 0;
    } 
    else if (strcmp(instr->mnemonic, "ADD") == 0) {
        // ADD dst, src : additionne les valeurs de la source et de la destination
        if (!src || !dest) {
            printf("Erreur: opérandes invalides pour ADD\n");
            return -1;
        }
        *(int *)dest += *(int *)src;
        
        // Mettre à jour les flags
        *zf = (*(int *)dest == 0) ? 1 : 0;
        *sf = (*(int *)dest < 0) ? 1 : 0;
        return 0;
    } 
    else if (strcmp(instr->mnemonic, "CMP") == 0) {
        // CMP dst, src : effectue une soustraction logique dst - src
        if (!src || !dest) {
            printf("Erreur: opérandes invalides pour CMP\n");
            return -1;
        }
        int result = *(int *)dest - *(int *)src;
        
        // Mettre à jour les flags
        *zf = (result == 0) ? 1 : 0;
        *sf = (result < 0) ? 1 : 0;
        return 0;
    } 
    else if (strcmp(instr->mnemonic, "JMP") == 0) {
        // JMP address : modifie le pointeur d'instruction IP
        if (!src) {
            printf("Erreur: adresse invalide pour JMP\n");
            return -1;
        }
        *ip = *(int *)src;
        return 1; // Indique un saut
    } 
    else if (strcmp(instr->mnemonic, "JZ") == 0) {
        // JZ address : effectue un branchement conditionnel si ZF = 1
        if (!src) {
            printf("Erreur: adresse invalide pour JZ\n");
            return -1;
        }

        if (*zf == 1) {
            *ip = *(int *)src;
            return 1; // Indique un saut
        }
        return 0;
    } 
    else if (strcmp(instr->mnemonic, "JNZ") == 0) {
        // JNZ address : effectue un branchement conditionnel si ZF = 0
        if (!src) {
            printf("Erreur: adresse invalide pour JNZ\n");
            return -1;
        }
        if (*zf == 0) {
            *ip = *(int *)src;
            return 1; // Indique un saut
        }
        return 0;
    } 
    else if (strcmp(instr->mnemonic, "HALT") == 0) {
        // HALT : termine l'exécution
        // Positionner IP à la fin du segment de code
        Segment *cs = (Segment *)hashmap_get(cpu->memory_handler->allocated, "CS");
        if (cs) {
            *ip = cs->size; // Positionner IP après la dernière instruction
        }
        return 2; // Indique la fin de l'exécution
    } 
    else if (strcmp(instr->mnemonic, "POP") == 0) {
        int *dest = hashmap_get(cpu->context, instr->operand1 ? instr->operand1 : "AX");
        if (pop_value(cpu, dest) != 0)
            printf("Erreur : POP échoué\n");

    }

    else if (strcmp(instr->mnemonic, "PUSH") == 0) {
        int *src = hashmap_get(cpu->context, instr->operand1 ? instr->operand1 : "AX");
        if (push_value(cpu, *src) != 0)
            printf("Erreur : PUSH échoué\n");

    }  
    else if (strcmp(instr->mnemonic, "ALLOC") == 0) {
        alloc_es_segment(cpu);
    } else if (strcmp(instr->mnemonic, "FREE") == 0) {
        free_es_segment(cpu);
    }
    else {
        printf("Instruction inconnue : %s\n", instr->mnemonic);
    }

    return 0;

}

int execute_instruction(CPU *cpu, Instruction *instr) {
    if (!cpu || !instr) {
        return -1;
    }
    
    void *src = NULL;
    void *dest = NULL;

    // Résoudre l'adresse de la source (operand2)
    if (instr->operand2 && strlen(instr->operand2) > 0) {
        src = resolve_adressing(cpu, instr->operand2);
        if (!src && strcmp(instr->mnemonic, "JMP") != 0 && 
            strcmp(instr->mnemonic, "JZ") != 0 && 
            strcmp(instr->mnemonic, "JNZ") != 0) {
            printf("Erreur: impossible de résoudre l'adresse source %s\n", instr->operand2);
            return -1;
        }
    }
    
    // Résoudre l'adresse de la destination (operand1)
    if (instr->operand1 && strlen(instr->operand1) > 0) {
        dest = resolve_adressing(cpu, instr->operand1);
        if (!dest) {
            printf("Erreur: impossible de résoudre l'adresse destination %s\n", instr->operand1);
            return -1;
        }
    }
    
    // Pour les instructions de saut, la source est l'adresse de saut
    if ((strcmp(instr->mnemonic, "JMP") == 0 || 
         strcmp(instr->mnemonic, "JZ") == 0 || 
         strcmp(instr->mnemonic, "JNZ") == 0) && 
        instr->operand1 && !src) {
        // Convertir l'opérande en entier pour les sauts
        int *jump_addr = (int *)malloc(sizeof(int));
        if (!jump_addr) {
            printf("Erreur d'allocation mémoire\n");
            return -1;
        }
        *jump_addr = atoi(instr->operand1);
        src = jump_addr;
    }
    
    // Exécuter l'instruction
    int result = handle_instruction(cpu, instr, src, dest);
    
    // Libérer la mémoire allouée pour les adresses de saut
    if ((strcmp(instr->mnemonic, "JMP") == 0 || 
         strcmp(instr->mnemonic, "JZ") == 0 || 
         strcmp(instr->mnemonic, "JNZ") == 0) && 
        instr->operand1 && src) {
        free(src);
    }
    
    return result;
}


Instruction* fetch_next_instruction(CPU *cpu) {
    if (!cpu) {
        return NULL;
    }
    
    // Vérifier que le registre IP existe
    int *ip = (int *)hashmap_get(cpu->context, "IP");
    if (!ip) {
        printf("Erreur: registre IP non trouvé\n");
        return NULL;
    }
    
    // Vérifier que le segment code existe
    Segment *cs = (Segment *)hashmap_get(cpu->memory_handler->allocated, "CS");
    if (!cs) {
        printf("Erreur: segment code non trouvé\n");
        return NULL;
    }
    
    // Vérifier que l'IP est dans les limites valides
    if (*ip < 0 || *ip >= cs->size) {
        printf("Erreur: IP hors limites (%d)\n", *ip);
        return NULL;
    }
    
    // Calculer la position absolue en mémoire
    int actual_pos = cs->start + *ip;
    
    // Charger l'instruction directement depuis la mémoire
    Instruction *instr = (Instruction *)cpu->memory_handler->memory[actual_pos];
    if (!instr) {
        printf("Erreur: instruction NULL à l'adresse %d\n", *ip);
        return NULL;
    }
    
    // Incrémenter le registre IP
    (*ip)++;
    
    return instr;
}


void print_cpu_state(CPU *cpu) {
    if (!cpu || !cpu->context) {
        return;
    }
    
    printf("État des registres:\n");
    printf("------------------\n");
    
    int *ax = (int *)hashmap_get(cpu->context, "AX");
    int *bx = (int *)hashmap_get(cpu->context, "BX");
    int *cx = (int *)hashmap_get(cpu->context, "CX");
    int *dx = (int *)hashmap_get(cpu->context, "DX");
    int *ip = (int *)hashmap_get(cpu->context, "IP");
    int *zf = (int *)hashmap_get(cpu->context, "ZF");
    int *sf = (int *)hashmap_get(cpu->context, "SF");
    int *sp = (int *)hashmap_get(cpu->context, "SP");
    int *bp = (int *)hashmap_get(cpu->context, "BP");
    
    if (ax) printf("AX = %d\n", *ax);
    if (bx) printf("BX = %d\n", *bx);
    if (cx) printf("CX = %d\n", *cx);
    if (dx) printf("DX = %d\n", *dx);
    if (ip) printf("IP = %d\n", *ip);
    if (zf) printf("ZF = %d\n", *zf);
    if (sf) printf("SF = %d\n", *sf);
    if (sp) printf("SP = %d\n", *sp);
    if (bp) printf("BP = %d\n", *bp);
    
    printf("\n");
}


void print_stack_segment(const CPU *cpu) {
    Segment * ss_segment = (Segment *)hashmap_get(cpu->memory_handler->allocated, "SS");
    if (!ss_segment) {
        printf("Segment SS introuvable\n");
        return;
    }

    printf("Segment SS :\n");

    int* sp = (int*)hashmap_get(cpu->context, "SP");
    printf("SP : %d\n", *sp);

    printf("Start: %d  / Size: %d\n", ss_segment->start, ss_segment->size);

    for (int i = 127; i > *sp; i--) {
        int *value = load(cpu->memory_handler, "SS", i);
        if (value == NULL) {
            printf("Erreur lors du chargement de l'adresse %d\n", i);
            continue;
        }
        printf("Memory[%d] : %d\n", i+ss_segment->start,*value);
    }
}

int run_program(CPU *cpu) {
    if (!cpu) {
        return -1;
    }

    printf("=== Début de l'exécution du programme ===\n\n");

    // Afficher l'état initial du CPU
    printf("État initial du CPU:\n");
    print_cpu_state(cpu);
    print_data_segment(cpu);
    printf("\n");

    int running = 1;
    int result;

    while (running) {
        // Récupérer l'instruction suivante
        Instruction *instr = fetch_next_instruction(cpu);
        if (!instr) {
            printf("Fin du programme (plus d'instructions).\n");
            break;
        }

        // Afficher l'instruction en cours d'exécution
        printf("Exécution de : %s", instr->mnemonic);
        if (instr->operand1) {
            printf(" %s", instr->operand1);
            if (instr->operand2) {
                printf(", %s", instr->operand2);
            }
        }
        printf("\n");

        // Exécuter l'instruction
        result = execute_instruction(cpu, instr);

        if (result == -1) {
            printf("Erreur lors de l'exécution de l'instruction.\n");
            break;
        } else if (result == 2) {
            printf("Instruction HALT rencontrée. Fin du programme.\n");
            break;
        }

        // Afficher l'état du CPU après exécution
        printf("État du CPU après exécution:\n");
        print_cpu_state(cpu);
        printf("\n");
    }

    // Affichage final
    printf("=== État final du CPU ===\n");
    print_cpu_state(cpu);
    print_data_segment(cpu);
    printf("\n");

    return 0;
}





/*   Fonction de l'exercice 8    */


void* segment_override_addressing(CPU* cpu, const char* operand) {
    regex_t regex;
    const char* pattern = "^\\[(ES|DS|CS|SS):(AX|BX|CX|DX)\\]$";

    if (regcomp(&regex, pattern, REG_EXTENDED) != 0) {
        fprintf(stderr, "Erreur de compilation regex\n");
        return NULL;
    }

    regmatch_t matches[3];
    void* result = NULL;

    if (regexec(&regex, operand, 3, matches, 0) == 0) {
        char segment[3], register_name[3];

        strncpy(segment, operand + matches[1].rm_so, matches[1].rm_eo - matches[1].rm_so);
        segment[matches[1].rm_eo - matches[1].rm_so] = '\0';
        strncpy(register_name, operand + matches[2].rm_so, matches[2].rm_eo - matches[2].rm_so);
        register_name[matches[2].rm_eo - matches[2].rm_so] = '\0';

        int segment_address = *(int*)hashmap_get(cpu->context, segment);
        int offset = *(int*)hashmap_get(cpu->context, register_name);

        if (segment_address >= 0 && segment_address + offset < cpu->memory_handler->total_size) {
            result = cpu->memory_handler->memory[segment_address + offset];
        }
    }

    regfree(&regex); 
    return result;
}


int find_free_address_strategy(MemoryHandler *handler, int size, int strategy) {
    Segment* current = handler->free_list;
    Segment* best_fit = NULL;
    int best_size = BEST; //On a choisi best à 896 car AU PIRE des cas vu qu'on reserve au minimum 128 cases pour SS il nous resterait 896 cases (1024 taille total de la memoire -128)

    while (current) {
        if (current->size >= size) {
            if (strategy == 0) { // First Fit
                return current->start;
            } else if (strategy == 1) { // Best Fit
                if (current->size < best_size) {
                    best_size = current->size;
                    best_fit = current;
                }
            } else if (strategy == 2) { // Worst Fit
                if (!best_fit || current->size > best_fit->size) {
                    best_fit = current;
                }
            }
        }
        current = current->next;
    }
    return (strategy == 1 && best_fit) ? best_fit->start : -1; // Retourner l'adresse ou -1
}



int alloc_es_segment(CPU *cpu) {
    int size = *(int*)hashmap_get(cpu->context, "AX");
    int strategy = *(int*)hashmap_get(cpu->context, "BX");
    
    int address = find_free_address_strategy(cpu->memory_handler, size, strategy);
    if (address == -1) {
        *(int*)hashmap_get(cpu->context, "ZF") = 1; // Échec
        return -1;
    }

   // Initialiser le segment ES avec des zéros
   for (int i = 0; i < size; i++) {
    cpu->memory_handler->memory[address + i] = malloc(sizeof(int)); // Allouer de la mémoire pour chaque élément
    *(int*)cpu->memory_handler->memory[address + i] = 0; // Initialiser à zéro
}
    
    *(int*)hashmap_get(cpu->context, "ES") = address; // Enregistrer l'adresse
    *(int*)hashmap_get(cpu->context, "ZF") = 0; // Succès
    return 0;
}
int free_es_segment(CPU *cpu) {

    int address = *(int*)hashmap_get(cpu->context, "ES");
    if (address == -1) return -1; // Aucun segment à libérer
    int size = *(int*)hashmap_get(cpu->context, "AX");

    // Libérer chaque valeur allouée dans le segment ES
    for (int i = 0; i < size; i++) {
        free(cpu->memory_handler->memory[address + i]);
    }

    // Supprimer le segment de la table des segments alloués
    hashmap_remove(cpu->memory_handler->allocated, "ES");
    *(int*)hashmap_get(cpu->context, "ES") = -1; // Réinitialiser ES
    return 0;
}