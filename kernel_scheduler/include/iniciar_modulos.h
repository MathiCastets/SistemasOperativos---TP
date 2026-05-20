#ifndef INICIAR_MODULOS
#define INICIAR_MODULOS

#include <semaphore.h>
#include <commons/collections/list.h>
#include <pthread.h>

extern t_list* cpus_libres;
extern sem_t sem_cpus_libres;

extern pthread_mutex_t mutex_io_sleep;
extern pthread_mutex_t mutex_io_stdin;
extern pthread_mutex_t mutex_io_stdout;

extern int socket_kernel_memory;
extern int socket_io_sleep;
extern int socket_io_stdin;
extern int socket_io_stdout;



void cpus_inicializar();
void iniciar_ios();


#endif