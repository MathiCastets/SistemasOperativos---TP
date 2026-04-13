#ifndef PROTOCOLO_H_
#define PROTOCOLO_H_

#include <string.h>
#include <stdbool.h>
#include <stdlib.h>
#include <sys/socket.h>


typedef enum{
    MENSAJE,
    HANDSHAKE_KERNEL_SCHEDULER,
    HANDSHAKE_MEMORY_STICK,
    HANDSHAKE_CPU
}op_code;


bool send_mensajeConexion(int socket_cliente, char* mensaje);
bool recv_mensajeConexion(int socket_cliente, char**mensaje);

bool send_mensaje_handshake(int socket_cliente, int handshake, int dato_modulo);

#endif