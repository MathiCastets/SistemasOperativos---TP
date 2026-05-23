#include "../include/planificador_largo_plazo.h"


void *planificador_largo_plazo(void *args){

    args_planificador_largo_plazo *contexto = (args_planificador_largo_plazo*) args;

    //pthread_t tid_atencion_blue_screen;
    //pthread_create(&tid_atencion_blue_screen, NULL, atencion_blue_screen, args); 
    //pthread_detach(tid_atencion_blue_screen); 


    while(1){

        log_info(contexto->logger, "Proceso esperando a entrar en la cola de new en largo plazo");

        /*El semaforo empieza en cero, cuando el sv escucha recibe un nuevo proceso, 
        crea el pcb y hace un post
        */
        sem_wait(&sem_procesos_new); //si el sem == 0, hace wait. Sino decrementa y ejecuta
      

        log_warning(contexto->logger,"Esperando al mutexx libre");
        pthread_mutex_lock(&mutex_colas); //Bloqueo para que ningun otro hilo puede modificarlo
        t_pcb* pcb= list_remove(cola_new,0);
        pthread_mutex_unlock(&mutex_colas); //Desbloqueo para que otro hilo lo pueda usar

        cambiar_estado(pcb,READY);
        
        log_info(contexto->logger, "(%d) Proceso entrando a la cola de ready desde largo plazo a corto plazo",pcb->pid);

        sem_post(&sem_procesos_ready);
        
    }

}

void *atencion_blue_screen(void *args){
    args_planificador_largo_plazo *contexto = (args_planificador_largo_plazo*) args;

    int valor_fin;

    recv_blue_screen(socket_kernel_memory,&valor_fin);

    log_info(contexto->logger,"FIN DE TODO");

    finalizar_procesos();

    exit(0);

}


void finalizar_procesos(){

    pthread_mutex_lock(&mutex_cpus);
    while(!list_is_empty(cpus_usadas)){
        t_cpu_usadas* info = list_remove(cpus_usadas, 0);
        //send_desalojo_cpu(info->socket, DESALOJO_FINALIZAR); 
        send_liberar_estructuras(socket_kernel_memory, info->pid);
        free(info);
    }
    pthread_mutex_unlock(&mutex_cpus);
 
   // 2. Limpiamos todas las colas de a una (New, Ready, Block, etc.)
    vaciar_y_finalizar_cola(cola_new);
    vaciar_y_finalizar_cola(cola_ready);
    vaciar_y_finalizar_cola(cola_block);

   // 3. Un pequeño sleep para que los mensajes salgan por el socket
    usleep(500000); // 0.5 segundos
}

void vaciar_y_finalizar_cola(t_list* cola){
    pthread_mutex_lock(&mutex_colas);
    while(!list_is_empty(cola)) {
        t_pcb* pcb = list_remove(cola, 0);

        if(pcb->ya_esta_inicializado) {
            send_liberar_estructuras(socket_kernel_memory, pcb->pid);
        }

        sin_mutex_cambiar_estado(pcb, EXIT);
    }
    pthread_mutex_unlock(&mutex_colas);
}
