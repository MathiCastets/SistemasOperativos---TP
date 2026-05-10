#include "../include/mutexs.h"

t_list* mutexs_scheduler;

pthread_mutex_t mutexs_mutex_scheduler;


void mutexs_iniciar(){
    mutexs_scheduler = list_create();

    pthread_mutex_init(&mutexs_mutex_scheduler, NULL);
}



t_mutex_scheduler* crear_mutex(char *nombre){

    t_mutex_scheduler* mutex = malloc(sizeof(t_mutex_scheduler));

    mutex->nombre_mutex = strdup(nombre);
    mutex->pid_duenio_del_mutex = -1;
    mutex->cola_de_procesos_bloqueados = list_create();


    return mutex;
}



t_mutex_scheduler *buscar_mutex(t_list *list, char* nombre){
    bool contain_nombre_mutex(void *ptr){
        t_mutex_scheduler *mutex_scheduler = (t_mutex_scheduler *) ptr;

        return strcmp(mutex_scheduler->nombre_mutex, nombre) == 0; 
    }

    return list_find(list, contain_nombre_mutex);

}

