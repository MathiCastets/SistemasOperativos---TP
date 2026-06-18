#include "../include/memory_storage.h"

static bool memory_storage_rango_valido_impl(t_memory_storage* self, int offset, int tam){
    if(self == NULL) return false;
    if(self->bytes == NULL) return false;
    if(offset < 0 || tam < 0 || offset + tam > self->tam) return false;

    return true;
}

//Dado un memory storage, un offset, un tamaño y una direccion donde ponerlo. lee en ese memory storage la direccion dada y la guarda en target
static bool memory_storage_leer_impl(t_memory_storage* self, int offset, int tam, void** target){
    if(self == NULL) return false;
    if(target == NULL) return false;
    if(!self->rango_valido(self, offset, tam)) return false;

    void* buffer = malloc(tam);
    if(buffer == NULL) return false;

    pthread_mutex_lock(&self->mutex);
    memcpy(buffer, (char*) self->bytes + offset, tam); // Casteamos para hacer aritmetica de punteros por byte
    pthread_mutex_unlock(&self->mutex);

    *target = buffer;

    return true;
}

//Dada una direccion por offset, escribe ahi el contenido de la variable source con tamaño tam
static bool memory_storage_escribir_impl(t_memory_storage* self, int offset, void* source, int tam){
    if(self == NULL) return false;
    if(source == NULL) return false;
    if(!self->rango_valido(self, offset, tam)) return false;

    pthread_mutex_lock(&self->mutex);
    memcpy((char*) self->bytes + offset, source, tam);
    pthread_mutex_unlock(&self->mutex);

    return true;
}

//Borra todos los datos del memory_storage
static void memory_storage_destruir_impl(t_memory_storage* self){
    if(self == NULL) return;

    pthread_mutex_destroy(&self->mutex);
    free(self->bytes);
    free(self);
}

t_memory_storage* crear_memory_storage(int tam){
    if(tam <= 0) return NULL;

    t_memory_storage* storage = malloc(sizeof(t_memory_storage));
    if(storage == NULL) return NULL;

    storage->bytes = malloc(tam);
    if(storage->bytes == NULL){
        free(storage);
        return NULL;
    }

    memset(storage->bytes, 0, tam);
    storage->tam = tam;
    pthread_mutex_init(&storage->mutex, NULL);

    storage->leer = memory_storage_leer_impl;
    storage->escribir = memory_storage_escribir_impl;
    storage->rango_valido = memory_storage_rango_valido_impl;
    storage->destruir = memory_storage_destruir_impl;

    return storage;
}