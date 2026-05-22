#include "./protocolos.h"


//----------------------------------------------ARMADO Y SERIALIZADO DE PAQUETES----------------------

//Creo un buffer con el size(payload) y el stream de datos
static void crear_buffer(t_paquete* paquete){
	paquete->buffer = malloc(sizeof(t_buffer));
	paquete->buffer->size = 0;
	paquete->buffer->stream = NULL;
}

//crear paquete le paso el opcode y me da un paquete vacio
t_paquete* crear_paquete(op_code codp) {
	t_paquete* paquete = malloc(sizeof(t_paquete));
	paquete->opCode = codp;
	crear_buffer(paquete);
	return paquete;
}

//al paquete que agrego, le mando el valor que quiero guardar, y el tamanio de ese dato
void agregar_a_paquete(t_paquete* paquete, void* valor, int tamanio){

    //defino un nuevo tamanio            tamanio anterior                 nuevo tamanio + tamanio del dato
 	paquete->buffer->stream = realloc(paquete->buffer->stream, paquete->buffer->size + tamanio + sizeof(int));

    //guardo el tamanio del dato
    memcpy(paquete->buffer->stream + paquete->buffer->size, &tamanio, sizeof(int));

    //guardo el dato
	memcpy(paquete->buffer->stream + paquete->buffer->size + sizeof(int), valor, tamanio);

    //aumento el tamanio del buffer
	paquete->buffer->size += tamanio + sizeof(int);
}


void eliminar_paquete(t_paquete* paquete){
    if (paquete == NULL) return;

    if (paquete->buffer != NULL) {
        free(paquete->buffer->stream);
        free(paquete->buffer);
    }
    free(paquete);
}


static void* serializar_paquete(t_paquete* paquete, int bytes){
	void* nuevo_buffer = malloc(bytes);
	int desplazamiento = 0;

	memcpy(nuevo_buffer + desplazamiento, &(paquete->opCode), sizeof(int));
	desplazamiento+= sizeof(int);
	memcpy(nuevo_buffer + desplazamiento, &(paquete->buffer->size), sizeof(int));
	desplazamiento+= sizeof(int);
	memcpy(nuevo_buffer + desplazamiento, paquete->buffer->stream, paquete->buffer->size);
	desplazamiento+= paquete->buffer->size;

	return nuevo_buffer;
}

bool enviar_paquete(t_paquete* paquete, int socket_cliente){
	int bytes_a_enviar = paquete->buffer->size + 2*sizeof(int);
	void* a_enviar = serializar_paquete(paquete, bytes_a_enviar);
	int bytes_enviados = send(socket_cliente, a_enviar, bytes_a_enviar, 0);
	free(a_enviar);
    eliminar_paquete(paquete);

	if(bytes_enviados != bytes_a_enviar){
		//log_error(logger, "Error al enviar el paquete: %s", strerror(errno));
		return false;
	}

	return true;
}

//--------------------------------------------------------------------------------------



//----------------------------------Deserializacion de paquete--------------------------


op_code obtener_op_code(int socket_cliente){
    op_code codp;
    int bytes_recv = recv(socket_cliente, &codp, sizeof(int), 0);

    if (bytes_recv == -1) return -1; // Error
    if (bytes_recv == 0)  return -1; // Desconexion del otro lado
    if (bytes_recv < sizeof(int)) return -1; // el buffer era mas chico

    return codp;
}


void* obtener_payload(int socket_cliente){
    int size_payload;
    int bytes_recv = recv(socket_cliente, &size_payload, sizeof(int), 0);
    if (bytes_recv == -1) return NULL; // Error
    if (bytes_recv == 0)  return NULL; // Desconexion del otro lado
    if (bytes_recv < sizeof(int)) return NULL; // El buffer era mas chico
    if (size_payload == 0) return NULL; // No hay payload

    void* payload = malloc(size_payload);
    bytes_recv = recv(socket_cliente, payload, size_payload, 0);
    if (bytes_recv == -1) return NULL; // Error
    if (bytes_recv == 0)  return NULL; // Desconexion del otro lado
    if (bytes_recv < size_payload) return NULL; // El buffer era mas chico

    return payload;
}
void destruir_payload(void* payload){
    if (!payload) {
        return;
    }
    free(payload);
}

