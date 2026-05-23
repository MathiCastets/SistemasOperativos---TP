#ifndef PROCESO_H_
#define PROCESO_H_

#include <stdlib.h>
#include <commons/log.h>
#include <commons/collections/list.h>
#include <commons/config.h>
#include <stdint.h>
#include <utils/contexto.h>
#include <string.h>

// PROCESO
typedef struct {
    uint32_t pid;
    t_contexto pcb;                 
    char* path_instrucciones; 
} t_proceso;









t_proceso* crear_proceso(uint32_t pid, t_contexto contexto, char* path_instrucciones);





#endif
