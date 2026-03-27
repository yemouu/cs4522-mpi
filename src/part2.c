#include <errno.h>
#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "matrix-common.h"

size_t parse_num(const char *string) {
  char *junk;
  const long number = strtol(string, &junk, 10);

  if (errno == ERANGE) {
    fprintf(stderr, "Error: Number was too large\n");
    exit(1);
  }

  if (*junk != '\0') {
    fprintf(stderr, "Error: Number had invalid characters: %s\n", junk);
    exit(1);
  }

  return (size_t)number;
}

int main(int argc, char *argv[]) {
  MPI_Init(&argc, &argv);

  size_t m = 512, n = 512, k = 512;
  if (argc == 4) {
    m = parse_num(argv[1]);
    n = parse_num(argv[2]);
    k = parse_num(argv[3]);
  } else if (argc != 1) {
    fprintf(stderr, "Error: Expected either three arguments (intergers m, n, k) or zero arguments\n");
    exit(1);
  }

  int rank;
  MPI_Comm_rank(MPI_COMM_WORLD, &rank);

  int nproc;
  MPI_Comm_size(MPI_COMM_WORLD, &nproc);

  size_t proc_rows = m / nproc;
  size_t proc_elems = proc_rows * k;

  if (rank == 0) {
    // NOTE: m is the number of rows in the first matrix or the columns in the second matrix
    if ((size_t)nproc > m) {
      fprintf(stderr, "Error: Process number must be less than the number of rows in the first matrix (%zu)\n", m);
      exit(1);
    }

    if (m % nproc != 0) {
      fprintf(stderr, "Error: Matrix rows isn't perfectly divisible by the number of processes\n");
      exit(1);
    }

    double start = 0, end = 0;

    Matrix A = matrix_init(m, k);
    Matrix B = matrix_init(k, n);
    Matrix C = matrix_init(m, n);
    Matrix D = matrix_init(m, n);

    srand(time(NULL));
    matrix_randomize(&A);
    matrix_randomize(&B);

    start = MPI_Wtime();
    MPI_Bcast(B.values, B.rows * B.columns, MPI_INT, 0, MPI_COMM_WORLD);

    Matrix a = matrix_init(proc_rows, A.columns);
    MPI_Scatter(A.values, proc_elems, MPI_INT, a.values, proc_elems, MPI_INT, 0, MPI_COMM_WORLD);

    Matrix c = matrix_init(proc_rows, B.columns);
    gemm(&a, &B, &c);

    MPI_Gather(c.values, proc_elems, MPI_INT, C.values, proc_elems, MPI_INT, 0, MPI_COMM_WORLD);

    end = MPI_Wtime();

    gemm(&A, &B, &D);
    if (matrix_compare(&D, &C)) {
      printf("Done in %fs\n", end - start);
    } else {
      printf("Results were mismatched.\n");
      printf("\nOutput Matrix:\n");
      matrix_print(&C);
      printf("\nControl Matrix:\n");
      matrix_print(&D);
    }

    matrix_free(&A);
    matrix_free(&B);
    matrix_free(&D);
    matrix_free(&C);
    matrix_free(&a);
    matrix_free(&c);
  } else {
    Matrix b = matrix_init(k, n);
    MPI_Bcast(b.values, b.rows * b.columns, MPI_INT, 0, MPI_COMM_WORLD);

    Matrix a = matrix_init(proc_rows, k);
    MPI_Scatter(NULL, proc_elems, MPI_INT, a.values, proc_elems, MPI_INT, 0, MPI_COMM_WORLD);

    Matrix c = matrix_init(proc_rows, b.columns);
    gemm(&a, &b, &c);
    MPI_Gather(c.values, proc_elems, MPI_INT, NULL, 0, NULL, 0, MPI_COMM_WORLD);

    matrix_free(&a);
    matrix_free(&b);
    matrix_free(&c);
  }

  MPI_Finalize();
  return 0;
}
