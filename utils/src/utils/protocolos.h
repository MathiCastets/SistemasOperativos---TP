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
    HANDSHAKE_SWAP
}op_code;


typedef struct {
	int size;
	void* stream;
} t_buffer;

typedef struct {
	op_code opCode;
	t_buffer* buffer;
} t_paquete;


t_paquete* crear_paquete(op_code codp);
void agregar_a_paquete(t_paquete* paquete, void* valor, int tamanio);
void eliminar_paquete(t_paquete* paquete);
bool enviar_paquete(t_paquete* paquete, int socket_cliente);


op_code obtener_op_code(int socket_cliente);
void* obtener_payload(int socket_cliente);
void destruir_payload(void* payload);
int obtener_size(void* payload, int* ofsset);
int obtener_un_entero(void* payload, int* offset);
char* obtener_un_string(void *payload, int* offset);
void* obtener_un_void(void* payload, int* offset);



bool send_mensajeConexion(int socket_cliente, char* mensaje);
bool recv_mensajeConexion(int socket_cliente, char**mensaje);

bool send_mensaje_handshake(int socket_cliente, int handshake, int dato_modulo);
bool recv_mensaje_handshake(int socket, int *dato_modulo);

#endif



