#include "../include/main.h"

int tam_max_segmento_global = 0;//Variable para almacenar el limite de tamaño de los segmentos
t_log* logger = NULL; // Global para que el hilo pueda acceder
char* id_cpu_global;  // Global para el handshake de los sticks

int main(int argc, char* argv[]) { //Al ejecutarse recibe la direccion del config y su identificador para poder comunicarse con los demas
    saludar("cpu"); 

    int socket_ms = -1;  //Socket para Memory Stick
    int socket_ks = -1;  //Socket para Kernel Scheduler
    int socket_km = -1; //Socket para Kernel memory
    
    char* ip_ms;
    char* ip_ks;
    char* ip_km;

    char* puerto_ms;
    char* puerto_ks;
    char* puerto_km;

    /*--------------------LOGGER---------------------------*/

    if(argc!=3){//Si no recibo el config y el identificador por argumento, entonces esta mal inicializado.
        printf( "Cantidad de parametros incorrecta");
        //terminar_programa(logger, config, socket_ms);
        return EXIT_FAILURE;
    }

    crear_config(argv[1]);
    id_cpu_global = argv[2];

    char* log_filename = string_from_format("cpu_%s.log", id_cpu_global);
    char* log_name     = string_from_format("cpu_%s", id_cpu_global);
    logger = log_create(log_filename, log_name, true, log_level_from_string(obtener_log_level()));
    free(log_filename);
    free(log_name);

    log_info(logger,"Inicializacion del log de CPU");

    log_info(logger, "CPU: %s intentando conectar a Memory Stick en IP: %s, puerto: %s", id_cpu_global, ip_ms = obtener_ip_memory_stick(), puerto_ms= obtener_puerto_memory_stick());

    /*---------------------CONEXION A KERNEL SCHEDULER---------------------------*/
    //Creo una conexion con el servidor Kernel Scheduler
    log_info(logger, "CPU: %s intentando conectar a Kernel Scheduler en IP: %s, puerto: %s", id_cpu_global, ip_ks = obtener_ip_kernel_scheduler(), puerto_ks = obtener_puerto_kernel_scheduler());

    socket_ks = crear_conexion(logger, "Kernel Scheduler", obtener_ip_kernel_scheduler(), obtener_puerto_kernel_scheduler());
    
    if(socket_ks != -1){
        op_code handshake_cpu = HANDSHAKE_CPU;
        int id_cpu_int = atoi(id_cpu_global);
        send_mensaje_handshake(socket_ks, handshake_cpu, id_cpu_int);
        log_info(logger, "Conectado a Kernel Scheduler");
    } else {
        log_error(logger, "Fallo al conectar a Kernel Scheduler. Abortando.");
        int sockets_a_cerrar[] = {socket_ms, socket_ks};
        terminar_programa(logger, sockets_a_cerrar, 2);
        return EXIT_FAILURE;
    }

    /*---------------------CONEXION A KERNEL MEMORY---------------------------*/
    socket_km = crear_conexion(logger, "Kernel Memory", ip_km = obtener_ip_kernel_memory(), puerto_km = obtener_puerto_kernel_memory());

     if(socket_km != -1){
        op_code handshake_cpu = HANDSHAKE_CPU;
        int id_cpu_int = atoi(id_cpu_global);
        send_mensaje_handshake(socket_km, handshake_cpu, id_cpu_int);
        
        
        size_t bytes = recv(socket_km, &tam_max_segmento_global, sizeof(int), 0);
        log_info(logger, "Tam. max. de segmento recibido: %d", tam_max_segmento_global);
        if(bytes <= 0 || tam_max_segmento_global <= 0) { //Verificacion de seguridad 
            log_error(logger, "Fallo al recibir el tam_max_segmento_global. Abortando.");
            int sockets_a_cerrar[] = {socket_km, socket_ks, socket_ms};
            terminar_programa(logger, sockets_a_cerrar, 3);
            return EXIT_FAILURE;
        }

        log_info(logger, "Conectado a Kernel Memory. Tam. Max. Seg: %d", tam_max_segmento_global);
    } else {
        log_error(logger, "Fallo al conectar a Kernel Memory. Abortando.");
        int sockets_a_cerrar[] = {socket_km, socket_ks, socket_ms};
        terminar_programa(logger, sockets_a_cerrar, 3);
        return EXIT_FAILURE;
    }

    /*---------------------LOGICA DEL CPU---------------------------*/
    log_info(logger, "CPU listo para recibir procesos del Kernel.");

    while(1){
        op_code cop = obtener_op_code(socket_ks);

        if(cop == EXECUTE_PROC){
            int pid;
            recv_executar_proceso_en_cpu(socket_ks, &pid); //Recibo el PID desde el scheduler
            log_info(logger, "PID recibido del Scheduler: %d", pid);

            //Pide y recibe el contexto del KMemory
            send_pedir_contexto(socket_km,pid);
            log_info(logger, "Pedido contexto para PID: %d", pid);
            t_contexto* contexto_actual = NULL;
            
            op_code cop_km = obtener_op_code(socket_km);
            if (cop_km != CONTEXTO) {
                log_error(logger, "Se esperaba CONTEXTO de KMemory pero se recibio %d", cop_km);
                break;
            }

            if (!recv_contexto(socket_km, &contexto_actual)) {
                log_error(logger, "No se pudo recibir el contexto para el PID: %d", pid);
                break;
            }
            log_info(logger, "Contexto recibido para PID: %d", pid);

            //Iniciamos el ciclo de instruccion
            iniciar_ciclo_instruccion(socket_ks, socket_km, logger, contexto_actual); //Termina si hubo una syscall o interrupcion

            destruir_contexto(contexto_actual);//Libero el contexto local, para esperar otro proceso
        } else if (cop == INTERRUPCION) 
        {
            uint32_t pid_stray;
            recv_desalojo_quantum(socket_ks, &pid_stray);
            log_warning(logger, "Se recibio una interrupcion huerfana por quantum para el PID %u, ignorando...", pid_stray);
        } else if (cop == DESALOJO_PRIORIDAD) 
        {
            uint32_t pid_stray;
            recv_desalojo_prioridad(socket_ks, &pid_stray);
            log_warning(logger, "Se recibio un desalojo huerfano por prioridad para el PID %u, ignorando...", pid_stray);
        } else if (cop == DESALOJO) 
        {
            int pid_stray;
            recv_desalojo_cpu(socket_ks, &pid_stray);
            log_warning(logger, "Se recibio un desalojo huerfano por compactacion para el PID %u, ignorando...", pid_stray);
        } else {
            log_error(logger,"Se recibio un codigo inesperado del Scheduler: %d", cop);
            break;
        }
    }

    int sockets_a_cerrar[] = {socket_km, socket_ks, socket_ms};
    terminar_programa(logger, sockets_a_cerrar, 3);
    return 0;
}