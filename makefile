COMP = gcc
CC_FLAGS = -Wall
LIBS = -lc -lncurses -lm -lSDL2

3drenderer : main.c stl_reader.c
	${COMP} -c main.c
	${COMP} -c stl_reader.c
	${COMP} main.o stl_reader.o -o $@ ${LIBS}