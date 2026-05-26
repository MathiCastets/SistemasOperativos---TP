#include "../include/serverEscucha.h"


extern char* scripts_basepath;
static char* mock_obtener_instruccion(uint32_t pid, uint32_t pc) {
    log_info(logger, "Obteniendo instrucción para PID: %d, PC: %d desde basepath: %s", pid, pc, scripts_basepath);
    char* path = string_from_format("%s/pid%d.txt", scripts_basepath, pid);
    FILE* f = fopen(path, "r");
    free(path);
    if (!f) {
        return strdup("EXIT");
    }
 
    char* line = NULL;
    size_t len = 0;
    uint32_t current_pc = 0;
    while (getline(&line, &len, f) != -1) {
        if (current_pc == pc) {
            line[strcspn(line, "\r\n")] = 0;
            fclose(f);
            return line;
        }
        current_pc++;
    }
    fclose(f);
    if (line) free(line);
    return strdup("EXIT");
}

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
                log_info(logger, "## PID: %d - Proceso creado e inicializado exitosamente", nuevoProceso->pid);
                int result = 0;
                send(socket_cliente, &result, sizeof(int), 0); //ENVIO el resultado, 0 si exitoso, -1 si falló
            }
            free(path);
            agregar_proceso_a_lista(nuevoProceso);

            break;
        }
        case PEDIR_CONTEXTO:{
            void* payload = obtener_payload(socket_cliente);
            int offset = 0;
            uint32_t pid = obtener_un_entero(payload, &offset);
            destruir_payload(payload);
            
            log_info(logger, "## PID: %d - Pedir Contexto", pid);
            
            t_contexto* contexto_mock = malloc(sizeof(t_contexto));
            contexto_mock->pid = pid;
            contexto_mock->pc = 0;
            contexto_mock->ax = contexto_mock->bx = contexto_mock->cx = contexto_mock->dx = 0;
            contexto_mock->eax = contexto_mock->ebx = contexto_mock->ecx = contexto_mock->edx = 0;
            contexto_mock->si = contexto_mock->di = 0;
            contexto_mock->tabla_segmentos = list_create();
            
            enviar_contexto_a_memoria(socket_cliente, contexto_mock);
            log_info(logger, "## PID: %d - Contexto Enviado", pid);
            
            list_destroy(contexto_mock->tabla_segmentos);
            free(contexto_mock);
            break;
        }
        case FETCH_INSTRUCCION:{
            void* payload = obtener_payload(socket_cliente);
            int offset = 0;
            uint32_t pid = obtener_un_entero(payload, &offset);
            uint32_t pc = obtener_un_entero(payload, &offset);
            destruir_payload(payload);
            
            log_info(logger, "## PID: %d - Pedir Instruccion: %d", pid, pc);
            char* instruccion = mock_obtener_instruccion(pid, pc);
            log_info(logger, "## PID: %d - Obtener instrucción: %d - Instrucción: %s", pid, pc, instruccion);
            
            send_mensajeConexion(socket_cliente, instruccion);
            free(instruccion);
            break;
        }
        case ACTUALIZAR_CONTEXTO:{
            // No podemos usar recibir_contexto porque ya consumimos el opcode 'cop'
            // Necesitamos una version que no consuma el opcode
            void* payload = obtener_payload(socket_cliente);
            int offset = 0;
            int size;

            t_contexto* contexto_actualizado = malloc(sizeof(t_contexto));
            contexto_actualizado->tabla_segmentos = list_create();
            
            size = obtener_size(payload, &offset);
            memcpy(&(contexto_actualizado->pid), payload + offset, sizeof(uint32_t)); offset += size;
            size = obtener_size(payload, &offset);
            memcpy(&(contexto_actualizado->pc), payload + offset, sizeof(uint32_t)); offset += size;

            // Desempaquetar el resto... (simplificado para el mock)
            destruir_payload(payload);

            log_info(logger, "## PID: %d - Actualizar Contexto Recibido (PC: %d)", contexto_actualizado->pid, contexto_actualizado->pc);
            
            list_destroy_and_destroy_elements(contexto_actualizado->tabla_segmentos, free);
            free(contexto_actualizado);
            break;
        }
        default:
            break;
        }
    }

    log_warning(logger, "El cliente se desconecto de %s server", server_name);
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

