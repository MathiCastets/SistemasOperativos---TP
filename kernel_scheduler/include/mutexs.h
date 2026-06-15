#ifndef MUTEXS_
#define MUTEXS_

#include <semaphore.h>
#include <pthread.h>
#include <commons/collections/list.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "pcb.h"

extern t_list* mutexs_scheduler;
extern pthread_mutex_t mutexs_mutex_scheduler;


typedef struct t_mutex_scheduler{
    
    char *nombre_mutex;
    int pid_duenio_del_mutex;
    t_list* cola_de_procesos_bloqueados;

    void (*agregar_bloqueado)(struct t_mutex_scheduler* self, t_pcb* pcb);
    t_pcb* (*remover_siguiente_bloqueado)(struct t_mutex_scheduler* self);
    t_pcb* (*obtener_bloqueado_mas_prioritario)(struct t_mutex_scheduler* self);
    int(*calcular_prioridad_donada)(struct t_mutex_scheduler* self, int pid_duenio, int prioridad_actual);

}t_mutex_scheduler;

void mutexs_iniciar();
t_mutex_scheduler *buscar_mutex(t_list *list, char* nombre);
t_mutex_scheduler* crear_mutex(char *nombre);

int mutex_calcular_prioridad_heredada(t_list* mutexs, int pid_duenio, int prioridad_base);



#endif