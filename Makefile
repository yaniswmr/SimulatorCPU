

all: MemoryHandlerTest ParserTest CpuTest StackTest


# Génère l'exécutable TestMemoryHandler
MemoryHandlerTest: MemoryHandlerTest.o MemoryHandler.o HashMap.o
	gcc -Wall -g MemoryHandlerTest.o MemoryHandler.o HashMap.o -o MemoryHandlerTest

# Génère l'exécutable ParserTest
ParserTest: ParserTest.o parser.o MemoryHandler.o HashMap.o
	gcc -Wall -g ParserTest.o parser.o MemoryHandler.o HashMap.o -o ParserTest

# Génère l'exécutable CpuTest
CpuTest: CpuTest.o cpu.o parser.o MemoryHandler.o HashMap.o
	gcc -Wall -g CpuTest.o cpu.o parser.o MemoryHandler.o HashMap.o -o CpuTest

# Génère l'exécutable StackTest
StackTest: StackTest.o  MemoryHandler.o HashMap.o cpu.o parser.o
	gcc -Wall -g StackTest.o cpu.o parser.o MemoryHandler.o HashMap.o -o StackTest

# Compilation des fichiers .c en .o

StackTest.o: StackTest.c cpu.h parser.h MemoryHandler.h HashMap.h
	gcc -Wall -g -c StackTest.c

CpuTest.o: CpuTest.c cpu.h parser.h MemoryHandler.h HashMap.h 
	gcc -Wall -g -c CpuTest.c

MemoryHandlerTest.o: MemoryHandlerTest.c
	gcc -Wall -g -c MemoryHandlerTest.c

ParserTest.o: ParserTest.c
	gcc -Wall -g -c ParserTest.c


cpu.o: cpu.c cpu.h 
	gcc -Wall -g -c cpu.c

parser.o: parser.c parser.h
	gcc -Wall -g -c parser.c

MemoryHandler.o: MemoryHandler.c MemoryHandler.h HashMap.h
	gcc -Wall -g -c MemoryHandler.c

HashMap.o: HashMap.c HashMap.h
	gcc -Wall -g -c HashMap.c

# Nettoyage des fichiers objets et exécutables
clean:
	rm -f *.o MemoryHandlerTest ParserTest CpuTest
