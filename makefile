.POSIX:
CC = mpicc
CFLAGS = -Wall -Wextra -Werror -pedantic -O3
# Having `-fsanitize=address` enabled can cause issues with some mpi implementations
# CFLAGS = -Wall -Wextra -Werror -pedantic -fsanitize=undefined -O -g

part1: src/main.o
	$(CC) $(CFLAGS) -o part1 src/main.o
src/main.o: src/main.c

clean:
	rm -f part1 src/*.o
