#include "../include/mutexs.h"

t_list* mutexs_scheduler;

pthread_mutex_t mutexs_mutex_scheduler;

//
static int mutex_calcular_prioridad_donada_impl(t_mutex_scheduler* self, int pid_duenio, int prioridad_actual){
    if (self == NULL) return prioridad_actual;
    if(self->pid_duenio_del_mutex != pid_duenio) return prioridad_actual;

    t_pcb* bloqueado = mutex_obtener_bloqueado_mas_prioritario(self);

    if(bloqueado == NULL) return prioridad_actual;

    return (bloqueado->temp_prioridad < prioridad_actual) ? bloqueado->temp_prioridad : prioridad_actual;
}


void mutexs_iniciar(){
    mutexs_scheduler = list_create();

    pthread_mutex_init(&mutexs_mutex_scheduler, NULL);
}



t_mutex_scheduler* crear_mutex(char *nombre){

    t_mutex_scheduler* mutex = malloc(sizeof(t_mutex_scheduler));

    mutex->nombre_mutex = strdup(nombre);
    mutex->pid_duenio_del_mutex = -1;
    mutex->cola_de_procesos_bloqueados = list_create();

    mutex->calcular_prioridad_donada = mutex_calcular_prioridad_donada_impl;

    return mutex;
}



t_mutex_scheduler *buscar_mutex(t_list *list, char* nombre){
    bool contain_nombre_mutex(void *ptr){
        t_mutex_scheduler *mutex_scheduler = (t_mutex_scheduler *) ptr;

        return strcmp(mutex_scheduler->nombre_mutex, nombre) == 0; 
    }

    return list_find(list, contain_nombre_mutex);

}

//Recibimos un pcb y lo agregamos en la cola de procesos bloqueados, ordenandolo por prioridad
//Por enunciado, mientras mas cercano es a 0 el valor de la prioridad, mas prioritario es
void mutex_agregar_bloqueado(t_mutex_scheduler* mutex, t_pcb* pcb){
    if(mutex == NULL || pcb == NULL) return;

    int posicion = list_size(mutex->cola_de_procesos_bloqueados);

    for(int i = 0; i < list_size(mutex->cola_de_procesos_bloqueados); i++){
        t_pcb* actual = list_get(mutex->cola_de_procesos_bloqueados,i);

        if(pcb->temp_prioridad < actual->temp_prioridad){
            posicion = i;
            break;
        }
    }
    list_add_in_index(mutex->cola_de_procesos_bloqueados, posicion, pcb);
}

//En caso de tener un elemento en la cola de procesos bloqueados, lo remueve y nos lo retorna
t_pcb* mutex_remover_siguiente_bloqueado(t_mutex_scheduler* mutex){
    if(mutex == NULL || list_is_empty(mutex->cola_de_procesos_bloqueados)) return NULL;

    return list_remove(mutex->cola_de_procesos_bloqueados, 0);
}

//Devuelve el primer bloqueado pero sin removerlo de la cola
t_pcb* mutex_obtener_bloqueado_mas_prioritario(t_mutex_scheduler* mutex){
    if(mutex == NULL || list_is_empty(mutex->cola_de_procesos_bloqueados)) return NULL;

    return list_get(mutex->cola_de_procesos_bloqueados, 0);
}

int mutex_calcular_prioridad_heredada(t_list* mutexs, int pid_duenio, int prioridad_base){
    int prioridad_resultante = prioridad_base;
    for(int i = 0; i < list_size(mutexs); i++){
        t_mutex_scheduler* mutex = list_get(mutexs,i);

        prioridad_resultante = mutex->calcular_prioridad_donada(mutex, pid_duenio,prioridad_resultante);
    }

    return prioridad_resultante;
}
