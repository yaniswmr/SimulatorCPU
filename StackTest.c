#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include "cpu.h"
#include "MemoryHandler.h"
#include "parser.h"
#include "HashMap.h"



int test_run(){
    ParserResult *result = parse("stack.txt");

    CPU* cpu = cpu_init(1024);

    resolve_constants(result);

    allocate_variables(cpu, result->data_instructions,result->data_count);

    allocate_code_segment(cpu, result->code_instructions, result->code_count);


    run_program(cpu);

    print_stack_segment(cpu);


    return 0;
}

int main(){


    test_run();



    return  0;
}