#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include "cpu.h"
#include "MemoryHandler.h"
#include "parser.h"
#include "HashMap.h"

int test_execute(){
    ParserResult *result = parse("resolve.txt");

    CPU* cpu = cpu_init(1024);

    resolve_constants(result);

    allocate_variables(cpu, result->data_instructions,result->data_count);

    allocate_code_segment(cpu, result->code_instructions, result->code_count);


    printf("\n\nTest de la fonction execute instruction : \n");



    int* ax = (int*) hashmap_get(cpu->context, "AX");
    int* bx = (int*) hashmap_get(cpu->context, "BX");
    int* cx = (int*) hashmap_get(cpu->context, "CX");
    int* dx = (int*) hashmap_get(cpu->context, "DX");

    *ax = 6;
    *bx = 25;
    *cx = 100;
    *dx = 42;

    execute_instruction(cpu, result->code_instructions[1]);

    printf("AX = %d\n", *ax);

    return 0;

}


int test_run(){
    ParserResult *result = parse("resolve.txt");

    CPU* cpu = cpu_init(1024);

    resolve_constants(result);

    allocate_variables(cpu, result->data_instructions,result->data_count);

    allocate_code_segment(cpu, result->code_instructions, result->code_count);


    run_program(cpu);

    printf("\n\n\n");



    return 0;
}

int test_fetch(){
    ParserResult *result = parse("resolve.txt");

    CPU* cpu = cpu_init(1024);

    resolve_constants(result);

    allocate_variables(cpu, result->data_instructions,result->data_count);

    allocate_code_segment(cpu, result->code_instructions, result->code_count);


    printf("\n\nTest de la fonction execute instruction : \n");



    int* ax = (int*) hashmap_get(cpu->context, "AX");
    int* bx = (int*) hashmap_get(cpu->context, "BX");
    int* cx = (int*) hashmap_get(cpu->context, "CX");
    int* dx = (int*) hashmap_get(cpu->context, "DX");

    *ax = 6;
    *bx = 25;
    *cx = 100;
    *dx = 42;

    int* ip = (int*) hashmap_get(cpu->context, "IP");
    printf("IP = %d\n", *ip);

    Instruction* instr = fetch_next_instruction(cpu);
    printf("Instruction = %s %s %s \n", instr->mnemonic,instr->operand1,instr->operand2);   
    printf("IP = %d\n", *ip);

    print_cpu_state(cpu);

    return 0;

}


int test(){

    printf("Lecture du code dans le fichier et Allocation de la memoire des variables ....\n\n");
    ParserResult *result = parse("full.txt");

    CPU* cpu = cpu_init(1024);
    

    printf("Affichage du Data Segment Alloué : \n\n");


    allocate_variables(cpu, result->data_instructions,result->data_count);


    print_data_segment(cpu);



    printf("\n\nTest de la fonction immediate adressing : \n");

    void* ptr = immediate_adressing(cpu, "42");
    if(ptr != NULL){
        printf("Lecture de l'operande réussi: %d\n", *(int*)ptr);
        int* value = (int*)hashmap_get(cpu->constant_pool, "42");
        printf("Search for operand 42 in hashmap | Result = %d\n", *value);
    }

    printf("\n\nTest de la fonction register adressing : \n");

    ptr = register_adressing(cpu, "AX");
    if(ptr != NULL){
        printf("Lecture de l'operande AX russecessi | Result = %d\n", *(int*)ptr);
    }

    printf("\n\nTest de la fonction memory direct adressing : \n");

    ptr = memory_direct_adressing(cpu,"[10]");
    if(ptr != NULL){
        printf("Lecture de l'operande a l adresse 10 russecessi | Result = %d\n", *(int*)ptr);
    }

    printf("\n\nTest de la fonction register indirect adressing : \n");

    ptr = register_indirect_adressing(cpu,"[AX]");
    if(ptr != NULL){
        printf("Lecture de l'operande a l adresse de AX russecessi | Result = %d\n", *(int*)ptr);
    }

    printf("\n\nTest de la fonction resolve adressing : \n");

    ptr = resolve_adressing(cpu,"[10]");
    if(ptr != NULL){
        printf("Resolve [10] | Result = %d\n", *(int*)ptr);
    }
    ptr = resolve_adressing(cpu,"43");
    if(ptr != NULL){
        printf("Resolve 43 | Result = %d\n", *(int*)ptr);
    }
    ptr = resolve_adressing(cpu,"AX");
    if(ptr != NULL){
        printf("Resolve AX | Result = %d\n", *(int*)ptr);
    }
    ptr = resolve_adressing(cpu,"[AX]");
    if(ptr != NULL){
        printf("Resolve [AX] | Result = %d\n", *(int*)ptr);
    }
    
    printf("\n\nTest de la fonction resolve constantes : \n");
    ParserResult *par = parse("resolve.txt");
    printf("Affichage avant la transaformation : \n\n");
    print_parse_result(par);
    //resolve_constants(par);
    printf("\nAffichage apres la transaformation : \n\n");
    print_parse_result(par);



    printf("\n\nTest de la fonction allocate_code_segment : \n");

    allocate_code_segment(cpu, par->code_instructions, par->code_count);
    print_code_segment(cpu);




    return 0;
}

