.POSIX:
CC = mpicc
CFLAGS = -Wall -Wextra -Werror -pedantic -O3
# CFLAGS = -Wall -Wextra -Werror -pedantic -fsanitize=undefined -O -g

all: part1 part2 part3

part1: src/part1.o src/matrix-common.o
	$(CC) $(CFLAGS) -o part1 src/part1.o src/matrix-common.o
src/part1.o: src/part1.c

part2: src/part2.o src/matrix-common.o
	$(CC) $(CFLAGS) -o part2 src/part2.o src/matrix-common.o
src/part2.o: src/part2.c

src/matrix-common.o: src/matrix-common.c

part3: src/part3.o
	$(CC) $(CFLAGS) -o part3 src/part3.o
src/part3.o: src/part3.c

quicksort: src/quicksort-serial.o
	$(CC) $(CFLAGS) -o quicksort src/quicksort-serial.o
src/quicksort-serial.o: src/quicksort-serial.c

clean:
	rm -f part1 part2 part3 quicksort src/*.o
