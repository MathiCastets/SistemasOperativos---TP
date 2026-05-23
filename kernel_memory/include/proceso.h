#ifndef PROCESO_H_
#define PROCESO_H_

#include <stdlib.h>
#include <commons/log.h>
#include <commons/collections/list.h>
#include <commons/config.h>
#include <stdint.h>
#include <utils/contexto.h>

// PROCESO
typedef struct {
    uint32_t pid;
    t_contexto pcb;                 
    char* path_instrucciones; 
} t_proceso;





#endif
