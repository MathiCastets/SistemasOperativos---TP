#include <utils/hello.h>
#include "../include/main.h"
#include "../include/serverEscucha.h"
#include <pthread.h>
#include <signal.h>

void manejar_sigint(int sig) {
    if (kernel_apagado) {
        log_error(logger, "Forzando apagado del sistema...");
        exit(1);
    }

    log_warning(logger, "Capturado SIGINT (^C), iniciando apagado controlado...");
    kernel_apagado = true;
    
    // Cerramos los sockets para destrabar los accept/recv bloqueantes
    if (socket_servidor != -1) {
        shutdown(socket_servidor, SHUT_RDWR);
        close(socket_servidor);
        socket_servidor = -1;
    }
    if (socket_km_push != -1) close(socket_km_push);
    if (socket_km_req != -1) close(socket_km_req);

    // Despertamos semáforos para que los hilos salgan de sus esperas
    sem_post(&sem_procesos_new);
    sem_post(&sem_procesos_ready);
    sem_post(&sem_cpus_libres);
    sem_post(&sem_revisar_desuspension);
}

int main(int argc, char* argv[]) {
    signal(SIGINT, manejar_sigint);
    saludar("kernel_scheduler");

    socket_servidor = -1;
    char* puerto_km;
    char* ip_km;

    if(argc!=3){
        printf("Cantidad de parametros incorrecta");
        return EXIT_FAILURE;
    }

    /*---------------------CONFIG Y LOGGER--------------------*/
    crear_config(argv[1]);
    logger = log_create("kernel_scheduler.log","kernel_scheduler",true,log_level_from_string(obtener_log_level()));

    colas_inicializar();
    cpus_inicializar();
    mutexs_iniciar();
    iniciar_ios();
    if(obtener_algoritmo_planificacion() == ALGORITMO_CMN) colas_cmn_inicializar(obtener_num_queues());

    
    log_info(logger, "Intentando conectarse al Kernel Memory en: %s, Puerto: %s", ip_km = obtener_ip_kernel_memory(), puerto_km = obtener_puerto_kernel_memory());
    /*---------------------CONEXION COMO CLIENTE REQ/RES (a KM)-----------------------*/
    socket_km_req = crear_conexion(logger, "Kernel Memory", ip_km,puerto_km);
    if(socket_km_req != -1){
        send_mensaje_handshake(socket_km_req, HANDSHAKE_KS_REQ, 1);
        log_info(logger, "## Conectado a Kernel Memory - canal de peticiones");
    } else {
        log_error(logger, "Fallo al conectar el canal de peticiones con Kernel Memory");
        return EXIT_FAILURE;
    }

    /*---------------------CONEXION COMO CLIENTE PUSH (a KM)-----------------------*/
    socket_km_push = crear_conexion(logger, "Kernel Memory", ip_km,puerto_km);
    if(socket_km_push != -1){
        send_mensaje_handshake(socket_km_push, HANDSHAKE_KS_PUSH, 1);
        log_info(logger, "## Conectado a Kernel Memory - canal de notificaciones");
    } else {
        log_error(logger, "Fallo al conectar el canal de notificaciones con Kernel Memory");
        return EXIT_FAILURE;
    }
    /*---------------------CONEXION COMO SERVIDOR (CPU, IO)---------------------------*/
    socket_servidor = inciarServidor(logger, "Kernel Scheduler", obtener_ip_kernel_scheduler(), obtener_puerto_kernel_scheduler());

    if(socket_servidor == -1){
        log_error(logger, "No se pudo iniciar el servidor");
        return EXIT_FAILURE;
    }

    /*---------------------PROCESO INICIAL PID 0---------------------------*/
    t_pcb* pcb0 = pcb_crear(0, argv[2], 0);

    pthread_mutex_lock(&mutex_colas);
      log_error(logger,"hola11");
    list_add(cola_new,pcb0);
    pcb0->ya_esta_inicializado = true;
      log_error(logger,"hola2");
    pthread_mutex_unlock(&mutex_colas);
      log_error(logger,"hola3");

    log_error(logger,"hola4");

    sem_post(&sem_procesos_new);

    // Avisar al KM sobre el PID 0
    send_init_proc(socket_km_req, pcb0->pid, pcb0->path_proceso); 
    
    int resultado;
    if(recv_proceso_creado(socket_km_req, &resultado)){
        switch (resultado){
            case PROC_CREADO_OK: {
                log_info(logger, "Proceso PID %d creado exitosamente en Kernel Memory", pcb0->pid);
                break;
            }
            case PROC_CREADO_ERROR: {
                log_error(logger, "Error al crear proceso PID %d en Kernel Memory", pcb0->pid);
                return EXIT_FAILURE; // si no se crea el pid0, no arrancamos
            }
            default: {
                log_error(logger, "Respuesta inesperada al crear PID 0: %d", resultado);
                return EXIT_FAILURE;
            }
        }
        
    } else{
        log_error(logger, "Desconectado de Kernel Memory al intentar crear PID 0");
        return EXIT_FAILURE;
    }

    /*---------------------THREAD SERVIDOR---------------------------*/
    pthread_t tid_servidor;
    args_servidor contexto_servidor = {
        .logger = logger,
        .socket_servidor = socket_servidor,
        .server_name = "Kernel Scheduler"
    };

    if(pthread_create(&tid_servidor, NULL, servidor_escucha, &contexto_servidor) != 0){
        log_error(logger, "Error al crear thread servidor");
        return EXIT_FAILURE;
    }

    /*----------------------THREAD PLANIIFICACION LARGO PLAZO-------*/
    pthread_t tid_planificador_largo_plazo;
    args_planificador_largo_plazo contexto_planificador_largo_plazo = {
        .logger = logger
    };

    if(pthread_create(&tid_planificador_largo_plazo, NULL, planificador_largo_plazo, &contexto_planificador_largo_plazo) != 0){
        log_error(logger, "Error al crear thread planificador_largo_plazo");
        return EXIT_FAILURE;
    }

    /*----------------------THREAD PLANIIFICACION CORTO PLAZO-------*/

    pthread_t tid_planificador_corto_plazo;
    args_planificador_corto_plazo contexto_planificador_corto_plazo = {
        .logger = logger

    };

    if(pthread_create(&tid_planificador_corto_plazo, NULL, planificador_corto_plazo, &contexto_planificador_corto_plazo) != 0){
        log_error(logger, "Error al crear thread planificador_corto_plazo");
        return EXIT_FAILURE;
    }

    /*----------------------THREAD PLANIIFICACION MEDIO PLAZO-------*/

    pthread_t tid_planificador_medio_plazo;
    args_planificador_medio_plazo contexto_planificador_medio_plazo = {
        .logger = logger

    };

    if(pthread_create(&tid_planificador_medio_plazo, NULL, planificador_medio_plazo, &contexto_planificador_medio_plazo) != 0){
        log_error(logger, "Error al crear thread planificador_medio_plazo");
        return EXIT_FAILURE;
    }

    /*--------------------LOGICA PRINCIPAL---------------------------*/
    pthread_join(tid_servidor, NULL);
    pthread_join(tid_planificador_largo_plazo, NULL);
    pthread_join(tid_planificador_medio_plazo, NULL);
    pthread_join(tid_planificador_corto_plazo, NULL);
    

        /*--------------------MOCKEO DE PRUEBAS A MANOPLA :)----------------------------------------- */
    
    //Mock para desalojo
    //pthread_t tid_mock;
    //pthread_create(&tid_mock, NULL, mock_liberador_cpu, NULL);
    
    
    //t_pcb* pcb1 = pcb_crear(1, argv[2], 2);
    //t_pcb* pcb2 = pcb_crear(2, argv[2], 3);
    //t_pcb* pcb6 = pcb_crear(5, argv[2], 6);
    //t_pcb* pcb7 = pcb_crear(110, argv[2], 6);

    //Mock para desalojo
    //t_cpu_usadas* fake_cpu = malloc(sizeof(t_cpu_usadas));
    //fake_cpu->socket = 99;
    //fake_cpu->pid = 0;
    //list_add(cpus_usadas, fake_cpu);


    /*
    // --- MEGA MOCK DE PRUEBA DE PRIORIDADES ---

    // 1. Creamos 3 PCBs
    t_pcb* pcb_A = pcb_crear(10, "proceso_A.txt", 3); // Prioridad baja (3)
    t_pcb* pcb_B = pcb_crear(20, "proceso_B.txt", 1); // Prioridad alta (1)
    t_pcb* pcb_C = pcb_crear(30, "proceso_C.txt", 1); // Prioridad alta (1) - Empata con B

    pcb_A->ya_esta_inicializado = true;
    pcb_B->ya_esta_inicializado = true;
    pcb_C->ya_esta_inicializado = true;

    pcb_A->estado = SUSP_READY;
    pcb_B->estado = SUSP_READY;
    pcb_C->estado = SUSP_READY;

    // 2. Los metemos en la cola en un orden "tramposo"
    pthread_mutex_lock(&mutex_colas);

    // Primero metemos a C
    pcb_C->tiempo_en_suspension = time(NULL);
    list_add(cola_susp_ready, pcb_C);
    log_info(logger, "## [TEST] Metido PID 30 (Prio 1) al tiempo T");

    sleep(2); // Esperamos 2 segundos para que el timestamp sea distinto

    // Segundo metemos a B (que tiene misma prioridad que C pero es más nuevo)
    pcb_B->tiempo_en_suspension = time(NULL);
    list_add(cola_susp_ready, pcb_B);
    log_info(logger, "## [TEST] Metido PID 20 (Prio 1) al tiempo T+2");

    sleep(1);

    // Tercero metemos a A (que es el más nuevo y el menos prioritario)
    pcb_A->tiempo_en_suspension = time(NULL);
    list_add(cola_susp_ready, pcb_A);
    log_info(logger, "## [TEST] Metido PID 10 (Prio 3) al tiempo T+3");

    pthread_mutex_unlock(&mutex_colas);

    // 3. ¡DESPERTAMOS AL GIGANTE!
    sem_post(&sem_revisar_desuspension);

    // --- FIN MEGA MOCK ---
*/


  
/*
    pthread_mutex_lock(&mutex_colas);
    list_add(cola_new,pcb1);
    pthread_mutex_unlock(&mutex_colas);

    sem_post(&sem_procesos_new);

    pthread_mutex_lock(&mutex_colas);
    list_add(cola_block,pcb2);
    pthread_mutex_unlock(&mutex_colas);

    pthread_mutex_lock(&mutex_colas);
    list_add(cola_susp_block,pcb6);
    pthread_mutex_unlock(&mutex_colas);

    pthread_mutex_lock(&mutex_colas);
    list_add(cola_susp_ready,pcb7);
    pthread_mutex_unlock(&mutex_colas);


    list_add(cpus_libres, (void*)(intptr_t) 10);
    sem_post(&sem_cpus_libres);
   */ 


   
    int sockets_a_cerrar[] = {socket_km_req, socket_km_push, socket_servidor};
    terminar_programa(logger, sockets_a_cerrar, 3);
    return 0;
}


 void* mock_liberador_cpu(void* args) {
           sleep(5); // Esperamos a que el Kernel empiece a pedir compactación
            pthread_mutex_lock(&mutex_cpus);
            while(!list_is_empty(cpus_usadas)) {
             free(list_remove(cpus_usadas, 0));
            }
        pthread_mutex_unlock(&mutex_cpus);
           return NULL;
        }
