#include "../include/gestion_memoria.h"

// Al ponerle 'static', la variable se vuelve PRIVADA de este archivo.
// Nadie desde afuera puede tocar la lista directamente.
static t_list* lista_memory_sticks = NULL;
static int contador_id_memory_stick = 0; // Contador para asignar IDs únicos a cada memory stick

pthread_mutex_t mutex_lista_memory_sticks;
pthread_mutex_t mutex_contador_id;

static int id_buscado;
static bool _memory_stick_tiene_id(void* ms) {
    return ((t_memory_stick*)ms)->id_stick == id_buscado;
}

void inicializar_lista_memory_stick() {
    lista_memory_sticks = list_create();
    
    pthread_mutex_init(&mutex_lista_memory_sticks, NULL);
    pthread_mutex_init(&mutex_contador_id, NULL);
    
    log_info(logger, "Lista de memory sticks inicializada");
}

void agregar_memory_stick_a_lista(t_memory_stick* nuevo_memory_stick) {
    pthread_mutex_lock(&mutex_lista_memory_sticks);
    list_add(lista_memory_sticks, nuevo_memory_stick);
    log_info(logger, "Memory Stick de %d bytes con ID %d agregado a la lista", nuevo_memory_stick->tamanio, nuevo_memory_stick->id_stick);
    pthread_mutex_unlock(&mutex_lista_memory_sticks);
    log_info(logger, "Tamaño actual de la memoria real: %d bytes", obtener_MEMORIA_REAL_TOTAL());
}

void eliminar_memory_stick_de_lista(int id_stick) {
    pthread_mutex_lock(&mutex_lista_memory_sticks);
    id_buscado = id_stick;
    t_memory_stick* memory_stick = list_remove_by_condition(lista_memory_sticks, _memory_stick_tiene_id);
    pthread_mutex_unlock(&mutex_lista_memory_sticks);

    if (memory_stick != NULL) {
        free(memory_stick);
        log_info(logger, "## Memory Stick con ID %d eliminada de la lista", id_stick);
        log_info(logger, "Tamaño actual de la memoria real: %d bytes", obtener_MEMORIA_REAL_TOTAL());
    }
}

t_memory_stick* crear_memory_stick(int tamanio) {
    t_memory_stick* nuevo_memory_stick = malloc(sizeof(t_memory_stick));
    nuevo_memory_stick->id_stick = obtener_nuevo_id_memory_stick();
    nuevo_memory_stick->tamanio = tamanio;
    return nuevo_memory_stick;
}

int obtener_nuevo_id_memory_stick() {
    int id;
    pthread_mutex_lock(&mutex_contador_id);
    id = contador_id_memory_stick;
    contador_id_memory_stick++; // Se incrementa para la próxima llamada
    pthread_mutex_unlock(&mutex_contador_id);
    return id;
}

uint32_t obtener_MEMORIA_REAL_TOTAL() {
    uint32_t total = 0;
    pthread_mutex_lock(&mutex_lista_memory_sticks);
    for(int i = 0; i < list_size(lista_memory_sticks); i++) {
        t_memory_stick* ms = list_get(lista_memory_sticks, i);
        total += ms->tamanio;
    }
    pthread_mutex_unlock(&mutex_lista_memory_sticks);
    return total;
}

char* leer_memoria_en_stick(int dir_fisica, int tamanio_a_leer) {

    return strdup("DATO_MOCK");
}

char* escribir_memoria_en_stick(int dir_fisica, char* dato_a_guardar) {

    return strdup("OK_MOCK");
}