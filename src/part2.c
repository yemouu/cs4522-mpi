#include <errno.h>
#include <mpi.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

typedef struct {
  int *values;
  size_t rows;
  size_t columns;
} Matrix;

#define MATRIX_MIN_VALUE 1
#define MATRIX_MAX_VALUE 4

Matrix matrix_init(size_t rows, size_t columns) {
  Matrix matrix = {.values = calloc(rows * columns, sizeof(int)), .rows = rows, .columns = columns};

  if (matrix.values == NULL) {
    fprintf(stderr, "Error: Failed to allocate memory for matrix\n");
    exit(1);
  }

  return matrix;
}

void matrix_free(Matrix *matrix) {
  if (matrix->values == NULL)
    return;

  free(matrix->values);
}

void matrix_randomize(Matrix *matrix) {
  for (size_t index = 0; index < matrix->rows * matrix->columns; index++)
    matrix->values[index] = rand() % (MATRIX_MAX_VALUE + 1) + MATRIX_MIN_VALUE;
}

void matrix_print(Matrix *matrix) {
  for (size_t row = 0; row < matrix->rows; row++) {
    for (size_t column = 0; column < matrix->columns; column++)
      printf("%d\t", matrix->values[row * matrix->columns + column]);

    printf("\n");
  }
}

bool matrix_compare(Matrix *a, Matrix *b) {
  if ((a->rows != b->rows) || (a->columns != b->columns))
    return false;

  for (size_t index = 0; index < a->rows * a->columns; index++)
    if (a->values[index] != b->values[index])
      return false;

  return true;
}

void gemm(Matrix *a, Matrix *b, Matrix *c) {
  for (size_t lane = 0; lane < a->columns; lane++)
    for (size_t row = 0; row < a->rows; row++)
      for (size_t column = 0; column < b->columns; column++)
        c->values[row * b->columns + column] +=
            a->values[row * a->columns + lane] * b->values[lane * b->columns + column];
}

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

  int processor_rank;
  MPI_Comm_rank(MPI_COMM_WORLD, &processor_rank);

  int processor_count;
  MPI_Comm_size(MPI_COMM_WORLD, &processor_count);

  size_t partition_size = m / processor_count;

  if (processor_rank == 0) {
    // NOTE: m is the number of rows in the first matrix or the columns in the second matrix
    if ((size_t)processor_count > m) {
      fprintf(stderr, "Error: Process number must be less than the number of rows in the first matrix (%zu)\n", m);
      exit(1);
    }

    if (m % processor_count != 0) {
      fprintf(stderr, "Error: Matrix rows isn't perfectly divisible by the number of processes\n");
      exit(1);
    }

    double start = 0, end = 0;

    Matrix operandOne = matrix_init(m, k);
    Matrix operandTwo = matrix_init(k, n);
    Matrix control = matrix_init(m, n);
    Matrix output = matrix_init(m, n);

    srand(time(NULL));
    matrix_randomize(&operandOne);
    matrix_randomize(&operandTwo);

    start = MPI_Wtime();
    for (int process = 1; process < processor_count; process++) {
      // printf("(%d) Send\n", processor_rank);
      MPI_Send(operandTwo.values, operandTwo.rows * operandTwo.columns, MPI_INT, process, 0, MPI_COMM_WORLD);
    }

    // process 0's work is done later after sending everything
    for (int process = 1; process < processor_count; process++) {
      int *matrix_block = malloc(partition_size * operandOne.columns * sizeof(int));
      for (size_t row = 0; row < partition_size; row++)
        for (size_t column = 0; column < operandOne.columns; column++)
          // `process * partition_size` gives us the row offset for each block
          matrix_block[row * operandOne.columns + column] =
              operandOne.values[(process * partition_size + row) * operandOne.columns + column];

      // printf("(%d) Send\n", processor_rank);
      MPI_Send(matrix_block, partition_size * operandOne.columns, MPI_INT, process, 0, MPI_COMM_WORLD);
      free(matrix_block);
    }

    Matrix a = matrix_init(partition_size, operandOne.columns);
    for (size_t row = 0; row < partition_size; row++)
      for (size_t column = 0; column < operandOne.columns; column++)
        a.values[row * operandOne.columns + column] = operandOne.values[row * operandOne.columns + column];

    Matrix c = matrix_init(partition_size, operandTwo.columns);
    gemm(&a, &operandTwo, &c);

    for (size_t row = 0; row < partition_size; row++)
      for (size_t column = 0; column < output.columns; column++)
        output.values[row * output.columns + column] = c.values[row * c.columns + column];

    for (int process = 1; process < processor_count; process++) {
      // printf("(%d) Recv\n", processor_rank);
      MPI_Recv(output.values + ((process * partition_size) * operandOne.columns), partition_size * output.columns,
               MPI_INT, process, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    }
    end = MPI_Wtime();

    gemm(&operandOne, &operandTwo, &control);
    if (matrix_compare(&control, &output)) {
      printf("Done in %fs\n", end - start);
    } else {
      printf("Results were mismatched.\n");
      printf("\nOutput Matrix:\n");
      matrix_print(&output);
      printf("\nControl Matrix:\n");
      matrix_print(&control);
    }

    matrix_free(&operandOne);
    matrix_free(&operandTwo);
    matrix_free(&control);
    matrix_free(&output);
    matrix_free(&a);
    matrix_free(&c);
  } else {
    // printf("(%d) Recv\n", processor_rank);
    Matrix b = matrix_init(k, n);
    MPI_Recv(b.values, b.rows * b.columns, MPI_INT, 0, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    Matrix c = matrix_init(partition_size, b.columns);

    // printf("(%d) Recv\n", processor_rank);
    Matrix a = matrix_init(partition_size, k);
    MPI_Recv(a.values, partition_size * a.columns, MPI_INT, 0, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

    // printf("(%d) Send\n", processor_rank);
    gemm(&a, &b, &c);
    MPI_Send(c.values, c.rows * c.columns, MPI_INT, 0, 0, MPI_COMM_WORLD);

    matrix_free(&a);
    matrix_free(&b);
    matrix_free(&c);
  }

  // printf("(%d) Done\n", processor_rank);
  MPI_Finalize();
  return 0;
}
