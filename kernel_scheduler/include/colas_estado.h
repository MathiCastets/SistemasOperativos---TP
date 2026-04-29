#ifndef COLAS_ESTADO_H_
#define COLAS_ESTADO_H_

#include <pthread.h>
#include <commons/collections/list.h>
#include <commons/log.h>
#include <semaphore.h>

#include "pcb.h"

extern t_list* cola_new;
extern t_list* cola_ready;
extern t_list* cola_exec;
extern t_list* cola_exit;
extern t_list* cola_block;
extern t_list* cola_susp_block;
extern t_list* cola_susp_ready;

extern t_list* cpus_libres;

extern pthread_mutex_t mutex_colas;

extern t_log* logger;

extern sem_t sem_procesos_new;
extern sem_t sem_procesos_ready;

extern sem_t sem_cpus_libres;

extern int socket_kernel_memory;


void colas_inicializar();
void colas_destruir();

void cpus_inicializar();

void cambiar_estado(t_pcb* pcb, estado_proceso nuevo_estado);

#endif
