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
    HANDSHAKE_CPU,
    HANDSHAKE_IO,
    HANDSHAKE_SWAP,


    SLEEP,
    STDIN,
    STDOUT


}op_code;


bool send_mensajeConexion(int socket_cliente, char* mensaje);
bool recv_mensajeConexion(int socket_cliente, char**mensaje);

bool send_mensaje_handshake(int socket_cliente, int handshake, int dato_modulo);

bool send_sleep(int socket, int pid, int tiempo_de_espera);
bool recv_sleep(int socket_cliente,int *pid, int *tiempo_de_espera);

bool send_stdout(int socket, int pid, char*mensaje);
bool recv_stdout(int socket,int *pid,char **mensaje);

#endif