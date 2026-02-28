#ifndef MEMORYHANDLER_H
#define MEMORYHANDLER_H
#include "HashMap.h"

typedef struct segment
{
    int start;            
    int size;             
    struct segment *next; 
} Segment;

typedef struct memoryHandler
{
    void **memory;      
    int total_size;     
    Segment *free_list; 
    HashMap *allocated; 
} MemoryHandler;


MemoryHandler *memory_init(int size);

Segment *find_free_segment(MemoryHandler *handler, int start, int size, Segment **prev);

char *create_name(HashMap *map, const char *base_name);

int create_segment(MemoryHandler *handler, const char *name, int start, int size);

int remove_segment(MemoryHandler *handler, const char *name);

void destroy_segment(Segment *seg);

#endif 