int obtener_size(void* payload, int* ofsset){
    int size;

    memcpy(&size, payload + *ofsset, sizeof(int));
    *ofsset += sizeof(int);

    return size;
}
int obtener_un_entero(void* payload, int* offset){
    int valor;
    int size;

    size = obtener_size(payload, offset);

    memcpy(&valor, payload + *offset, size);
    *offset += size;
    return valor;
}
char* obtener_un_string(void *payload, int* offset){
    char* caracter;
    int size;

    size = obtener_size(payload, offset);

    caracter = malloc(size);
    memcpy(caracter, payload + *offset, size);
    *offset += size;
    return caracter;
}
void* obtener_un_void(void* payload, int* offset){
    void* datos;
    int size;
    size = obtener_size(payload, offset);
    datos = malloc(size);
    memcpy(datos, payload + *offset, size);
    *offset += size;
    return datos;
}




//----------------------------------------------------------------------------------------
bool recv_mensaje_handshake(int socket, int *dato_modulo){
    void *payload = obtener_payload(socket);
    if(payload == NULL) return false;

    int offset = 0;

    *dato_modulo = obtener_un_entero(payload, &offset);

    destruir_payload(payload);

    return true;
}



bool send_mensaje_handshake(int socket_cliente, int handshake, int dato_modulo){
    t_paquete *paquete = crear_paquete(handshake);

    agregar_a_paquete(paquete, &dato_modulo, sizeof(int));
    return enviar_paquete(paquete,socket_cliente);
}


bool send_mensajeConexion(int socket_cliente, char* mensaje){
    t_paquete *paquete = crear_paquete(MENSAJE);

    agregar_a_paquete(paquete,mensaje, strlen(mensaje) + 1);

    return enviar_paquete(paquete,socket_cliente);

}

bool send_mensaje_handshake_io(int socket, int handshake, char* dato_modulo){

    t_paquete *paquete = crear_paquete(handshake);

    agregar_a_paquete(paquete, dato_modulo, strlen(dato_modulo) + 1);
    return enviar_paquete(paquete,socket);

}

bool recv_mensaje_handshake_io(int socket, char **dato_modulo){
    
    void *payload = obtener_payload(socket);
    if(payload == NULL) return false;

    int offset = 0;

    *dato_modulo = obtener_un_string(payload,&offset);

    destruir_payload(payload);

    return true;
}


bool recv_mensajeConexion(int socket_cliente, char**mensaje){

    void *payload = obtener_payload(socket_cliente);
    if(payload == NULL) return false;

    int offset = 0;

    *mensaje = obtener_un_string(payload,&offset);

    destruir_payload(payload);

    return true;

}

bool send_struct(int socket, prueba x){

    t_paquete *paquete = crear_paquete(STRUCT);

      agregar_a_paquete(paquete, &x.a, sizeof(int));
      agregar_a_paquete(paquete, x.b, strlen(x.b) + 1); 

    return enviar_paquete(paquete,socket);

}

bool recv_struct(int socket, prueba *x){
    
     void *payload = obtener_payload(socket);
       if(payload == NULL) return false;

        int offset = 0;

       // Obtenemos los datos (hace malloc adentro)
        x->a = obtener_un_entero(payload, &offset);
        x->b = obtener_un_string(payload, &offset);
   
       destruir_payload(payload);
   
       return true;


    return true;


}





//----------------------------------------------------------------------IO MENSAJES------------------------------------------------

//----------------------SLEEP-----------------------------------


bool recv_sleep(int socket_cliente,int *pid, int *tiempo_de_espera){

    void *payload = obtener_payload(socket_cliente);
    if(payload == NULL) return false;

    int offset = 0;

    *pid = obtener_un_entero(payload,&offset);
    *tiempo_de_espera = obtener_un_entero(payload,&offset);

    destruir_payload(payload);

    return true;
}

bool send_sleep(int socket, int pid, int tiempo_de_espera){
    t_paquete* paquete = crear_paquete(SLEEP);

    agregar_a_paquete(paquete, &pid, sizeof(int));
    agregar_a_paquete(paquete,&tiempo_de_espera,sizeof(int));

    return enviar_paquete(paquete,socket);
}

//----------------------STDOUT-----------------------------------

bool recv_stdout(int socket,int *pid,char **mensaje){
    void *payload = obtener_payload(socket);
    if(payload == NULL) return false;

    int offset = 0;

    *pid = obtener_un_entero(payload,&offset);
    *mensaje = obtener_un_string(payload,&offset);

    destruir_payload(payload);

    return true;
}


