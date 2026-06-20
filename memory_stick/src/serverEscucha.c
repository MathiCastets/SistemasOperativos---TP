#include "../include/serverEscucha.h"
#include "../include/config_stick.h"
#include <unistd.h>

static void procesarConexion(t_log *logger, char* server_name, int socket_cliente, t_memory_storage* storage){
    op_code cop;

    while(socket_cliente != -1){ //Mantiene la conexion con el CPU especifico


        if(recv(socket_cliente, &cop,sizeof(op_code),0) != sizeof(op_code)){ //Si el cliente se desconecta
            log_warning(logger, "El cliente se desconecto de %s", server_name); //Logeo la desconexion
            return;
        }

            
        switch (cop)
        {
        case MENSAJE:
            char* id_cpu;

            if(!recv_mensajeConexion(socket_cliente,&id_cpu)){
                log_error(logger,"Fallo al recibir el handshake");
            } else{
                log_info(logger,"## CPU %s Conectada", id_cpu);
                free(id_cpu);
            }
            break;
        case MEM_STICK_READ: {
            int offset_local;
            int tam;

            if(!recv_mem_stick_read(socket_cliente, &offset_local, &tam)){
                send_mem_stick_err(socket_cliente, MEM_STICK_ERR_RECV);
                break;
            }

            void* content = NULL;
            if(!storage->leer(storage, offset_local, tam, &content)){
                send_mem_stick_err(socket_cliente, MEM_STICK_ERR_RANGO_INVALIDO);
                break;
            }

            log_info(logger, "## Lectura de %d bytes", tam);

            int delay = obtener_memory_delay();
            if (delay > 0) {
                usleep(delay * 1000);
            }

            send_mem_stick_read_ok(socket_cliente,content, tam);
            free(content);
            break;
        }

        case MEM_STICK_WRITE: {
            int offset_local;
            int tam;
            void* content = NULL;
            if(!recv_mem_stick_write(socket_cliente, &offset_local, &content, &tam)){
                send_mem_stick_err(socket_cliente, MEM_STICK_ERR_RECV);
                break;
            }
            if(!storage->escribir(storage, offset_local, content, tam)){
                free(content);
                send_mem_stick_err(socket_cliente, MEM_STICK_ERR_RANGO_INVALIDO);
                break;
            }
            
            log_info(logger, "## Escritura de %d bytes", tam);

            int delay = obtener_memory_delay();
            if (delay > 0) {
                usleep(delay * 1000);
            }

            free(content);
            send_mem_stick_write_ok(socket_cliente);
            break;
        }
        default:
            break;
        }
    }

    log_warning(logger, "El cliente se desconecto de %s server", server_name);
    return;
}


int server_escuchar(t_log*logger, char* server_name,int socket_servidor, t_memory_storage* storage){
    
    int cliente_fd = esperar_cliente(logger,server_name,socket_servidor);
    if (cliente_fd != -1) {
        procesarConexion(logger,server_name,cliente_fd, storage);
        return 1;
    }
    return 0; // Terminate loop if accept fails
}

void* escuchar_kernel_memory(void* args) {
    t_args_kernel_memory* contexto = (t_args_kernel_memory*) args;

    log_info(contexto->logger, "Memory Stick escuchando pedidos de Kernel Memory");

    procesarConexion(
        contexto->logger,
        "Kernel Memory",
        contexto->socket_km,
        contexto->storage
    );

    free(contexto);
    return NULL;
}

