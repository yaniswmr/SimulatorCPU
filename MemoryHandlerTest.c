#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "HashMap.h"
#include "MemoryHandler.h"



int main(){

    MemoryHandler* memory_handler = memory_init(1024);

    create_segment(memory_handler, "yanisouamar", 0, 10);
    create_segment (memory_handler, "yanisouamar", 30, 10);

    void* res = hashmap_get(memory_handler->allocated, "yanisouamar");

    Segment* search = (Segment*) res;

    for(int i = 0; i < 128; i++){
        if(memory_handler->allocated->table[i].key){
            printf("Key : %s\n",memory_handler->allocated->table[i].key);
            Segment* abcd = (Segment*) memory_handler->allocated->table[i].value;
            printf("start : %d\n",abcd->start);
            printf("size : %d\n",abcd->size);

        }
    }
    printf("%d\n",search->start);
    printf("%d\n",search->size);    

    
    return 0;   
}