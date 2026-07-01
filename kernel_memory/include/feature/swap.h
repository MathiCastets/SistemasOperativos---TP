#ifndef SWAP_H_
#define SWAP_H_

#include <stdlib.h>
#include <string.h>
#include <commons/collections/list.h>
#include <commons/bitarray.h>
#include <pthread.h>
#include "../../utils/src/utils/protocolos.h"
#include "../procesos.h" 
#include <stdbool.h>

typedef struct {
    uint32_t pid;
    uint32_t id_segmento;
    int tamanio_segmento;
    t_list* bloques_swap; // lista con los indices de los bloques ocupados (0 a n)
} t_asignacion_swap;

extern int socket_swap;
extern t_bitarray* bitarray_swap;
extern char* bitarray_data_swap;
extern t_list* asignaciones_swap;
extern int swap_total_size;
extern int swap_block_size;
extern pthread_mutex_t mutex_swap;

void inicializar_administracion_swap(int total_size, int block_size);
bool suspender_proceso_swap(int pid);
int recuperar_proceso_swap(int pid);
void liberar_swap_proceso(int pid);

#endif