void test_handle_MOV() {
    printf("Test instruction MOV...\n");
    
    // Initialisation
    CPU *cpu = cpu_init(1000);
    
    Instruction instr;
    instr.mnemonic = "MOV";
    
    int src_value = 42;
    int dest_value = 0;
    
    // Exécution
    handle_instruction(cpu, &instr, &src_value, &dest_value);
    
    // Vérification
    assert(dest_value == 42);
    printf("OK: MOV a copié la valeur correctement\n");
    
    // Nettoyage (minimal pour les tests)
    free(cpu->memory_handler->allocated);
    free(cpu->memory_handler->memory);
    free(cpu->memory_handler);
    free(cpu->context);
    free(cpu->constant_pool);
    free(cpu);
}

// Test pour l'instruction ADD
void test_handle_ADD() {
    printf("Test instruction ADD...\n");
    
    // Initialisation
    CPU *cpu = cpu_init(1000);
    
    Instruction instr;
    instr.mnemonic = "ADD";
    
    int src_value = 15;
    int dest_value = 27;
    
    // Exécution
    handle_instruction(cpu, &instr, &src_value, &dest_value);
    
    // Vérification
    assert(dest_value == 42);
    printf("OK: ADD a effectué l'addition correctement\n");
    
    // Nettoyage
    free(cpu->memory_handler->allocated);
    free(cpu->memory_handler->memory);
    free(cpu->memory_handler);
    free(cpu->context);
    free(cpu->constant_pool);
    free(cpu);
}

// Test pour l'instruction CMP (ZF = 1)

// Test pour l'instruction CMP (ZF = 1)
void test_handle_CMP_equal() {
    printf("Test instruction CMP (valeurs égales)...\n");
    
    // Initialisation
    CPU *cpu = cpu_init(1000);

    Instruction *instr=malloc(sizeof(Instruction));
    instr->mnemonic = "CMP";
    
    int src_value = 42;
    int dest_value = 42;
    
    // Exécution
    handle_instruction(cpu, instr, &src_value, &dest_value);
    
    // Vérification
    int *zf_ptr = (int*)hashmap_get(cpu->context, "ZF");

    int *sf_ptr = (int*)hashmap_get(cpu->context, "SF");
    
    assert(zf_ptr != NULL);
    assert(sf_ptr != NULL);
    printf("zf_ptr = %d, sf_ptr = %d\n", *zf_ptr, *sf_ptr);
    assert(*zf_ptr == 1);  // ZF=1 car les valeurs sont égales
    assert(*sf_ptr == 0);  // SF=0 car le résultat est positif
    
    printf("OK: CMP avec valeurs égales a correctement mis à jour les flags\n");

    
    // Nettoyage
    free(cpu->memory_handler->allocated);
    free(cpu->memory_handler->memory);
    free(cpu->memory_handler);
    free(cpu->context);
    free(cpu->constant_pool);
    free(cpu);
}

