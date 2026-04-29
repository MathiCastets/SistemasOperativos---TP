#include "../include/planificador_corto_plazo.h"

void *planificador_corto_plazo(void *args){
    
    args_planificador_corto_plazo *contexto = (args_planificador_corto_plazo*) args;

    log_info(contexto->logger,"GOla desde corto plazo");

    char* planificador = obtener_algoritmo_planificacion();

    if(strcmp(planificador,"FIFO") == 0){
        while (1)
        {
            log_info(contexto->logger,"Esperando para entrar a la cola de ready");
            sem_wait(&sem_procesos_ready);

            
            log_info(contexto->logger,"Entrando a la cola listos");
            pthread_mutex_lock(&mutex_colas); 
            t_pcb* pcb= list_remove(cola_ready,0);
            pthread_mutex_unlock(&mutex_colas);

            
            log_info(contexto->logger,"(%d) llego el proceso",pcb->pid);

            //send_init_proc(socket_kernel_memory,pcb)  //TODO: le mandamos el pcb a la memoria y que se encargue de guardar el contexto en memoria

            int resultado_segmento;

            //recv_proceso_creado(socket_kernel_memory,&pcb,&resultado_segmento) TODO: recibimos en el pcb cargado la direccion de memoria del contexto ya cargado


            /*
            if(resultado_segmento == RESULTADO_EXITOSO){
                
                log_info(contexto->logger,"Esperando un cpu libre");

                sem_wait(&sem_cpus_libres);

                int socket_cpu = (intptr_t) list_remove(cpus_libres,0);

                cambiar_estado(pcb,EXEC);
                
               // send_executar_proceso_en_cpu(socket_cpu, pcb) TODO: mandamos el pcb con sus estructuras ya cargadas en memoria
                
                log_info(contexto->logger, "Proceso enviado a ejecutar en la cpu");


                op_code codp;

                //recv(socket_cpu, &codp, sizeof(op_code),0);

                switch (codp)
                {
                case SLEEP:
                    
                    send_sleep

                    break;
                
                case STDIN:{

                }

                case STDOUT:{

                }

                case DESALOJO:{

                }

                default:
                    break;
                }

               // recv_fin_execucion_en_cpu(socket_cpu, pcb);

                cambiar_estado(pcb,BLOCK);

            }else{
                log_info(contexto->logger,"## Inicio compactacion")

                //Aca notifico a las cpu del desalojo
                
                //Tendria que haber una lista con los procesos desalojados de las distintas cpus 

                recv_fin_compactacion_kernel_memory()

                log_info(contexto->logger,"## Fin compactacion")

                list_add_all(cola_ready,procesos_desalojados_por_compactacion);

            }



           */



        }
        


    }else if (strcmp(planificador,"RR") == 0){

    }else if(strcmp(planificador,"CMN") == 0){

    }else{
        log_error(contexto->logger,"Planificacion no reconocida");
    }

}   