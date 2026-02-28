#ifndef PARSER_H
#define PARSER_H

#include "HashMap.h" 
#include <stddef.h>  


typedef struct {
    char *mnemonic;   
    char *operand1;   
    char *operand2;   
} Instruction;


typedef struct {
    Instruction **data_instructions;  
    int data_count;                   

    Instruction **code_instructions;  
    int code_count;                   

    HashMap *labels;                  
    HashMap *memory_locations;        
} ParserResult;


Instruction *parse_data_instruction(const char *line, HashMap *memory_locations, int * current_address);

Instruction* parse_code_instruction(const char *line, HashMap *labels, int code_count);

ParserResult *parse(const char *filename);

void free_parser_result(ParserResult *result);

void print_parse_result(ParserResult *result);

#endif 
