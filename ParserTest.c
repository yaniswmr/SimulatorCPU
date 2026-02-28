#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "HashMap.h"
#include "MemoryHandler.h"
#include "parser.h"


#define TABLE_SIZE 128 





int main() {

    ParserResult *result = parse("full.txt");
    print_parse_result(result);

    return 0;
}
