#ifndef PROCESOS_H_
#define PROCESOS_H_

#include <stdlib.h>
#include <commons/log.h>
#include <commons/collections/list.h>
#include <commons/config.h>
#include <stdint.h>
#include <utils/contexto.h>
#include <string.h>
#include <pthread.h>
#include "../include/logger_kernel_memory.h"



// PROCESO
typedef struct {
    uint32_t pid;
    t_contexto contexto;                 
    char* path_instrucciones; 
} t_proceso;


void inicializar_lista_procesos();
void agregar_proceso_a_lista(t_proceso* nuevo_proceso);
t_proceso* crear_proceso(int pid, char* path_instrucciones);
t_contexto* crear_contexto(int pid);
char* obtener_siguiente_instruccion(uint32_t pid, uint32_t pc);




#endif
