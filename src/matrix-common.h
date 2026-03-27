#ifndef matrix_common_h_INCLUDE

#include <stdbool.h>
#include <stddef.h>

typedef struct {
  int *values;
  size_t rows;
  size_t columns;
} Matrix;

#define MATRIX_MIN_VALUE 1
#define MATRIX_MAX_VALUE 100

Matrix matrix_init(size_t rows, size_t columns);
void matrix_free(Matrix *matrix);

void matrix_randomize(Matrix *matrix);
void matrix_print(Matrix *matrix);
bool matrix_compare(Matrix *a, Matrix *b);

void gemm(Matrix *a, Matrix *b, Matrix *c);

#endif // matrix_common_h_INCLUDE
