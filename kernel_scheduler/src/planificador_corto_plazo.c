#include "../include/planificador_corto_plazo.h"

void *planificador_corto_plazo(void *args){

    args_planificador_corto_plazo *contexto = (args_planificador_corto_plazo*) args;

    switch (obtener_algoritmo_planificacion()) {

    case ALGORITMO_FIFO:
        while (1) {
            sem_wait(&sem_procesos_ready);

            pthread_mutex_lock(&mutex_colas);
            t_pcb* pcb = list_remove(cola_ready, 0);
            pthread_mutex_unlock(&mutex_colas);

            log_info(contexto->logger, "(%d) Llego el proceso a la cola de listos", pcb->pid);

            if (!pcb->ya_esta_inicializado) {
                //send_init_proc(socket_kernel_memory, pcb->pid, pcb->path) // TODO: KM
                int resultado_segmento = 1;
                //recv_proceso_creado(socket_kernel_memory, &resultado_segmento) // TODO: KM
                if (resultado_segmento == RESULTADO_EXITOSO) {
                    pcb->ya_esta_inicializado = true;
                } else {
                    log_info(contexto->logger, "## Inicio compactacion");
                    //recv_fin_compactacion_kernel_memory(); // TODO: KM
                    log_info(contexto->logger, "## Fin compactacion");
                    //list_add_all(cola_ready, procesos_desalojados_por_compactacion);
                    continue;
                }
            }

            sem_wait(&sem_cpus_libres);
            int socket_cpu = (intptr_t) list_remove(cpus_libres, 0);
            cambiar_estado(pcb, EXEC);
            //send_executar_proceso_en_cpu(socket_cpu, pcb->pid) // TODO: CPU

            op_code codp;
            recv(socket_cpu, &codp, sizeof(op_code), 0);
            resolver_syscall(codp, pcb, socket_cpu, contexto->logger);
        }
        break;

    case ALGORITMO_RR:
        while (1) {
            sem_wait(&sem_procesos_ready);

            pthread_mutex_lock(&mutex_colas);
            t_pcb* pcb = list_remove(cola_ready, 0);
            pthread_mutex_unlock(&mutex_colas);

            log_info(contexto->logger, "(%d) [RR] Llego el proceso a la cola de listos", pcb->pid);

            if (!pcb->ya_esta_inicializado) {
                //send_init_proc(socket_kernel_memory, pcb->pid, pcb->path) // TODO: KM
                int resultado_segmento = 1;
                if (resultado_segmento == RESULTADO_EXITOSO) {
                    pcb->ya_esta_inicializado = true;
                } else {
                    log_info(contexto->logger, "## Inicio compactacion");
                    log_info(contexto->logger, "## Fin compactacion");
                    continue;
                }
            }

            sem_wait(&sem_cpus_libres);
            int socket_cpu = (intptr_t) list_remove(cpus_libres, 0);
            cambiar_estado(pcb, EXEC);
            //send_executar_proceso_en_cpu(socket_cpu, pcb->pid) // TODO: CPU

            t_args_quantum* qa = malloc(sizeof(t_args_quantum));
            qa->pid    = pcb->pid;
            qa->cpu_fd = socket_cpu;
            pthread_t tid_quantum;
            pthread_create(&tid_quantum, NULL, thread_quantum, qa);
            pthread_detach(tid_quantum);

            op_code codp;
            recv(socket_cpu, &codp, sizeof(op_code), 0);

            if (codp == INTERRUPCION) {
                log_info(logger, "## (%d) - Desalojado por fin de quantum", pcb->pid);
                cambiar_estado(pcb, READY);
                sem_post(&sem_procesos_ready);
                list_add(cpus_libres, (void*)(intptr_t)socket_cpu);
                sem_post(&sem_cpus_libres);
            } else {
                resolver_syscall(codp, pcb, socket_cpu, contexto->logger);
            }
        }
        break;

    case ALGORITMO_CMN:
        break;

    default:
        log_error(contexto->logger, "Algoritmo de planificacion no reconocido");
        break;
    }

    return NULL;
}


