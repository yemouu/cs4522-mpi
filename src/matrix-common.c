#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#include "matrix-common.h"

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
