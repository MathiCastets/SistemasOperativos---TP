#ifndef COLAS_ESTADO_H_
#define COLAS_ESTADO_H_

#include <pthread.h>
#include <commons/collections/list.h>
#include <commons/log.h>
#include <semaphore.h>

#include "pcb.h"
#include "config_kernel.h"

extern t_list* cola_new;
extern t_list* cola_ready;
extern t_list* cola_exec;
extern t_list* cola_exit;
extern t_list* cola_block;
extern t_list* cola_susp_block;
extern t_list* cola_susp_ready;

extern t_list* colas_de_estado; //lista donde guardaremos todas nuestras colas

extern t_list** colas_cmn;
extern int num_colas_cmn;



extern pthread_mutex_t mutex_colas;
extern pthread_mutex_t pids;

extern t_log* logger;

extern sem_t sem_procesos_new;
extern sem_t sem_procesos_ready;
extern sem_t sem_revisar_desuspension;


extern int contador_pid;

void colas_inicializar();
void colas_destruir();
void colas_cmn_inicializar(int n);
void colas_cmn_destruir();
t_pcb *find_by_pid(t_list *list, int pid);
t_pcb *find_by_pid_en_colas(int pid);

void cambiar_estado(t_pcb* pcb, estado_proceso nuevo_estado, bool verificar_preemption);
void cambiar_estado_al_principio(t_pcb* pcb, estado_proceso nuevo_estado, bool verificar_preemption);
void sin_mutex_cambiar_estado(t_pcb* pcb, estado_proceso nuevo_estado, bool verificar_preemption);
void reubicar_pcb_ready_por_prioridad(t_pcb* pcb, int prioridad_anterior, bool verificar_preemption);


void loggear_colas_ready();

#endif