// Test pour l'instruction CMP (ZF = 0, SF = 0)
void test_handle_CMP_greater() {
    printf("Test instruction CMP (dest > src)...\n");
    
    // Initialisation
    CPU *cpu = cpu_init(1000);
    
    Instruction instr;  
    instr.mnemonic = "CMP";
    
    int src_value = 10;
    int dest_value = 20;

    int *zf_ptr = (int*)hashmap_get(cpu->context, "ZF");

    int *sf_ptr = (int*)hashmap_get(cpu->context, "SF");
    
    
    // Exécution
    handle_instruction(cpu, &instr, &src_value, &dest_value);
    
    
    assert(zf_ptr != NULL);
    assert(sf_ptr != NULL);
    assert(*zf_ptr == 0);  // ZF=0 car les valeurs sont différentes
    assert(*sf_ptr == 0);  // SF=0 car le résultat est positif
    
    printf("OK: CMP avec dest > src a correctement mis à jour les flags\n");
    
    // Nettoyage
    free(cpu->memory_handler->allocated);
    free(cpu->memory_handler->memory);
    free(cpu->memory_handler);
    free(cpu->context);
    free(cpu->constant_pool);
    free(cpu);
}

// Test pour l'instruction CMP (ZF = 0, SF = 1)
void test_handle_CMP_less() {
    printf("Test instruction CMP (dest < src)...\n");
    
    // Initialisation
    CPU *cpu = cpu_init(1000);
    
    Instruction instr;
    instr.mnemonic = "CMP";
    
    int src_value = 30;
    int dest_value = 20;    

    int *zf_ptr = (int*)hashmap_get(cpu->context, "ZF");

    int *sf_ptr = (int*)hashmap_get(cpu->context, "SF");
    
    
    // Exécution
    handle_instruction(cpu, &instr, &src_value, &dest_value);
    
    
    assert(zf_ptr != NULL);
    assert(sf_ptr != NULL);
    assert(*zf_ptr == 0);  // ZF=0 car les valeurs sont différentes
    assert(*sf_ptr == 1);  // SF=0 car le résultat est positif
    
    printf("OK: CMP avec dest < src a correctement mis à jour les flags\n");
    
    // Nettoyage
    free(cpu->memory_handler->allocated);
    free(cpu->memory_handler->memory);
    free(cpu->memory_handler);
    free(cpu->context);
    free(cpu->constant_pool);
    free(cpu);
}

// Test pour l'instruction JMP
void test_handle_JMP() {
    printf("Test instruction JMP...\n");
    
    // Initialisation
    CPU *cpu = cpu_init(1000);
    
    Instruction instr;
    instr.mnemonic = "JMP";
    instr.operand1 = "100";  // Adresse cible du saut
    
    int a = 100 ;
    // Exécution
    handle_instruction(cpu, &instr,&a ,NULL);
    
    // Vérification
    int *ip_ptr = (int*)hashmap_get(cpu->context, "IP");
    printf("ip_ptr = %d\n", *ip_ptr);
    assert(ip_ptr != NULL);
    assert(*ip_ptr == 100);  // IP devrait être mis à jour à 100
    
    printf("OK: JMP a correctement mis à jour le pointeur d'instruction\n");
    
    // Nettoyage
    free(cpu->memory_handler->allocated);
    free(cpu->memory_handler->memory);
    free(cpu->memory_handler);
    free(cpu->context);
    free(cpu->constant_pool);
    free(cpu);
}