bool send_stdout(int socket, int pid, char*mensaje){

    t_paquete *paquete = crear_paquete(STDOUT);

    agregar_a_paquete(paquete, &pid, sizeof(int));
    agregar_a_paquete(paquete, mensaje, strlen(mensaje) + 1);;

    return enviar_paquete(paquete,socket);

}


//---------------------STDIN------------------------

bool recv_stdin(int socket, int *pid,int *cant_bytes){
    void *payload = obtener_payload(socket);
    if(payload == NULL) return false;

    int offset=0;

    *pid = obtener_un_entero(payload,&offset);
    *cant_bytes = obtener_un_entero(payload, &offset);

    destruir_payload(payload);

    return true;
}


bool send_stdin(int socket, int pid, int cant_bytes){
    t_paquete * paquete = crear_paquete(STDIN);

    agregar_a_paquete(paquete,&pid,sizeof(int));
    agregar_a_paquete(paquete,&cant_bytes,sizeof(int));

    return enviar_paquete(paquete,socket);
}


bool recv_mensaje_stdin(int socket, int *pid,char **mensaje_enviar){
    void *payload = obtener_payload(socket);
    if(payload == NULL) return false;

    int offset=0;

    *pid = obtener_un_entero(payload,&offset);
    *mensaje_enviar = obtener_un_string(payload, &offset);

    destruir_payload(payload);

    return true;
}

bool send_mensaje_stdin(int socket, int pid, char* mensaje_enviar){
    t_paquete * paquete = crear_paquete(MENSAJE_STDIN);

    agregar_a_paquete(paquete,&pid,sizeof(int));
    agregar_a_paquete(paquete,mensaje_enviar, strlen(mensaje_enviar) +1 );

    return enviar_paquete(paquete,socket);

}


//-------------FIN DE IO-------------
bool recv_fin_io(int socket, int *pid){
    void *payload = obtener_payload(socket);
    if(payload == NULL) return false;

    int offset = 0;

    *pid = obtener_un_entero(payload,&offset);


    destruir_payload(payload);

    return true;
}


bool send_fin_io(int socket, int pid){
    t_paquete *paquete = crear_paquete(FIN_IO);

    agregar_a_paquete(paquete,&pid,sizeof(int));

    return enviar_paquete(paquete,socket);
}


/*--------------------------MENSAJE ENTRE KERNEL MEMORY Y LARGO PLAZO---------------*/
bool recv_blue_screen(int socket, int *valor_fin){
    
    op_code codp = obtener_op_code(socket);

    if(codp != BLUE_SCREEN) return false;

    void *payload = obtener_payload(socket);
    if(payload == NULL) return false;

    int offset = 0;

    *valor_fin = obtener_un_entero(payload,&offset);


    destruir_payload(payload);

    return true;
}


bool send_blue_screen(int socket, int valor_fin){
    t_paquete *paquete = crear_paquete(BLUE_SCREEN);

    agregar_a_paquete(paquete,&valor_fin,sizeof(int));

    return enviar_paquete(paquete,socket);
}


/*---------------------------MENSAJES ENTRE CORTO PLAZO Y KERNEL MEMORY-------------*/


bool send_init_proc(int socket, int pid, char* path){

    t_paquete *paquete = crear_paquete(INIT_PROC);

    agregar_a_paquete(paquete,&pid,sizeof(int));
    agregar_a_paquete(paquete,path,strlen(path) + 1);

    return enviar_paquete(paquete,socket);

}

bool recv_init_proc(int socket, int *pid, char**path){
    void *payload = obtener_payload(socket);
    if(payload == NULL) return false;

    int offset=0;

    *pid = obtener_un_entero(payload,&offset);
    *path = obtener_un_string(payload, &offset);

    destruir_payload(payload);

    return true;
}


bool recv_proceso_creado(int socket ,int *resultado_segmento){
    op_code codp = obtener_op_code(socket);

    if(codp != PROC_INIT) return false;

    void *payload = obtener_payload(socket);
    if(payload == NULL) return false;

    int offset=0;

    *resultado_segmento = obtener_un_entero(payload,&offset);
    

    destruir_payload(payload);
    
    return true;
}


bool send_proceso_creado(int socket, int resultado_segmento){
    t_paquete *paquete = crear_paquete(PROC_INIT);

    agregar_a_paquete(paquete,&resultado_segmento,sizeof(int));


    return enviar_paquete(paquete,socket);
}


