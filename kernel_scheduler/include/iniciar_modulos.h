#ifndef INICIAR_MODULOS
#define INICIAR_MODULOS

#include <semaphore.h>
#include <commons/collections/list.h>
#include <pthread.h>
#include <stdint.h>

extern pthread_mutex_t mutex_cpus;

extern t_list* cpus_libres;
extern sem_t sem_cpus_libres;

extern t_list* cpus_usadas;

extern pthread_mutex_t mutex_io_sleep;
extern pthread_mutex_t mutex_io_stdin;
extern pthread_mutex_t mutex_io_stdout;
extern pthread_mutex_t mutex_km_req;

extern int socket_km_req;
extern int socket_km_push;
extern int socket_io_sleep;
extern int socket_io_stdin;
extern int socket_io_stdout;
extern int socket_servidor;

extern bool kernel_apagado;

typedef struct{
    int socket;
    int pid;
    uint64_t dispatch_id; // Identifica esta ejecucion concreta en CPU; evita que un quantum viejo desaloje un dispatch nuevo del mismo PID.
}t_cpu_usadas;

void cpus_inicializar();
void iniciar_ios();


#endif