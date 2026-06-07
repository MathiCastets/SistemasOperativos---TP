#ifndef MAIN_H_
#define MAIN_H_

#include <utils/hello.h>
#include <utils/sockets.h>

#include "config_cpu.h"
#include "ciclo_instruccion.h"

#include <pthread.h>
#include <commons/collections/list.h>

typedef struct{
    uint32_t id;
    uint32_t base_fisica;
    uint32_t limite_fisico;
    uint32_t socket_fd;
} t_info_stick;

extern t_list* lista_memory_sticks;
extern pthread_mutex_t mutex_lista_sticks;

void* monitorear_sticks(void* arg);

#endif