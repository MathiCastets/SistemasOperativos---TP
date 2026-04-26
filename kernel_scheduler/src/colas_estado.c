#include "../include/colas_estado.h"

t_list* cola_new;
t_list* cola_ready;
t_list* cola_exec;
t_list* cola_exit;
t_list* cola_block;
t_list* cola_susp_block;
t_list* cola_susp_ready;

pthread_mutex_t mutex_colas;

void colas_inicializar() {
    cola_new        = list_create();
    cola_ready      = list_create();
    cola_exec       = list_create();
    cola_exit       = list_create();
    cola_block      = list_create();
    cola_susp_block = list_create();
    cola_susp_ready = list_create();

    pthread_mutex_init(&mutex_colas, NULL);
}

void colas_destruir() {
    list_destroy(cola_new);
    list_destroy(cola_ready);
    list_destroy(cola_exec);
    list_destroy(cola_exit);
    list_destroy(cola_block);
    list_destroy(cola_susp_block);
    list_destroy(cola_susp_ready);

    pthread_mutex_destroy(&mutex_colas);
}
