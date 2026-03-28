// Modified version of https://github.com/kevinsuo/CS4522/blob/main/quicksort.c
#include <stdio.h>
#include <stdlib.h>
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

int main(void) {
  int data[ARRAY_LEN];
  char str[100];

  // read the unsorted array
  int count = 0;
  FILE *fp = fopen("data.txt", "r");
  while (fscanf(fp, "%s", str) != EOF) {
    data[count] = atoi(str);
    count++;
  }

  fclose(fp);

  // quick sort the array
  clock_t begin, end;
  begin = clock();
  quickSort(data, 0, count - 1);
  end = clock();

  for (size_t index = 1; index < ARRAY_LEN; index++) {
    if (data[index - 1] > data[index]) {
      fprintf(stderr, "Error: Array not properly sorted");
      exit(1);
    }
  }

  const double elapsed_time = (double)(end - begin) / CLOCKS_PER_SEC;
  printf("Elapsed Time: %fs\n", elapsed_time);
  return 0;
}
