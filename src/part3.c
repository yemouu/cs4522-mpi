#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define ARRAY_LEN 1000000

void swap(int *a, int *b) {
  int t = *a;
  *a = *b;
  *b = t;
}

int partition(int arr[], int low, int high) {
  int pivot = arr[high]; // pivot
  int i = (low - 1);     // Index of smaller element

  for (int j = low; j <= high - 1; j++) {
    if (arr[j] < pivot) {
      i++; // increment index of smaller element
      swap(&arr[i], &arr[j]);
    }
  }

  swap(&arr[i + 1], &arr[high]);
  return (i + 1);
}

void quickSort(int arr[], int low, int high) {
  if (low < high) {
    int pi = partition(arr, low, high);
    quickSort(arr, low, pi - 1);
    quickSort(arr, pi + 1, high);
  }
}

void merge(int *out, int *buf, int *buf2, size_t len) {
  size_t buffer_index = 0;
  size_t buffer2_index = 0;

  for (size_t out_index = 0; out_index < len * 2; out_index++) {
    out[out_index] = (buf[buffer_index] < buf2[buffer2_index]) ? buf[buffer_index++] : buf2[buffer2_index++];

    if (buffer_index >= len) {
      while (buffer2_index < len)
        out[++out_index] = buf2[buffer2_index++];
      break;
    }

    if (buffer2_index >= len) {
      while (buffer_index < len)
        out[++out_index] = buf[buffer_index++];
      break;
    }
  }
}

int main(void) {
  MPI_Init(NULL, NULL);
  int *data = malloc(ARRAY_LEN * sizeof(int));

  int rank;
  MPI_Comm_rank(MPI_COMM_WORLD, &rank);

  int nproc;
  MPI_Comm_size(MPI_COMM_WORLD, &nproc);

  // if (nproc < 2) {
  //   fprintf(stderr, "Error: requires more than two processes\n");
  //   exit(1);
  // }

  if ((nproc & (nproc - 1)) != 0) {
    fprintf(stderr, "Error: number of processes must be a power of 2\n");
    exit(1);
  }

  if (rank == 0) {
    char str[100];

    int count = 0;
    FILE *fp = fopen("data.txt", "r");
    while (fscanf(fp, "%s", str) != EOF) {
      data[count] = atoi(str);
      count++;
    }

    fclose(fp);
  }

  double start, end;
  start = MPI_Wtime();

  size_t part_len = ARRAY_LEN / nproc;
  int *part = malloc(part_len * sizeof(int));
  MPI_Scatter(data, part_len, MPI_INT, part, part_len, MPI_INT, 0, MPI_COMM_WORLD);

  quickSort(part, 0, part_len - 1);

  size_t parts = nproc;
  while (parts > 1) {
    if (rank != 0 && rank % (nproc / (parts / 2)) != 0) {
      MPI_Send(part, part_len, MPI_INT, rank - (nproc / parts), 0, MPI_COMM_WORLD);
      break;
    }

    int *recv_part = malloc(part_len * sizeof(int));
    MPI_Recv(recv_part, part_len, MPI_INT, rank + (nproc / parts), 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

    int *temp = malloc(part_len * 2 * sizeof(int));
    merge(temp, part, recv_part, part_len);

    free(part);
    free(recv_part);
    part = temp;

    parts /= 2;
    part_len *= 2;
  }

  data = part;
  end = MPI_Wtime();

  if (rank == 0) {
    for (size_t index = 1; index < ARRAY_LEN; index++)
      if (data[index - 1] > data[index]) {
        fprintf(stderr, "Error: Array not properly sorted (final)\n");
        fprintf(stderr, "%d (@%zu) should be less than %d (@%zu)\n", data[index - 1], index - 1, data[index], index);
        exit(1);
      }

    printf("Done in %fs\n", end - start);
  }

  MPI_Finalize();
  return 0;
}
