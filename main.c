#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <regex.h>
#include "HashMap.h"
#include "MemoryHandler.h"
#include "parser.h"
#include "cpu.h"
#include "regexFunctions.h"

#define TABLE_SIZE 128 


int main() {
    CPU* cpu = setup_test_environment();
    if (!cpu) return 1;

    printf("== Début des tests d'adressage ==\n");

    // 1. Adressage immédiat (valeur -> registre)
    int immediate_value = 42;
    int* ax = (int*) hashmap_get(cpu->context, "AX");
    handle_MOV(cpu, &immediate_value, ax);
    printf("AX après adressage immédiat : %d\n", *ax);

    // 2. Adressage direct (mémoire -> registre)
    int* cx = (int*) hashmap_get(cpu->context, "CX");
    int* bx = (int*) hashmap_get(cpu->context, "BX"); // utilisé comme destination ici
    int* mem_direct = (int*) load(cpu->memory_handler, "DS", 2); // Ex: DS[2] = 25
    handle_MOV(cpu, mem_direct, bx);
    printf("BX après adressage direct (DS[2]) : %d\n", *bx);

    // 3. Adressage indirect (registre -> mémoire)
    *cx = 4; // CX pointe sur l'index 4
    int* mem_indirect = (int*) load(cpu->memory_handler, "DS", *cx); // DS[CX]
    int* dx = (int*) hashmap_get(cpu->context, "DX");
    handle_MOV(cpu, mem_indirect, dx);
    printf("DX après adressage indirect (DS[CX=4]) : %d\n", *dx);

    // 4. Adressage registre à registre (AX -> CX)
    handle_MOV(cpu, ax, cx);
    printf("CX après adressage registre à registre (AX -> CX) : %d\n", *cx);

    printf("== Fin des tests ==\n");

    return 0;
}
