#include "bounded_buffer.h"

#include <string.h>         // strncmp()
#include <stdbool.h>        // true, false
#include <assert.h>         // assert()
#include <ctype.h>          // isprint()
#include <stddef.h>         // NULL
#include <stdio.h>          // printf(), fprintf()
#include <stdlib.h>         // [s]rand()
#include <unistd.h>         // usleep(), sleep()
#include <pthread.h>        // pthread_...

void buffer_init(buffer_t *buffer, int size) {

  // Allocate the buffer array.
  tuple_t *array = malloc(size*sizeof(tuple_t));

  if (array == NULL) {
    perror("Could not allocate buffer array");
    exit(EXIT_FAILURE);
 }

  // Initialize the binary mutex semaphore.
  buffer->mutex = psem_init(1);

  buffer->array = array;
  buffer->size = size;
  buffer->in = 0;
  buffer->out = 0;
  buffer->data = psem_init(0);    /* number of items in buffer (consumers wait) */
  buffer->empty = psem_init(size); /* number of free slots (producers wait) */
}

void buffer_destroy(buffer_t *buffer) {

  // Dealloacte the array.
  free(buffer->array);
  buffer->array = NULL;

  // Deallocate the mutex semaphore.
  psem_destroy(buffer->mutex);
  buffer->mutex = NULL;

  psem_destroy(buffer->data);
  buffer->data = NULL;
  psem_destroy(buffer->empty);
  buffer->empty = NULL;
}

void buffer_print(buffer_t *buffer) {
  puts("");
  puts("---- Bounded Buffer ----");
  puts("");

  printf("size: %d\n", buffer -> size);
  printf("  in: %d\n", buffer -> in);
  printf(" out: %d\n", buffer -> out);
  puts("");

  int i;

  for (i = 0; i < buffer->size; i++) {
    printf("array[%d]: (%d, %d)\n", i, buffer->array[i].a, buffer->array[i].b);
  }

  puts("");
  puts("------------------------");
  puts("");
}


void buffer_put(buffer_t *buffer, int a, int b) {
  psem_wait(buffer->empty);   /* wait for a free slot */
  psem_wait(buffer->mutex);

  buffer->array[buffer->in].a = a;
  buffer->array[buffer->in].b = b;
  buffer->in = (buffer->in + 1) % buffer->size;

  psem_signal(buffer->mutex);
  psem_signal(buffer->data);  /* one more item for consumers */
}

void buffer_get(buffer_t *buffer, tuple_t *tuple) {
  psem_wait(buffer->data);    /* wait for an item */
  psem_wait(buffer->mutex);

  tuple->a = buffer->array[buffer->out].a;
  tuple->b = buffer->array[buffer->out].b;
  buffer->out = (buffer->out + 1) % buffer->size;

  psem_signal(buffer->mutex);
  psem_signal(buffer->empty); /* one more free slot */
}