// Test pour l'instruction JZ (condition vraie)
void test_handle_JZ_true() {
    printf("Test instruction JZ (ZF=1)...\n");
    
    // Initialisation
    CPU *cpu = cpu_init(1000);
    
    // Définir ZF=1

    int* zf = (int*) hashmap_get(cpu->context, "ZF");
    *zf=1;
    Instruction instr;
    instr.mnemonic = "JZ";
    int a = 200;  // Adresse cible du saut

    
    // Exécution
    handle_instruction(cpu, &instr,&a ,NULL);
        // Vérification
        int *ip_ptr = (int*)hashmap_get(cpu->context, "IP");
        printf("ip_ptr = %d\n", *ip_ptr);
        assert(ip_ptr != NULL);
        assert(*ip_ptr == 200);  // IP devrait être mis à jour à 100
        
    
    
    printf("OK: JZ avec ZF=1 a correctement effectué le saut\n");
    
    // Nettoyage
    free(cpu->memory_handler->allocated);
    free(cpu->memory_handler->memory);
    free(cpu->memory_handler);
    free(cpu->context);
    free(cpu->constant_pool);
    free(cpu);
}
// Test pour l'instruction JNZ (condition vraie)
void test_handle_JNZ_true() {
    printf("Test instruction JNZ (ZF=0)...\n");
    
    // Initialisation
    CPU *cpu = cpu_init(1000);
    
    int* zf = (int*) hashmap_get(cpu->context, "ZF");
    *zf=0;
    Instruction instr;
    instr.mnemonic = "JNZ";
    int a = 300;  // Adresse cible du saut

    
    // Exécution
    handle_instruction(cpu, &instr,&a ,NULL);
        // Vérification
        int *ip_ptr = (int*)hashmap_get(cpu->context, "IP");
        printf("ip_ptr = %d\n", *ip_ptr);
        assert(ip_ptr != NULL);
        assert(*ip_ptr == 300);  // IP devrait être mis à jour à 100
        
    
    printf("OK: JNZ avec ZF=0 a correctement effectué le saut\n");
    
    // Nettoyage
    free(cpu->memory_handler->allocated);
    free(cpu->memory_handler->memory);
    free(cpu->memory_handler);
    free(cpu->context);
    free(cpu->constant_pool);
    free(cpu);
}



int test2(){
    printf("Exécution des tests pour handle_instruction()...\n\n");
    
    test_handle_MOV();
    test_handle_ADD();
    test_handle_CMP_equal();
    test_handle_CMP_greater();
    test_handle_CMP_less();
    test_handle_JMP();
    test_handle_JZ_true();
    test_handle_JNZ_true();
    
    printf("\nTous les tests ont réussi!\n");
    return 0;
}
int main() {
    CPU* cpu = setup_test_environment();
    if (!cpu) return 1;

    // Pointeurs vers les registres
    int* ax = (int*) hashmap_get(cpu->context, "AX");
    int* bx = (int*) hashmap_get(cpu->context, "BX");
    int* cx = (int*) hashmap_get(cpu->context, "CX");
    //int* dx = (int*) hashmap_get(cpu->context, "DX");

    // === 1. Registre → Registre : MOV AX, BX ===
    handle_MOV(cpu, bx, ax);
    printf("AX = %d (attendu: BX = 6)\n", *ax);

    // === 2. Mémoire → Registre : MOV AX, [DS:2] ===
    int* mem_value_2 = (int*) load(cpu->memory_handler, "DS", 2); // devrait valoir 25
    handle_MOV(cpu, mem_value_2, ax);
    printf("AX = %d (attendu: 25)\n", *ax);

    // === 3. Registre → Mémoire : MOV [DS:5], CX ===
    int* dest_mem = (int*) malloc(sizeof(int)); // emplacement temporaire
    *dest_mem = 0;
    handle_MOV(cpu, cx, dest_mem);
    store(cpu->memory_handler, "DS", 5, dest_mem);
    int* result = (int*) load(cpu->memory_handler, "DS", 5);
    printf("[DS:5] = %d (attendu: CX = 100)\n", *result);

    // === 4. Valeur immédiate → Registre : MOV AX, 42 ===
    int imm = 42;
    handle_MOV(cpu, &imm, ax);
    printf("AX = %d (attendu: 42)\n", *ax);

    printf("\n\n/******** TESTS SUPPLEMENTAIRES ********/\n\n");
    
    //test2();

    //test();

    //test_fetch();

    test_run();



 

    return 0;
}