void* thread_quantum(void* args) {
    t_args_quantum* qa = (t_args_quantum*) args;
    int pid    = qa->pid;
    int cpu_fd = qa->cpu_fd;
    free(qa);

    usleep(obtener_rr_quantum() * 1000);

    pthread_mutex_lock(&mutex_colas);
    bool sigue_en_exec = (find_by_pid(cola_exec, pid) != NULL);
    pthread_mutex_unlock(&mutex_colas);

    if (sigue_en_exec) {
        log_info(logger, "## (%d) - Desalojado por fin de quantum", pid);
        op_code interrupcion = INTERRUPCION;
        send(cpu_fd, &interrupcion, sizeof(op_code), 0);
    }

    return NULL;
}


void resolver_syscall(op_code codp, t_pcb *pcb, int socket_cpu, t_log *logger){
    
 switch (codp)
                {
                    case SLEEP:{
                        int tiempo_durmiendo;
                        int pid;
                       
                        //recv_sleep_cpu(socket_cpu,&pid , &tiempo_durmiendo); //TODO : Que lo implemente CPU

                        cambiar_estado(pcb,BLOCK);


                        //Controlo el tiempo que el proceso se encuentra bloqueado, dado por archivo
                        //Si lo supero se suspende el proceso
                        pthread_t tid_proceso;
                        pthread_create(&tid_proceso, NULL, contador_de_tiempo_en_block, (void*)(intptr_t)pcb->pid); 
                        pthread_detach(tid_proceso);            


                        pthread_mutex_lock(&mutex_io_sleep);

                        send_sleep(socket_io_sleep,pcb->pid,tiempo_durmiendo); // le mando a la io lo qque tiene que hacer
                        //send_sleep(socket_io_sleep,pcb->pid,500);

                        pthread_mutex_unlock(&mutex_io_sleep);

                        list_add(cpus_libres, (void*)(intptr_t)socket_cpu);
                        sem_post(&sem_cpus_libres);

                        //El recv de fin_io esta en el serverEscucha.c

                        break;
                    }
               
                    case STDIN:{
                        int pid;
                        int tamanio_a_leer;
                        int direccion_logica;

                        recv_stdin_o_stdout_cpu(socket_cpu,&pid,&tamanio_a_leer, &direccion_logica); //TODO : recibo de la cpu los registros actualizados y el tamaño a leer en memoria y la direccion logica donde debo guardar ese dato

                        pcb->direccion_logica = direccion_logica;

                        cambiar_estado(pcb,BLOCK);

                        pthread_t tid_proceso;
                    
                        pthread_create(&tid_proceso, NULL, contador_de_tiempo_en_block, (void*)(intptr_t)pcb->pid); 
                        pthread_detach(tid_proceso);   

                    
                        pthread_mutex_lock(&mutex_io_stdin);

                        send_stdin(socket_io_stdin,pcb->pid,tamanio_a_leer);
                        //send_stdin(socket_io_stdin,pcb->pid,sizeof(char)*4);
                        
                        pthread_mutex_unlock(&mutex_io_stdin);

                        list_add(cpus_libres, (void*)(intptr_t)socket_cpu);
                        sem_post(&sem_cpus_libres);

                        //EL recv del mensaje de la io esta en el serverEscucha.c
                        //El recv de fin_io esta en el serverEscucha.c

                        break;

                    }
                
                    case STDOUT:{
                        int pid;
                        int tamanio_a_leer;
                        int direccion_logica;

                        recv_stdin_o_stdout_cpu(socket_cpu,&pid, &tamanio_a_leer, &direccion_logica); //TODO : recibo de la cpu los registros a actualizar, el tamanio a leer y la direccion logica donde esta el dato a buscar en memoria

                        pcb->direccion_logica = direccion_logica;

                        cambiar_estado(pcb,BLOCK);

                        pthread_t tid_proceso;
                    
                        pthread_create(&tid_proceso, NULL, contador_de_tiempo_en_block, (void*)(intptr_t)pcb->pid); 
                        pthread_detach(tid_proceso);   


                        char * datos_de_memoria = pedir_datos(socket_kernel_memory,pcb->pid,direccion_logica, tamanio_a_leer);

                        pthread_mutex_lock(&mutex_io_stdout);

                        send_stdout(socket_io_stdout,pcb->pid,datos_de_memoria);
                       // send_stdout(socket_io_stdout,pcb->pid,"datos_de_memoria");

                        pthread_mutex_unlock(&mutex_io_stdout);

                        free(datos_de_memoria);

                        list_add(cpus_libres, (void*)(intptr_t)socket_cpu);
                        sem_post(&sem_cpus_libres);

                        break;

                        //El recv de fin_io esta en el serverEscucha.c
                    }
                   
                    case EXIT_PROC:{

                        int pid;

                        //recv_exit_cpu(socket_cpu, &pid); TODO Por lado del cpu

                        cambiar_estado(pcb,EXIT);

                        //send_liberar_estructuras(socket_kernel_memory, pcb->pid); TODO Por lado de memoria

                        list_add(cpus_libres, (void*)(intptr_t)socket_cpu);

                        sem_post(&sem_cpus_libres);

                        pcb_destruir(pcb);


                        break;
                    }
                  
                    case MUTEX_CREATE:{
                        
                        int pid;
                        char*nombre_mutex;
                        //char*nombre_mutex = strdup("mutex-1");
                        t_mutex_scheduler* mutex;

                        //recv_mutex_create_cpu(socket_cpu, &pid, &nombre_mutex); TODO, por lado de cpu


                        pthread_mutex_lock(&mutexs_mutex_scheduler);
                        mutex = buscar_mutex(mutexs_scheduler, nombre_mutex);

                        if(mutex != NULL){
                            log_info(logger,"##El mutex con nombre %s ya se encuentra creado",nombre_mutex);
                            pthread_mutex_unlock(&mutexs_mutex_scheduler);

                        }else{                            
                            mutex = crear_mutex(nombre_mutex);                            
                            list_add(mutexs_scheduler,mutex);
                            pthread_mutex_unlock(&mutexs_mutex_scheduler);

                            log_info(logger,"##Se creo el mutex con el nombre %s",nombre_mutex);
                        }

                        free(nombre_mutex);

                        cambiar_estado(pcb,READY);
                        sem_post(&sem_procesos_ready);

                        list_add(cpus_libres, (void*)(intptr_t)socket_cpu);
                        sem_post(&sem_cpus_libres);

                        break;
                    }

                    case MUTEX_LOCK:{

                        int pid;
                        char*nombre_mutex;
                        t_mutex_scheduler* mutex;

                        //recv_mutex_lock_cpu(socket_cpu, &pid, &nombre_mutex); TODO, por lado del cpu


                        pthread_mutex_lock(&mutexs_mutex_scheduler);
                        mutex = buscar_mutex(mutexs_scheduler, nombre_mutex);

                        if(mutex == NULL){
                            log_info(logger,"##El mutex con nombre %s no se encuentra creado",nombre_mutex);
                            pthread_mutex_unlock(&mutexs_mutex_scheduler);

                        }else{

                            if(mutex->pid_duenio_del_mutex == -1){
                                mutex->pid_duenio_del_mutex = pcb->pid;
                                log_info(logger," ## (%d) Toma el Mutex %s",pcb->pid,mutex->nombre_mutex);
                                pthread_mutex_unlock(&mutexs_mutex_scheduler);

                                cambiar_estado(pcb,READY);
                                sem_post(&sem_procesos_ready);

                            }else{
                                
                                log_info(logger,"## El mutex se encuentra tomado por el proceso de pid (%d)",mutex->pid_duenio_del_mutex);

                                list_add(mutex->cola_de_procesos_bloqueados,pcb);
                                pthread_mutex_unlock(&mutexs_mutex_scheduler);

                                cambiar_estado(pcb, BLOCK);


                                pthread_t tid_proceso;
                    
                                pthread_create(&tid_proceso, NULL, contador_de_tiempo_en_block, (void*)(intptr_t)pcb->pid); 
                                pthread_detach(tid_proceso);   
                            }


                        }   

                        list_add(cpus_libres, (void*)(intptr_t)socket_cpu);

                        sem_post(&sem_cpus_libres);

                        free(nombre_mutex);

                        break;                         

                    }

                    case MUTEX_UNLOCK:{
                        
                        int pid;
                        char*nombre_mutex;
                        t_mutex_scheduler* mutex;

                        //recv_mutex_unlock_cpu(socket_cpu, &pid, &nombre_mutex); TODO


                        pthread_mutex_lock(&mutexs_mutex_scheduler);
                        mutex = buscar_mutex(mutexs_scheduler, nombre_mutex);

                          if(mutex == NULL){
                            log_info(logger,"##El mutex con nombre %s no se encuentra creado",nombre_mutex);
                            pthread_mutex_unlock(&mutexs_mutex_scheduler);

                          }else{

                            if(mutex->pid_duenio_del_mutex == pcb->pid){
                                
                                if(!list_is_empty (mutex->cola_de_procesos_bloqueados)){

                                    t_pcb *pcb_a_despertar = list_remove(mutex->cola_de_procesos_bloqueados,0);
                                    mutex->pid_duenio_del_mutex = pcb_a_despertar->pid;
                           

                                    if(pcb_a_despertar->estado == BLOCK){
                                        cambiar_estado(pcb_a_despertar,READY);
                                    }else{
                                        cambiar_estado(pcb_a_despertar,SUSP_READY);
                                    }
                                    sem_post(&sem_procesos_ready);

                                }else{
                                    mutex->pid_duenio_del_mutex = -1;
                                }

                                log_info(logger," ## (%d) Libera el Mutex %s",pcb->pid,mutex->nombre_mutex);
                               

                                cambiar_estado(pcb,READY);
                                sem_post(&sem_procesos_ready);
                            }   

                          }

                        pthread_mutex_unlock(&mutexs_mutex_scheduler);

                        list_add(cpus_libres, (void*)(intptr_t)socket_cpu);
                        sem_post(&sem_cpus_libres);

                        free(nombre_mutex);

                        break;                         


                   }
                    
                    case MEM_ALLOC:{

                        int tamanio_registro;
                        int pid;

                        recv_mem_alloc_cpu(socket_cpu, &pid, &tamanio_registro);

                        int direccion_logica_nuevo_registro = solicitar_memoria(socket_kernel_memory, pid, tamanio_registro);

                        send_mem_alloqueada_cpu(socket_cpu,pid, direccion_logica_nuevo_registro);


                        cambiar_estado(pcb,READY);
                        sem_post(&sem_procesos_ready);

                        list_add(cpus_libres, (void*)(intptr_t)socket_cpu);

                        sem_post(&sem_cpus_libres);               

                        break;
                    }

                    case MEM_FREE:{

                        int direccion_logica_a_liberar;
                        int pid;

                        recv_mem_free_cpu(socket_cpu,&pid,&direccion_logica_a_liberar);

                        send_liberar_espacio_en_memoria(socket_kernel_memory, pid, direccion_logica_a_liberar);

                        //send_mem_free_realizado(socket_cpu); //TODO HABLAR CON MATHI

                        cambiar_estado(pcb,READY);
                        sem_post(&sem_procesos_ready);

                        list_add(cpus_libres, (void*)(intptr_t)socket_cpu);

                        sem_post(&sem_cpus_libres);      

                        break;
                    }

                    case INIT_PROC:{
                        int nuevo_pid;
                        char* path = strdup("hola.txt");
                        int prioridad;
                        t_pcb* nuevo_pcb;

                        //recv_new_process_cpu(socket_cpu, path, prioridad); TODO
                        log_info(logger,"##Llego un proceso con una prioridad (%d)\n", prioridad);
                        
                        
                        pthread_mutex_lock(&pids);
                        contador_pid++;
                        nuevo_pid = contador_pid;
                        pthread_mutex_unlock(&pids);

                        nuevo_pcb = pcb_crear(nuevo_pid, path, prioridad);
                    
                        pthread_mutex_lock(&mutex_colas);
                        list_add(cola_new,nuevo_pcb);
                        pthread_mutex_unlock(&mutex_colas);
                        sem_post(&sem_procesos_new);

                        cambiar_estado(pcb,READY);
                        sem_post(&sem_procesos_ready);

                        list_add(cpus_libres, (void*)(intptr_t)socket_cpu);

                        sem_post(&sem_cpus_libres);                    
                    
                        break;
                        
                    }

                default:{

                    log_info(logger,"Operacion no valida");

                    break;
                }

                }


                //Aca notifico a las cpu del desalojo

    

                //recorro las listas de cpu y aviso a cada una que tiene que desalojar, entonces manda un mensaje de fin de ejecucion por desaolojo

                //Tendria que haber una lista con los procesos desalojados de las distintas cpus 

                //recv_fin_compactacion_kernel_memory();

                log_info(contexto->logger,"## Fin compactacion");

                //list_add_all(cola_ready,procesos_desalojados_por_compactacion);

            }

        }
        break;

    case ALGORITMO_RR:
        while (1) {
            log_info(contexto->logger,"[RR] Esperando proceso en cola de ready");
            sem_wait(&sem_procesos_ready);

            pthread_mutex_lock(&mutex_colas);
            t_pcb* pcb = list_remove(cola_ready, 0);
            pthread_mutex_unlock(&mutex_colas);

            int resultado_segmento = 1;
            //recv_proceso_creado(socket_kernel_memory, &resultado_segmento) // TODO: KM

            if (resultado_segmento == RESULTADO_EXITOSO) {
                log_info(contexto->logger,"[RR] Esperando CPU libre");
                sem_wait(&sem_cpus_libres);

                int socket_cpu = (intptr_t) list_remove(cpus_libres, 0);
                cambiar_estado(pcb, EXEC);
                //send_executar_proceso_en_cpu(socket_cpu, pcb->pid) // TODO: CPU

                t_args_quantum* qa = malloc(sizeof(t_args_quantum));
                qa->pid    = pcb->pid;
                qa->cpu_fd = socket_cpu;
                pthread_t tid_quantum;
                pthread_create(&tid_quantum, NULL, thread_quantum, qa);
                pthread_detach(tid_quantum);

                op_code codp;
                recv(socket_cpu, &codp, sizeof(op_code), 0);

                if (codp == INTERRUPCION) {
                    log_info(logger, "## (%d) - Desalojado por fin de quantum", pcb->pid);
                    cambiar_estado(pcb, READY);
                    sem_post(&sem_procesos_ready);
                    list_add(cpus_libres, (void*)(intptr_t)socket_cpu);
                    sem_post(&sem_cpus_libres);
                } else {
                    resolver_syscall(codp, pcb, socket_cpu, contexto->logger);
                }
            }

            vueltas++;
        }
        break;

    case ALGORITMO_CMN:
        break;

    default:
        log_error(contexto->logger, "Algoritmo de planificacion no reconocido");
        break;
    }

    return NULL;
}


