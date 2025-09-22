COMP = gcc
CC_FLAGS = -Wall
LIBS = -lc -lncurses -lm -lSDL2

3drenderer : main.c 
	${COMP} $< -o $@ ${LIBS}