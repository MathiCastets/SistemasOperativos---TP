#include "../include/planificador_largo_plazo.h"

void *planificador_largo_plazo(void *args){

    args_planificador_largo_plazo *contexto = (args_planificador_largo_plazo*) args;

    pthread_t tid_atencion_blue_screen;
    pthread_create(&tid_atencion_blue_screen, NULL, atencion_blue_screen, args); 
    pthread_detach(tid_atencion_blue_screen); 


    while(1){

        log_info(contexto->logger, "Proceso esperando a entrar en la cola de new en largo plazo");

        /*El semaforo empieza en cero, cuando el sv escucha recibe un nuevo proceso, 
        crea el pcb y hace un post
        */
        sem_wait(&sem_procesos_new); //si el sem == 0, hace wait. Sino decrementa y ejecuta
      
        if(kernel_apagado) break; 

        pthread_mutex_lock(&mutex_colas); //Bloqueo para que ningun otro hilo puede modificarlo
        t_pcb* pcb= list_remove(cola_new,0);
        pthread_mutex_unlock(&mutex_colas); //Desbloqueo para que otro hilo lo pueda usar

        cambiar_estado(pcb,READY);
        
        log_info(contexto->logger, "(%d) Proceso entrando a la cola de ready desde largo plazo a corto plazo",pcb->pid);

        sem_post(&sem_procesos_ready);
        
    }

    log_warning(contexto->logger, "Planificador de largo plazo finalizado");
    return NULL;

}

void *atencion_blue_screen(void *args){
    args_planificador_largo_plazo *contexto = (args_planificador_largo_plazo*) args;

    while(1) {
        op_code codp = obtener_op_code(socket_kernel_memory);

        if (codp == BLUE_SCREEN) {
            void *payload = obtener_payload(socket_kernel_memory);
            if(payload != NULL) destruir_payload(payload);

            log_warning(contexto->logger,"Blue screen, el kernel_scheduler va a finalizar su ejecuccion");

            kernel_apagado = true;

            pthread_mutex_lock(&mutex_cpus);
            while(!list_is_empty(cpus_usadas)){
                t_cpu_usadas* info = list_remove(cpus_usadas, 0);
                close(info->socket);
                free(info);
            }
            pthread_mutex_unlock(&mutex_cpus);

            close(socket_servidor);

            finalizar_procesos();

            sem_post(&sem_procesos_new);
            sem_post(&sem_procesos_ready);
            sem_post(&sem_cpus_libres);
            sem_post(&sem_revisar_desuspension);

            recv_liberar_todas_las_estructuras(socket_kernel_memory);

            log_info(contexto->logger, "## Sistema apagado");

            exit(0);
        } else if (codp == NUEVA_MEMORIA_DISPONIBLE) {
            int memoria_nueva;
            int memoria_total;
            recv_nueva_memoria_disponible(socket_kernel_memory, &memoria_nueva, &memoria_total);
            log_info(contexto->logger, "Nueva memoria conectada. Nueva: %d, Total: %d", memoria_nueva, memoria_total);
        } else if (codp == -1) {
            log_error(contexto->logger, "Desconexion de Kernel Memory");
            exit(1);
        }
    }
    return NULL;
}


void finalizar_procesos(){

    pthread_mutex_lock(&mutex_cpus);
    while(!list_is_empty(cpus_usadas)){
        t_cpu_usadas* info = list_remove(cpus_usadas, 0);
        send_desalojo_cpu(info->socket, info->pid); 
        send_liberar_estructuras(socket_kernel_memory, info->pid);
        free(info);
    }
    pthread_mutex_unlock(&mutex_cpus);
 
   
    vaciar_y_finalizar_cola(cola_new);
    vaciar_y_finalizar_cola(cola_ready);
    vaciar_y_finalizar_cola(cola_block);
    vaciar_y_finalizar_cola(cola_susp_ready);
    vaciar_y_finalizar_cola(cola_susp_block);

    send_liberar_todas_las_estructuras(socket_kernel_memory);
   
}

void vaciar_y_finalizar_cola(t_list* cola){
    pthread_mutex_lock(&mutex_colas);
    while(!list_is_empty(cola)) {
        t_pcb* pcb = list_remove(cola, 0);

        if(pcb->ya_esta_inicializado) {
            send_liberar_estructuras(socket_kernel_memory, pcb->pid);
        }

        sin_mutex_cambiar_estado(pcb, EXIT);

        log_info(logger, "## (%d) finalizó su ejecución con motivo de BSOD", pcb->pid);
    }
    pthread_mutex_unlock(&mutex_colas);
}