char *pedir_datos(int socket, int pid, int direccion_logica, int tamanio_a_leer){

    char *dato_memoria;

    send_pedir_dato_memoria(socket,pid,direccion_logica,tamanio_a_leer);

    recv_dato_memoria_encontrado(socket, &dato_memoria);


    return dato_memoria;

}


bool recv_pedir_dato_memoria(int socket, int *pid, int *direccion_logica, int *tamanio_a_leer){
    
    void *payload = obtener_payload(socket);
    if(payload == NULL) return false;

    int offset = 0;

    
    *pid = obtener_un_entero(payload,&offset);
    *direccion_logica = obtener_un_entero(payload,&offset);
    *tamanio_a_leer = obtener_un_entero(payload,&offset);

    destruir_payload(payload);

    return true;
}


bool send_pedir_dato_memoria(int socket, int pid, int direccion_logica, int tamanio_a_leer){

    t_paquete *paquete = crear_paquete(PEDIR_DATOS);

    agregar_a_paquete(paquete,&pid,sizeof(int));
    agregar_a_paquete(paquete,&direccion_logica,sizeof(int));
    agregar_a_paquete(paquete,&tamanio_a_leer,sizeof(int));


    return enviar_paquete(paquete,socket);
}


bool recv_dato_memoria_encontrado(int socket, char** dato_memoria){

    op_code codp = obtener_op_code(socket);

    if(codp != DATO_ENVIADO) return false;


    void *payload = obtener_payload(socket);
    if(payload == NULL) return false;

    int offset = 0;

    
    *dato_memoria = obtener_un_string(payload,&offset);


    return true;

}

bool send_dato_memoria_encontrado(int socket, char* dato_memoria){

    t_paquete *paquete = crear_paquete(DATO_ENVIADO);

    agregar_a_paquete(paquete,dato_memoria,strlen(dato_memoria)+1);

    return enviar_paquete(paquete,socket);

}

bool recv_datos_guardar_en_kernel_memory(int socket,int *pid,int *direccion_logica,char **dato_memoria){

    void *payload = obtener_payload(socket);
    if(payload == NULL) return false;

    int offset = 0;

    
    *dato_memoria = obtener_un_string(payload,&offset);


    return true;
}


bool send_datos_guardar_en_kernel_memory(int socket,int pid,int direccion_logica,char *dato_memoria){
    t_paquete *paquete = crear_paquete(GUARDAR_DATOS);

    agregar_a_paquete(paquete,dato_memoria,strlen(dato_memoria)+1);

    return enviar_paquete(paquete,socket);
}


bool recv_liberar_estructuras(int socket, int *pid){

    void *payload = obtener_payload(socket);
    if(payload == NULL) return false;

    int offset = 0;

    *pid = obtener_un_entero(payload,&offset);

    destruir_payload(payload);

    return true;

}


bool send_liberar_estructuras(int socket, int pid){

    t_paquete *paquete = crear_paquete(EXIT_PROC);

    agregar_a_paquete(paquete,&pid,sizeof(int));

    return enviar_paquete(paquete,socket);

    return true;

}




int solicitar_memoria(int socket, int pid , int tamanio_registro){

    int direccion_registro;

    send_allocar_memoria(socket, pid, tamanio_registro);

    recv_registro_alloqueado_en_memoria(socket, &direccion_registro);

    return direccion_registro;    

}

bool send_allocar_memoria(int socket, int pid, int tamanio_registro){

    t_paquete *paquete = crear_paquete(MEM_ALLOC);


    agregar_a_paquete(paquete,&pid,sizeof(int));
    agregar_a_paquete(paquete,&tamanio_registro,sizeof(int));


    return enviar_paquete(paquete,socket);    

}

bool recv_allocar_memoria(int socket, int *pid, int *tamanio_registro){
    void *payload = obtener_payload(socket);
    if(payload == NULL) return false;

    int offset = 0;

    
    *pid = obtener_un_entero(payload,&offset);
    *tamanio_registro = obtener_un_entero(payload,&offset);


    destruir_payload(payload);

    return true;

}



bool send_registro_alloqueado_en_memoria(int socket, int pid, int direccion_registro){

    t_paquete *paquete = crear_paquete(MEM_ALLOC_OK);

    agregar_a_paquete(paquete,&direccion_registro,sizeof(int));


    return enviar_paquete(paquete,socket);    

}



