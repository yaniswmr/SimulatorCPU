#ifndef CPU_H
#define CPU_H

#include <stdio.h>
#include <stdlib.h>
#include <regex.h>
#include "parser.h"
#include "MemoryHandler.h"
#include <string.h>




typedef struct {
MemoryHandler * memory_handler ; // Gestionnaire de memoire
HashMap * context ; // Registres (AX, BX, CX, DX)
HashMap * constant_pool;
} CPU ;

CPU * cpu_init(int memory_size);

void cpu_destroy(CPU *cpu);

void handle_MOV(CPU* cpu, void* src, void* dest);

void *store(MemoryHandler *handler, const char *segment_name, int pos, void *data);

void *load(MemoryHandler *handler, const char *segment_name, int pos);

void allocate_variables(CPU *cpu, Instruction **data_instructions, int data_count);

void print_data_segment(const CPU *cpu);

int matches(const char *pattern, const char *string);

void *immediate_adressing(CPU *cpu, const char *operand);

void *register_adressing(CPU *cpu, const char *operand);

void *memory_direct_adressing(CPU *cpu, const char *operand);

void *register_indirect_adressing(CPU *cpu, const char *operand);

void *resolve_adressing(CPU *cpu, const char *operand);

char *trim(char *str);

int search_and_replace(char **str, HashMap *values);

int resolve_constants(ParserResult *result);

void allocate_code_segment(CPU *cpu, Instruction **code_instructions, int code_count);

void print_code_segment(const CPU *cpu);

int push_value(CPU *cpu, int value) ;

int pop_value(CPU *cpu, int *dest) ;

int handle_instruction(CPU *cpu, Instruction *instr, void *src, void *dest);

int execute_instruction(CPU *cpu,Instruction *instr);

Instruction* fetch_next_instruction(CPU *cpu);

void print_cpu_state(CPU *cpu);

void print_stack_segment(const CPU *cpu);

int run_program(CPU *cpu);

CPU* setup_test_environment();


void* segment_override_addressing(CPU* cpu, const char* operand);

int alloc_es_segment(CPU *cpu);

int free_es_segment(CPU *cpu); 

#endif 