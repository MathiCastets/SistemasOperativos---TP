#ifndef PROCESOS_H_
#define PROCESOS_H_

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
    t_contexto contexto;                 
    char* path_instrucciones; 
} t_proceso;



int crear_proceso(int pid, char* path_instrucciones);
t_contexto* crear_contexto(int pid);




#endif
