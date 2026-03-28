# CS 4522 Project 2: MPI
Exploration of the MPI library

[Link to this repo](https://github.com/yemouu/cs4522-mpi)

# Compile
To compile all three parts:
```sh
make
```

To compile a single part:
```sh
make part1
make part2
make part3
make quicksort
```

# Run
Where `N` is the number of processes to run the program with.
The `--use-hwthread-cpus`flag may not be needed depending on the MPI implementation being used
## Part 1 & 2
```sh
mpiexec -n N --use-hwthread-cpus ./part1 # by default it uses values 512 512 512
mpiexec -n N --use-hwthread-cpus ./part1 4096 4096 4096

mpiexec -n N --use-hwthread-cpus ./part2 # by default it uses values 512 512 512
mpiexec -n N --use-hwthread-cpus ./part2 4096 4096 4096
```

## Part 3
```sh
mpiexec -n N --use-hwthread-cpus ./part3
./quicksort # To run the serial implementation of quicksort
```
