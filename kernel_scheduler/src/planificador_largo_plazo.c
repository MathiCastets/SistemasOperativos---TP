#include "../include/planificador_largo_plazo.h"

void *planificador_largo_plazo(void *args){

    args_planificador_largo_plazo *contexto = (args_planificador_largo_plazo*) args;

    pthread_t tid_atencion_notificaciones;
    pthread_create(&tid_atencion_notificaciones, NULL, atencion_notificaciones, args); 
    pthread_detach(tid_atencion_notificaciones); 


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

void *atencion_notificaciones(void *args){
    args_planificador_largo_plazo *contexto = (args_planificador_largo_plazo*) args;

    while(!kernel_apagado){
        op_code codp = obtener_op_code(socket_km_push);

        switch (codp){
            case BLUE_SCREEN: {
                void *payload = obtener_payload(socket_km_push);
                if(payload != NULL) destruir_payload(payload);

                log_warning(contexto->logger,"Blue screen, el kernel scheduler va a finalizar su ejecución");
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

                 // confirmacion de KM: es REQ/RESP → va por socket_km_req, NO por push
                if(!recv_liberar_todas_las_estructuras(socket_km_req)){
                    log_error(contexto->logger, "Error al recibir la confirmacion del liberado de estructuras");
                }

                log_info(contexto->logger, "## Sistema apagado");
                exit(0);
            }
            case NUEVA_MEMORIA_DISPONIBLE: {
                int mem_nueva, mem_total;
                recv_nueva_memoria_disponible(socket_km_push, &mem_nueva, &mem_total);  // payload-only, reusa tal cual
                log_info(contexto->logger, "## Nueva memoria disponible: %d (total: %d)", mem_nueva, mem_total);
                sem_post(&sem_revisar_desuspension);
                break;
            }
            default:
                // -1 = KM se desconecto, u opcode inesperado
                log_warning(contexto->logger, "Listener de notificaciones termina (opcode %d)", codp);
                return NULL;
        }
    }
    return NULL;
}


void finalizar_procesos(){

    pthread_mutex_lock(&mutex_cpus);
    while(!list_is_empty(cpus_usadas)){
        t_cpu_usadas* info = list_remove(cpus_usadas, 0);
        send_desalojo_cpu(info->socket, info->pid); 
        close(info->socket);
        free(info);
    }
    pthread_mutex_unlock(&mutex_cpus);

    pthread_mutex_lock(&mutex_cpus);
    while(!list_is_empty(cpus_libres)){
        int socket_cpu = (intptr_t) list_remove(cpus_libres, 0);
        close(socket_cpu);
    }
    pthread_mutex_unlock(&mutex_cpus);
 
   
    vaciar_y_finalizar_cola(cola_new);
    vaciar_y_finalizar_cola(cola_ready);
    vaciar_y_finalizar_cola(cola_block);
    vaciar_y_finalizar_cola(cola_susp_ready);
    vaciar_y_finalizar_cola(cola_susp_block);
    vaciar_y_finalizar_cola(cola_exec);

    send_liberar_todas_las_estructuras(socket_km_req);
   
}

void vaciar_y_finalizar_cola(t_list* cola){
    pthread_mutex_lock(&mutex_colas);
    while(!list_is_empty(cola)) {
        t_pcb* pcb = list_remove(cola, 0);

        if(pcb->ya_esta_inicializado) {
            send_liberar_estructuras(socket_km_req, pcb->pid);
        }

        sin_mutex_cambiar_estado(pcb, EXIT);

        log_info(logger, "## (%d) finalizó su ejecución con motivo de BSOD", pcb->pid);
    }
    pthread_mutex_unlock(&mutex_colas);
}
