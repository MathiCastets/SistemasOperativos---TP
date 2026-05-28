#include "../include/planficador_medio_plazo.h"

void *planificador_medio_plazo(void *args){

    args_planificador_medio_plazo *contexto = (args_planificador_medio_plazo*) args;


    while (1)
    {
        // 1. Esperamos que alguien libere memoria, compacte, o agregue un MS
        sem_wait(&sem_revisar_desuspension);

        if(kernel_apagado) break;

        pthread_mutex_lock(&mutex_colas);

        // 2. Si no hay nadie esperando, volvemos a dormir
        if(list_is_empty(cola_susp_ready)) {
            pthread_mutex_unlock(&mutex_colas);
            continue;
        }

        // 3. Ordenamos según enunciado
        list_sort(cola_susp_ready, comparador_prioridad_y_tiempo);

        // 4. Copiamos la lista para poder soltar el mutex y no bloquear al sistema
        t_list* candidatos = list_duplicate(cola_susp_ready);
        
        pthread_mutex_unlock(&mutex_colas);

        t_list_iterator* cola_susp_ready_it = list_iterator_create(candidatos);
        while(list_iterator_has_next(cola_susp_ready_it)) {
            t_pcb* pcb_candidato = list_iterator_next(cola_susp_ready_it);
            
            // Hablamos con Memoria (sin tener el mutex trabado)
            // send_desuspender_proceso(socket_kernel_memory, pcb_candidato->pid);

            int resultado = 0;
            // OJO: Asumimos que esta función la crearás en utils/protocolos.c
            // recv_resultado_desuspencion(socket_kernel_memory, &resultado); 

            if(resultado == 1) { // 1 = Entró
                pthread_mutex_lock(&mutex_colas);
                
                // Chequeo de seguridad: ¿Sigue acá?
                t_pcb* check = find_by_pid(cola_susp_ready, pcb_candidato->pid);
                if (check != NULL) {
                    sin_mutex_cambiar_estado(pcb_candidato, READY);
                    sem_post(&sem_procesos_ready); // Avisamos al PCP
                }
                
                pthread_mutex_unlock(&mutex_colas);
            } 
        }
        
        list_iterator_destroy(cola_susp_ready_it);
        list_destroy(candidatos); // Destruimos la lista temporal
    }

    return NULL;
}


bool comparador_prioridad_y_tiempo(void* a, void* b){
    t_pcb* pcb1 = (t_pcb*) a;
    t_pcb* pcb2 = (t_pcb*) b;

    if(pcb1->prioridad != pcb2->prioridad){
        // Mayor prioridad primero (suponiendo que 0 es más prioritario, cambiá si es al revés)
        return pcb1->prioridad < pcb2->prioridad; 
    }else if(pcb1->prioridad == pcb2->prioridad){
        return pcb1->tiempo_en_suspension < pcb2->tiempo_en_suspension;
    }
}


void *contador_de_tiempo_en_block(void* args){
    
    int pid = (intptr_t) args;

    usleep(obtener_suspension_timeout()*1000);

    pthread_mutex_lock(&mutex_colas); 
    t_pcb *pcb = find_by_pid(cola_block,pid);   
    if(pcb != NULL){
        sin_mutex_cambiar_estado(pcb,SUSP_BLOCK); 

        //send_suspender_proceso(socket_kernel_memory,pcb->pid);
        //sem_post(&sem_procesos_susp_block);
    }
    pthread_mutex_unlock(&mutex_colas);  

    return NULL;
    
}