bool recv_registro_alloqueado_en_memoria(int socket, int *direccion_registro){
    
    op_code codp = obtener_op_code(socket);
    if(codp != MEM_ALLOC_OK) return false;

    void *payload = obtener_payload(socket);
    if(payload == NULL) return false;

    int offset = 0;

    
    *direccion_registro = obtener_un_entero(payload,&offset);


    destruir_payload(payload);

    return true;

}

bool recv_liberar_espacio_en_memoria(int socket,int *pid,int *direccion_logica_a_liberar){


    void *payload = obtener_payload(socket);
    if(payload == NULL) return false;

    int offset = 0;

    
    *pid = obtener_un_entero(payload,&offset);
    *direccion_logica_a_liberar = obtener_un_entero(payload,&offset);


    destruir_payload(payload);

    return true;
}


bool send_liberar_espacio_en_memoria(int socket,int pid,int direccion_logica_a_liberar){
    
    t_paquete *paquete = crear_paquete(MEM_FREE);

    agregar_a_paquete(paquete,&pid,sizeof(int));
    agregar_a_paquete(paquete,&direccion_logica_a_liberar,sizeof(int));


    return enviar_paquete(paquete,socket);    
}





/*------------------------------MENSAJES ENTRE CORTO PLAZO Y CPU----------------*/
bool send_executar_proceso_en_cpu(int socket, int pid){
    
    t_paquete *paquete = crear_paquete(EXECUTE_PROC);


    agregar_a_paquete(paquete,&pid,sizeof(int));


    return enviar_paquete(paquete,socket);
}


bool recv_executar_proceso_en_cpu(int socket, int* pid){
    void *payload = obtener_payload(socket);
    if(payload == NULL) return false;

    int offset = 0;

    
    *pid = obtener_un_entero(payload,&offset);


    destruir_payload(payload);

    return true;

}


bool recv_sleep_cpu(int socket, int *pid ,int *tiempo_durmiendo){
    void *payload = obtener_payload(socket);
    if(payload == NULL) return false;

    int offset = 0;

    *pid = obtener_un_entero(payload,&offset);
    *tiempo_durmiendo = obtener_un_entero(payload,&offset);


    destruir_payload(payload);

    return true;

}

bool send_sleep_cpu(int socket, int pid ,int tiempo_durmiendo){
        
    t_paquete *paquete = crear_paquete(SLEEP);

    agregar_a_paquete(paquete,&pid,sizeof(int));
    agregar_a_paquete(paquete,&tiempo_durmiendo,sizeof(int));
    

    return enviar_paquete(paquete,socket);
}


bool recv_stdin_o_stdout_cpu(int socket, int *pid ,int *tamanio_a_leer, int *direccion_logica){
    void *payload = obtener_payload(socket);
    if(payload == NULL) return false;

    int offset = 0;

    *pid = obtener_un_entero(payload,&offset);
    *tamanio_a_leer = obtener_un_entero(payload,&offset);
    *direccion_logica = obtener_un_entero(payload,&offset);

    destruir_payload(payload);

    return true;


}


bool send_stdin_o_stdout_cpu(int socket, op_code handshake ,int pid ,int tamanio_a_leer, int direccion_logica){
    t_paquete *paquete = crear_paquete(handshake);

    agregar_a_paquete(paquete,&pid,sizeof(int));
    agregar_a_paquete(paquete,&tamanio_a_leer,sizeof(int));
    agregar_a_paquete(paquete,&direccion_logica,sizeof(int));


    return enviar_paquete(paquete,socket);
}


bool recv_exit_cpu(int socket, int *pid){

    void *payload = obtener_payload(socket);
    if(payload == NULL) return false;

    int offset = 0;

    *pid = obtener_un_entero(payload,&offset);

    destruir_payload(payload);

    return true;

    
}

bool send_exit_cpu(int socket, int pid){
    
    t_paquete *paquete = crear_paquete(EXIT_PROC);

    agregar_a_paquete(paquete,&pid,sizeof(int));

    return enviar_paquete(paquete,socket);
}

bool recv_mutex_cpu(int socket, int *pid, char **nombre_mutex){
    void *payload = obtener_payload(socket);
    if(payload == NULL) return false;

    int offset = 0;

    *pid = obtener_un_entero(payload,&offset);
    *nombre_mutex = obtener_un_string(payload,&offset);

    destruir_payload(payload);

    return true;
}

