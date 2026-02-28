#ifndef EXTRA_H
#define EXTRA_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <regex.h>
#include "HashMap.h"
#include "MemoryHandler.h"
#include "parser.h"
#include "cpu.h"
#include "stack.h"


void* segment_override_addressing(CPU* cpu, const char* operand) ;
int find_free_address_strategy(MemoryHandler* handler, int size, int strategy) ;
int alloc_es_segment(CPU* cpu) ;
int free_es_segment(CPU* cpu) ;

#endif