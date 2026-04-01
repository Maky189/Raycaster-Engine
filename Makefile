CC = gcc
CFLAGS = -Wall -Wextra -O2 -Iexternal/glad/include
LDFLAGS = -lGL -lGLU -lglut
SRC = main.c external/glad/src/glad.c
OBJ = $(SRC:.c=.o)

all: raycaster

raycaster: $(OBJ)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

run: raycaster
	./raycaster

clean:
	rm -f $(OBJ) raycaster

