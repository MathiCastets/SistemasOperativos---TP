#include "../include/serverEscucha.h"


extern char* scripts_basepath;

static void procesarConexion(t_log *logger, char* server_name, int socket_cliente){
    op_code cop;

    while(socket_cliente != -1){


        if(recv(socket_cliente, &cop,sizeof(op_code),0) != sizeof(op_code)){
            log_info(logger,"disconect");
            return;
        }
        //log_info(logger, "Codigo recibido: %d", cop);
            
        switch (cop)
        {
        case MENSAJE:
            char* mensaje;

            if(!recv_mensajeConexion(socket_cliente,&mensaje)){
               
                log_error(logger,"Fallo");
            }

            log_info(logger,"Me llego este mensaje %s\n",mensaje);

            free(mensaje);
            break;
        
        case HANDSHAKE_KERNEL_SCHEDULER:{
            int dato;
            recv_mensaje_handshake(socket_cliente,&dato);
            log_info(logger, "## Kernel Scheduler Conectado - FD del socket: %d", socket_cliente);
            break;
        }
        case HANDSHAKE_MEMORY_STICK:{
            int tamanio; 
            recv_mensaje_handshake(socket_cliente,&tamanio);
            log_info(logger, "## Memory Stick de %d bytes Conectada",tamanio);

            t_memory_stick* nuevo_memory_stick = crear_memory_stick(tamanio);
            agregar_memory_stick_a_lista(nuevo_memory_stick);


            break;
        }
        case HANDSHAKE_CPU:{
            int id_cpu;
            recv_mensaje_handshake(socket_cliente,&id_cpu);
            log_info(logger,"## CPU %d Conectada",id_cpu);
            int tam_max_segmento = obtener_segment_max_size();
            send(socket_cliente, &tam_max_segmento, sizeof(int), 0);
            break;
        }
        case HANDSHAKE_SWAP:{
            int dato;
            recv_mensaje_handshake(socket_cliente,&dato);
            log_info(logger,"## SWAP Conectada");
            break;
        }
        case INIT_PROC:{
            int pid;
            char* path;
            recv_init_proc(socket_cliente, &pid, &path);
            log_info(logger,"## PID: %d - Pedido de creación de proceso con path: %s", pid, path);
            t_proceso* nuevoProceso = crear_proceso(pid, path);
            if (nuevoProceso == NULL)
            {
                log_error(logger, "## PID: %d - Error al crear proceso", pid);
                int result = -1;
                send(socket_cliente, &result, sizeof(int), 0); //ENVIO el resultado, 0 si exitoso, -1 si falló
            } else
            {
                log_info(logger, "## PID: %d - Proceso Creado", nuevoProceso->pid);
                int result = 0;
                send(socket_cliente, &result, sizeof(int), 0); //ENVIO el resultado, 0 si exitoso, -1 si falló
                agregar_proceso_a_lista(nuevoProceso);
            }
            free(path);

            break;
        }
        case PEDIR_CONTEXTO:{
            void* payload = obtener_payload(socket_cliente);
            int offset = 0;
            uint32_t pid = obtener_un_entero(payload, &offset);
            destruir_payload(payload);
            
            log_info(logger, "## PID: %d - Pedir Contexto", pid);
            
            t_proceso* proceso = obtener_proceso_por_pid(pid);
            if (proceso != NULL) {
                send_contexto(socket_cliente, &(proceso->contexto));
                log_info(logger, "## PID: %d - Contexto Enviado", pid);
            } else {
                log_error(logger, "## PID: %d - Proceso no encontrado al pedir contexto", pid);
            }
            break;
        }
        case FETCH_INSTRUCCION:{
            void* payload = obtener_payload(socket_cliente);
            int offset = 0;
            uint32_t pid = obtener_un_entero(payload, &offset);
            uint32_t pc = obtener_un_entero(payload, &offset);
            destruir_payload(payload);
            
            log_info(logger, "## PID: %d - Se recibio un pedido de Instruccion con el PC: %d", pid, pc);
            char* instruccion = obtener_siguiente_instruccion(pid, pc);
            log_info(logger, "## PID: %d - Obtener instrucción: %d - Instrucción: %s", pid, pc, instruccion);
            
            send_mensajeConexion(socket_cliente, instruccion);
            free(instruccion);
            break;
        }
        case CONTEXTO:{
            void* payload = obtener_payload(socket_cliente);
            int offset = 0;
            int size;

            t_contexto* contexto_actualizado = malloc(sizeof(t_contexto));
            contexto_actualizado->tabla_segmentos = list_create();
            
            //Desempaquetacion de PID y PC
            size = obtener_size(payload, &offset);
            memcpy(&(contexto_actualizado->pid), payload + offset, sizeof(uint32_t)); offset += size;
            size = obtener_size(payload, &offset);
            memcpy(&(contexto_actualizado->pc), payload + offset, sizeof(uint32_t)); offset += size;

            //Desmpaquetacion de registros de 1byte
            size = obtener_size(payload, &offset);
            memcpy(&(contexto_actualizado->ax), payload + offset, sizeof(uint8_t)); offset += size;
            size = obtener_size(payload, &offset);
            memcpy(&(contexto_actualizado->bx), payload + offset, sizeof(uint8_t)); offset += size;
            size = obtener_size(payload, &offset);
            memcpy(&(contexto_actualizado->cx), payload + offset, sizeof(uint8_t)); offset += size;
            size = obtener_size(payload, &offset);
            memcpy(&(contexto_actualizado->dx), payload + offset, sizeof(uint8_t)); offset += size;

            //Desmpaquetacion de registros de 4 bytes
            size = obtener_size(payload, &offset);
            memcpy(&(contexto_actualizado->eax), payload + offset, sizeof(uint32_t)); offset += size;
            size = obtener_size(payload, &offset);
            memcpy(&(contexto_actualizado->ebx), payload + offset, sizeof(uint32_t)); offset += size;
            size = obtener_size(payload, &offset);
            memcpy(&(contexto_actualizado->ecx), payload + offset, sizeof(uint32_t)); offset += size;
            size = obtener_size(payload, &offset);
            memcpy(&(contexto_actualizado->edx), payload + offset, sizeof(uint32_t)); offset += size;
            size = obtener_size(payload, &offset);
            memcpy(&(contexto_actualizado->si), payload + offset, sizeof(uint32_t)); offset += size;
            size = obtener_size(payload, &offset);
            memcpy(&(contexto_actualizado->di), payload + offset, sizeof(uint32_t)); offset += size;

            //Desempaquetacion y reconstruccion de la TS
            int cant_segmentos;
            size = obtener_size(payload, &offset);
            memcpy(&cant_segmentos, payload + offset, sizeof(int)); offset += size;

            for(int i=0; i<cant_segmentos;i++){
                t_segmento* nuevo_segmento = malloc(sizeof(t_segmento));
                size = obtener_size(payload, &offset);
                memcpy(nuevo_segmento, payload + offset, sizeof(t_segmento)); offset += size;
                list_add(contexto_actualizado->tabla_segmentos, nuevo_segmento);
            }
            destruir_payload(payload);

            log_info(logger, "## PID: %d - Actualizar Contexto Recibido (PC: %d)", contexto_actualizado->pid, contexto_actualizado->pc);
            
            t_proceso* proceso = obtener_proceso_por_pid(contexto_actualizado->pid);
            if (proceso != NULL) {
                // Liberar la tabla de segmentos vieja
                list_destroy_and_destroy_elements(proceso->contexto.tabla_segmentos, free);
                // Actualizar contexto
                proceso->contexto = *contexto_actualizado;
                
                log_info(logger, "## PID: %d - Contexto Actualizado. Registros: AX:%d, BX:%d, CX:%d, DX:%d, EAX:%d, EBX:%d, ECX:%d, EDX:%d, SI:%d, DI:%d, PC:%d", 
                         proceso->pid, proceso->contexto.ax, proceso->contexto.bx, proceso->contexto.cx, proceso->contexto.dx,
                         proceso->contexto.eax, proceso->contexto.ebx, proceso->contexto.ecx, proceso->contexto.edx,
                         proceso->contexto.si, proceso->contexto.di, proceso->contexto.pc);

                // Nota: no liberamos el contexto_actualizado->tabla_segmentos porque ahora es propiedad del proceso
                free(contexto_actualizado);
            } else {
                log_error(logger, "## PID: %d - Proceso no encontrado al actualizar contexto", contexto_actualizado->pid);
                list_destroy_and_destroy_elements(contexto_actualizado->tabla_segmentos, free);
                free(contexto_actualizado);
            }
            break;
        }
        case PROCESS_EXIT:{
            void* payload = obtener_payload(socket_cliente);
            int offset = 0;
            uint32_t pid = obtener_un_entero(payload, &offset);
            destruir_payload(payload);

            log_info(logger, "## PID: %d - Finalizando proceso", pid);
            eliminar_proceso_de_lista(pid);
            break;
        }
        case PEDIDO_LECTURA_EN_MEMORIA:{

            //TODO: CORREJIR TODO ESTO
            void* payload = obtener_payload(socket_cliente);
            int offset = 0;
            uint32_t pid = obtener_un_entero(payload, &offset);
            destruir_payload(payload);

            log_info(logger, "## PID: %d - Finalizando proceso", pid);
            eliminar_proceso_de_lista(pid);
            break;
        }
        default:
            break;
        }
    }
    return;
}



void* procesar_cliente(void* args){
    args_cliente *contexto = (args_cliente*) args;

    procesarConexion(contexto->logger, contexto->server_name, contexto->cliente_fd);

    close(contexto->cliente_fd);
    free(contexto);
    return NULL;
}

void* servidor_escucha(void* args){
    args_servidor *contexto = (args_servidor*) args;

    log_info(contexto->logger, "Servidor %s listo para recibir clientes", contexto->server_name);

    while(1){
        int cliente_fd = esperar_cliente(contexto->logger, contexto->server_name, contexto->socket_servidor);

        if (cliente_fd == -1) {
            break;
        }

        pthread_t tid_cliente;
        args_cliente *args_cli = malloc(sizeof(args_cliente));
        args_cli->logger = contexto->logger;
        args_cli->cliente_fd = cliente_fd;
        args_cli->server_name = contexto->server_name;

        if(pthread_create(&tid_cliente, NULL, procesar_cliente, args_cli) != 0){
            log_error(contexto->logger, "Error al crear thread para cliente");
            free(args_cli);
            close(cliente_fd);
        } else {
            pthread_detach(tid_cliente);
        }
    }

    return NULL;
}

