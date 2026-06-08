#include "../include/iniciar_modulos.h"

t_list* cpus_libres;
sem_t sem_cpus_libres;

t_list* cpus_usadas;
sem_t sem_cpus_usadas;

pthread_mutex_t mutex_cpus;

pthread_mutex_t mutex_io_sleep;
pthread_mutex_t mutex_io_stdin;
pthread_mutex_t mutex_io_stdout;
pthread_mutex_t mutex_km_req;

int socket_kernel_memory; //a borrar luego
int socket_km_req;
int socket_km_push;
int socket_io_sleep;
int socket_io_stdin;
int socket_io_stdout;
int socket_servidor;

bool kernel_apagado = false;

void cpus_inicializar(){
    cpus_libres = list_create();
    cpus_usadas = list_create();


    pthread_mutex_init(&mutex_cpus, NULL);

    sem_init(&sem_cpus_libres,0,0);
}

void iniciar_ios(){

    pthread_mutex_init(&mutex_io_sleep, NULL);
    pthread_mutex_init(&mutex_io_stdin, NULL);
    pthread_mutex_init(&mutex_io_stdout, NULL);
    pthread_mutex_init(&mutex_km_req, NULL);
}