void* thread_quantum(void* args) {
    t_args_quantum* qa = (t_args_quantum*) args;
    int pid    = qa->pid;
    int cpu_fd = qa->cpu_fd;
    free(qa);

    usleep(obtener_rr_quantum() * 1000);

    pthread_mutex_lock(&mutex_colas);
    bool sigue_en_exec = (find_by_pid(cola_exec, pid) != NULL);
    pthread_mutex_unlock(&mutex_colas);

    if (sigue_en_exec) {
        log_info(logger, "## (%d) - Desalojado por fin de quantum", pid);
        op_code interrupcion = INTERRUPCION;
        send(cpu_fd, &interrupcion, sizeof(op_code), 0);
    }

    return NULL;
}

void *contador_de_tiempo_en_block(void* args){
    
    int pid = (intptr_t) args;

    usleep(obtener_suspension_timeout()*1000);

    t_pcb *pcb = find_by_pid(cola_block,pid);

    pthread_mutex_lock(&mutex_colas);    
    if(pcb != NULL){
        sin_mutex_cambiar_estado(pcb,SUSP_BLOCK); 

        //send_suspender_proceso(socket_kernel_memory,pcb->pid);

        //sem_post(&sem_procesos_susp_block);
    }
    pthread_mutex_unlock(&mutex_colas);  

    return NULL;

}