#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "HashMap.h"
#include "parser.h"



Instruction *parse_data_instruction(const char *line, HashMap *memory_locations, int * current_address) {
    
    Instruction *ins = malloc(sizeof(Instruction));

    char *copy = strdup(line); 
    char *token = strtok(copy, " ");
    if (!token) return NULL;

  
    ins->mnemonic = strdup(token);


    token = strtok(NULL, " ");
    if (!token) {
        free(copy);
        return NULL;
    }
    ins->operand1 = strdup(token);


    token = strtok(NULL, "");
    if (!token) {
        free(copy);
        return NULL;
    }
    ins->operand2 = strdup(token);

    int count = 1;
    for (char *c = ins->operand2; *c; c++) {
        if (*c == ',') count++;
    }

    int* ptr_data_count = malloc(sizeof(int));
    *ptr_data_count = *current_address;  

   
    hashmap_insert(memory_locations, ins->mnemonic,ptr_data_count);

    *current_address += count;

    free(copy);
    return ins;

}

Instruction* parse_code_instruction(const char *line, HashMap *labels, int code_count) {

    if (!line) return NULL;
 
    Instruction *instruction = malloc(sizeof(Instruction));
    if (!instruction) return NULL;
 

    char label[50], mnemonic[50], operand1[50], operand2[100];
    label[0] = mnemonic[0] = operand1[0] = operand2[0] = '\0';
 
 
    const char *ptr = strchr(line, ':');
 
 
    if (ptr != NULL) { // Il y a un label dans l'instruction
        // Lire le label
        sscanf(line, "%[^:]:", label);
        //Pour l'insertion dans la table de hachage, on doit donner une adresse d'un entier, 
        //On crée un nouveau poointeur qui pointe vers le tas car code_value est une variable locale
        int* ptr_code_count = malloc(sizeof(int));
        *ptr_code_count = code_count;   
        hashmap_insert(labels, label, ptr_code_count);
 
 
        // Se replacer après le ':' pour lire le reste de l'instruction
        line = ptr + 1;
        //dans le cas ou y a plus d'espaces , line = ptr + 2 ça marche
        while (*line == ' ') line++;
    }
 
 
    // Lire les parties de l'instruction
    int n = sscanf(line, "%s %[^,],%s", mnemonic, operand1, operand2);
    if (n < 1) {
        free(instruction);
        return NULL;
    }
 
    instruction->mnemonic = strdup(mnemonic);
    instruction->operand1 = strdup(operand1);
    instruction->operand2 = strdup(operand2);

    if(!instruction->mnemonic || !instruction->operand1 || !instruction->operand2){
        free(instruction->mnemonic);
        free(instruction->operand1);
        free(instruction->operand2);
        free(instruction);
        return NULL;
    }

    return instruction;
}


 
ParserResult *parse(const char *filename) {
    FILE *file = fopen(filename, "r");
    if (!file) return NULL;

    ParserResult *result = malloc(sizeof(ParserResult));
    result->data_instructions = NULL;
    result->data_count = 0;
    result->code_instructions = NULL;
    result->code_count = 0;
    result->labels = hashmap_create();
    result->memory_locations = hashmap_create();


    int address_count = 0 ;


    char line[256];
    int in_data = 0, in_code = 0;

    while (fgets(line, sizeof(line), file)) {
        // Enlever le saut de ligne final
        line[strcspn(line, "\n")] = '\0';

        // Gestion des sections
        //On vérifie si la ligne commence par .DATA ou .CODE
        //Si elle commence par .DATA on va traiter le cas pour les instructions .DATA
        if (strcmp(line, ".DATA") == 0) {
            in_data = 1;
            in_code = 0;

        //vu qu'on est sur la ligne définissant la zone de données on va skiper direct vers la prochaine ligne en utilisant continue
            continue;

        //Si elle commence par .CODE on va traiter le cas pour les instructions .CODE
        } else if (strcmp(line, ".CODE") == 0) {
            in_code = 1;
            in_data = 0;
            continue;
        }


        if (in_data) {
            
            Instruction *inst = parse_data_instruction(line, result->memory_locations, &address_count);
            if (inst) {
                //
                result->data_count++;
                result->data_instructions = realloc(result->data_instructions, sizeof(Instruction *) * (result->data_count));
                result->data_instructions[result->data_count-1] = inst;
            }
        } else if (in_code) {

            Instruction *inst = parse_code_instruction(line, result->labels,result->code_count);
            if (inst) {
                result->code_count++;
                result->code_instructions = realloc(result->code_instructions, sizeof(Instruction *) * (result->code_count));
                result->code_instructions[result->code_count-1] = inst;
            }
        }
    }

    fclose(file);
    return result;
}


void free_parser_result(ParserResult *result) {

    if(!result){
        return;
    }

    //On parcourt les instructions et on les free
    for (int i = 0; i < result->data_count; i++) {
        Instruction *instruction = result->data_instructions[i];
        free(instruction->mnemonic);
        free(instruction->operand1);
        free(instruction->operand2);
        free(instruction);
    }
    free(result->data_instructions);


    for (int i = 0; i < result->code_count; i++) {
        Instruction *instruction = result->code_instructions[i];
        free(instruction->mnemonic);
        free(instruction->operand1);
        free(instruction->operand2);
        free(instruction);
    }
    free(result->code_instructions);

    hashmap_destroy(result->labels);
    hashmap_destroy(result->memory_locations);

    free(result);

    }


// Fonction supplémentaire pour afficher la structure ParserResult
void print_parse_result(ParserResult *result) {

    if(!result){
        return;
    }

    printf("DATA INSTRUCTIONS:\n");
    for (int i = 0; i < result->data_count; i++) {
        Instruction *instruction = result->data_instructions[i];
        printf("%s %s %s\n", instruction->mnemonic, instruction->operand1, instruction->operand2);
    }
 
    printf("\nCODE INSTRUCTIONS:\n");
    for (int i = 0; i < result->code_count; i++) {
        Instruction *instruction = result->code_instructions[i];
        printf("%s %s %s\n", instruction->mnemonic, instruction->operand1, instruction->operand2);
    }

    printf("\nLABELS:\n");
    for (int i = 0; i < 128; i++) {
        if (!result->labels->table[i].key) continue;
        char *key = result->labels->table[i].key;
        void *value = result->labels->table[i].value;
        printf("%s %d\n", key, *(int*)value);
    }

    printf("\nMEMORY LOCATIONS:\n");
    for (int i = 0; i < 128; i++) {
        if (!result->memory_locations->table[i].key) continue;
        char *key = result->memory_locations->table[i].key;
        void *value = result->memory_locations->table[i].value;
        printf("%s %d\n", key, *(int*)value);
    }

}