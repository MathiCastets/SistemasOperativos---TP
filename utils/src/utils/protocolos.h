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

    //Operaciones del IO
    SLEEP,
    STDIN,
    MENSAJE_STDIN,
    STDOUT,
    FIN_IO,

    //Mensajes entre corto plazo y kernel memory
    INIT_PROC,
    PROC_INIT,

    //Mensajes entre corto plazo y cpu
    EXECUTE_PROC,


    STRUCT

}op_code;


typedef struct {
	int size;
	void* stream;
} t_buffer;

typedef struct {
	op_code opCode;
	t_buffer* buffer;
} t_paquete;


typedef struct
{
    int a; 
    char* b;
}prueba;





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

bool send_mensaje_handshake_io(int socket, int handshake, char* dato_modulo);
bool recv_mensaje_handshake_io(int socket, char **dato_modulo);


bool send_stdin(int socket, int pid, int cant_bytes);
bool recv_stdin(int socket, int *pid,int *cant_bytes);
bool recv_mensaje_stdin(int socket, int *pid,char **mensaje_enviar);
bool send_mensaje_stdin(int socket, int pid, char* mensaje_enviar);

bool send_stdout(int socket, int pid, char*mensaje);
bool recv_stdout(int socket,int *pid,char **mensaje);

bool recv_sleep(int socket_cliente,int *pid, int *tiempo_de_espera);
bool send_sleep(int socket, int pid, int tiempo_de_espera);

bool recv_fin_io(int socket, int *pid);
bool send_fin_io(int socket, int pid);


bool send_struct(int socket, prueba x);
bool recv_struct(int socket, prueba *x);


bool send_init_proc(int socket, int pid, char* path);
bool recv_init_proc(int socket, int *pid, char**path);

bool recv_proceso_creado(int socket ,int *resultado_segmento);
bool send_proceso_creado(int socket, int resultado_segmento);

bool send_executar_proceso_en_cpu(int socket, int pid);
bool recv_executar_proceso_en_cpu(int socket, int* pid);

bool recv_sleep_cpu(int socket, int *tiempo_durmiendo);
bool send_sleep_cpu(int socket, int tiempo_durmiendo);


bool recv_stdin_cpu(int socket, int *tamanio_a_leer, int *direccion_logica);
bool send_stdin_cpu(int socket, int tamanio_a_leer, int direccion_logica);
#endif