bool send_mutex_cpu(int socket, int pid, char *nombre_mutex, op_code handshake){
        
    t_paquete *paquete = crear_paquete(handshake);

    agregar_a_paquete(paquete,&pid,sizeof(int));
    agregar_a_paquete(paquete,nombre_mutex,strlen(nombre_mutex)+1);

    return enviar_paquete(paquete,socket);
}

bool recv_mutex_create_cpu(int socket, int *pid, char **nombre_mutex){
    return recv_mutex_cpu(socket, pid, nombre_mutex);
}


bool send_mutex_create_cpu(int socket, int pid, char *nombre_mutex){
    return send_mutex_cpu(socket, pid, nombre_mutex, MUTEX_CREATE);
}


bool recv_mutex_lock_cpu(int socket, int *pid, char **nombre_mutex){
    return recv_mutex_cpu(socket, pid, nombre_mutex);
}

bool send_mutex_lock_cpu(int socket, int pid, char *nombre_mutex){
    return send_mutex_cpu(socket, pid, nombre_mutex, MUTEX_LOCK);
}


bool recv_mutex_unlock_cpu(int socket, int *pid, char **nombre_mutex){
    return recv_mutex_cpu(socket, pid, nombre_mutex);
}

bool send_mutex_unlock_cpu(int socket, int pid, char *nombre_mutex){
    return send_mutex_cpu(socket, pid, nombre_mutex, MUTEX_UNLOCK);
}


bool recv_new_process_cpu(int socket, char** path, int *prioridad){

    void *payload = obtener_payload(socket);
    if(payload == NULL) return false;

    int offset = 0;

    *path = obtener_un_string(payload,&offset);
    *prioridad = obtener_un_entero(payload,&offset);

    destruir_payload(payload);

    return true;

}


bool send_new_process_cpu(int socket, char *path, int prioridad){
    
    t_paquete *paquete = crear_paquete(INIT_PROC);

    agregar_a_paquete(paquete,path,strlen(path)+1);
    agregar_a_paquete(paquete,&prioridad,sizeof(int));
    

    return enviar_paquete(paquete,socket);
}


bool recv_mem_alloc_cpu(int socket,int *pid,int *tamanio_registro){
    
    void *payload = obtener_payload(socket);
    if(payload == NULL) return false;

    int offset = 0;

    *pid = obtener_un_entero(payload,&offset);
    *tamanio_registro = obtener_un_entero(payload,&offset);

    destruir_payload(payload);

    return true;
}

bool send_mem_alloc_cpu(int socket, int pid, int tamanio_registro){
    
    t_paquete *paquete = crear_paquete(MEM_ALLOC);

    agregar_a_paquete(paquete,&pid,sizeof(int));
    agregar_a_paquete(paquete,&tamanio_registro,sizeof(int));
    

    return enviar_paquete(paquete,socket);
}


bool send_mem_alloqueada_cpu(int socket, int pid,int direccion_logica_nuevo_registro){

    t_paquete *paquete = crear_paquete(MEM_ALLOC_OK);

    agregar_a_paquete(paquete,&pid,sizeof(int));
    agregar_a_paquete(paquete,&direccion_logica_nuevo_registro,sizeof(int));
    

    return enviar_paquete(paquete,socket);

}

bool recv_mem_alloqueada_cpu(int socket,int *pid,int *direccion_logica_nuevo_registro){
    
    void *payload = obtener_payload(socket);
    if(payload == NULL) return false;

    int offset = 0;

    *pid = obtener_un_entero(payload,&offset);
    *direccion_logica_nuevo_registro = obtener_un_entero(payload,&offset);

    destruir_payload(payload);

    return true;
}



bool send_mem_free_cpu(int socket,int pid,int direccion_logica_a_liberar){

    t_paquete *paquete = crear_paquete(MEM_FREE);

    agregar_a_paquete(paquete,&pid,sizeof(int));
    agregar_a_paquete(paquete,&direccion_logica_a_liberar,sizeof(int));
    

    return enviar_paquete(paquete,socket);
}


bool recv_mem_free_cpu(int socket,int *pid,int *direccion_logica_a_liberar){

    void *payload = obtener_payload(socket);
    if(payload == NULL) return false;

    int offset = 0;

    *pid = obtener_un_entero(payload,&offset);
    *direccion_logica_a_liberar = obtener_un_entero(payload,&offset);

    destruir_payload(payload);

    return true;
}

