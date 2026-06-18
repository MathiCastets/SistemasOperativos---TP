#ifndef MEMORY_STORAGE_H_
#define MEMORY_STORAGE_H_

#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <pthread.h>

typedef struct t_memory_storage {
    void* bytes;
    int tam;
    pthread_mutex_t mutex;

    bool (*leer)(struct t_memory_storage* self, int offset, int tam, void** target);
    bool (*escribir)(struct t_memory_storage* self, int offset, void* source, int tam);
    bool (*rango_valido)(struct t_memory_storage* self, int offset, int tam);
    void (*destruir)(struct t_memory_storage* self);
} t_memory_storage;

t_memory_storage* crear_memory_storage(int tam);

#endif