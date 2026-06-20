#include "../include/mmu.h"
#include <utils/protocolos.h>
#include <utils/sockets.h>
#include <math.h>

bool traducir_direccion(uint32_t dir_logica, int tam_a_leer, t_contexto* contexto, t_log* logger, uint32_t* dir_fisica_final){
    
    //Traducir direccion logica
    uint32_t num_segmento = dir_logica / tam_max_segmento_global;
    uint32_t desplazamiento_segmento = dir_logica % tam_max_segmento_global;

    t_segmento* segmento_encontrado = NULL;

    //Busca el segmento en la tabla de segmentos del contexto
    for(int i = 0; i < list_size(contexto->tabla_segmentos); i++) {
            t_segmento* seg = list_get(contexto->tabla_segmentos, i);
            if(seg->id_segmento == num_segmento) {
                segmento_encontrado = seg;
                break;
            }
    }

    //Control de error: el proceso intento acceder a un segmento que no tiene
    if (segmento_encontrado == NULL) {
            log_error(logger, "MMU: El segmento %u no existe en la tabla", num_segmento);
            return false;
    }

    //Control de error: limite de segmento rebasado
    if((segmento_encontrado->base + desplazamiento_segmento + tam_a_leer) > segmento_encontrado->limite){
        log_error(logger, "MMU: Segmentation Fault - dir. logica %u (Seg: %u)", dir_logica, num_segmento);
        return false;
    }

    //Calculomos direccion fisica final
    uint32_t dir_fisica = segmento_encontrado->base + desplazamiento_segmento;
    log_info(logger, "MMU: Dir. Logica: %u traducida a la Dir. Fisica: %u", dir_logica, dir_fisica);

    *dir_fisica_final = dir_fisica;
    return true;
}

t_list* conexiones_sticks = NULL;

typedef struct {
    uint32_t id;
    int socket_fd;
} t_conexion_stick_cache;

int obtener_socket_stick(uint32_t id, char* ip, char* puerto, t_log* logger) {
    if (conexiones_sticks == NULL) {
        conexiones_sticks = list_create();
    }
    
    for(int i = 0; i < list_size(conexiones_sticks); i++) {
        t_conexion_stick_cache* conn = list_get(conexiones_sticks, i);
        if (conn->id == id) {
            return conn->socket_fd;
        }
    }
    
    log_info(logger, "Creando nueva conexión con MS ID %u en %s:%s", id, ip, puerto);
    int nuevo_socket = crear_conexion(logger, "Memory Stick", ip, puerto);
    if (nuevo_socket != -1) {
        extern char* id_cpu_global;
        send_mensajeConexion(nuevo_socket, id_cpu_global);
        
        t_conexion_stick_cache* nueva_conn = malloc(sizeof(t_conexion_stick_cache));
        nueva_conn->id = id;
        nueva_conn->socket_fd = nuevo_socket;
        list_add(conexiones_sticks, nueva_conn);
    }
    return nuevo_socket;
}

void liberar_stick_info(void* element) {
    t_stick_info* info = (t_stick_info*)element;
    free(info->ip);
    free(info->puerto);
    free(info);
}

bool mmu_leer(uint32_t pid, uint32_t dir_logica, uint32_t tam, void* destino, t_contexto* contexto, t_log* logger, int socket_km) {
    uint32_t dir_fisica_global;

    if(!traducir_direccion(dir_logica, tam, contexto, logger, &dir_fisica_global)){
        return false; //Error de segmentacion
    }

    if (!send_resolver_direccion_fisica(socket_km, dir_fisica_global, tam)) return false;

    t_list* sticks_involucrados;
    if (!recv_respuesta_resolver_direccion_fisica(socket_km, &sticks_involucrados)) return false;

    uint32_t bytes_leidos = 0;
    while(bytes_leidos < tam){
        uint32_t offset_local;
        t_stick_info *memstick = NULL;

        for (int i=0; i<list_size(sticks_involucrados); i++) {
            t_stick_info* stick = list_get(sticks_involucrados, i);
            if (dir_fisica_global + bytes_leidos >= stick->base_fisica && dir_fisica_global + bytes_leidos < stick->limite_fisico) {
                memstick = stick;
                offset_local = dir_fisica_global + bytes_leidos - stick->base_fisica;
                break;
            }
        }

        if(memstick == NULL){   
            log_error(logger, "MMU: Error - La dir. fisica %u esta fuera de rango", dir_fisica_global+bytes_leidos);
            list_destroy_and_destroy_elements(sticks_involucrados, liberar_stick_info);
            return false;
        }

        uint32_t max_en_este_stick = (memstick->limite_fisico - memstick->base_fisica) - offset_local;
        uint32_t a_leer = fmin(tam-bytes_leidos, max_en_este_stick);

        int stick_socket = obtener_socket_stick(memstick->id, memstick->ip, memstick->puerto, logger);
        if (stick_socket == -1) {
            list_destroy_and_destroy_elements(sticks_involucrados, liberar_stick_info);
            return false;
        }

        if(!send_mem_stick_read(stick_socket, offset_local, a_leer)) {
            list_destroy_and_destroy_elements(sticks_involucrados, liberar_stick_info);
            return false;
        }

        void* content = NULL;
        int tam_leido;
        if(!recv_mem_stick_read_ok(stick_socket, &content, &tam_leido)) {
            list_destroy_and_destroy_elements(sticks_involucrados, liberar_stick_info);
            return false;
        }
        memcpy(destino+bytes_leidos, content, a_leer);
        free(content);

        bytes_leidos += a_leer;
    }

    list_destroy_and_destroy_elements(sticks_involucrados, liberar_stick_info);

    uint32_t valor_leido = 0;
    if(tam <= 4) memcpy(&valor_leido, destino, tam);
    log_info(logger, "PID: %u - Acción: LEER - Dirección Física: %u - Valor: %u", pid, dir_fisica_global, valor_leido);
    return true;
}

bool mmu_escribir(uint32_t pid, uint32_t dir_logica, uint32_t tam, void* origen, t_contexto* contexto, t_log* logger, int socket_km){
    uint32_t dir_fisica_global;

    if(!traducir_direccion(dir_logica, tam, contexto, logger, &dir_fisica_global)){
        return false;
    }

    if (!send_resolver_direccion_fisica(socket_km, dir_fisica_global, tam)) return false;

    t_list* sticks_involucrados;
    if (!recv_respuesta_resolver_direccion_fisica(socket_km, &sticks_involucrados)) return false;

    uint32_t bytes_escritos = 0;
    while(bytes_escritos < tam){
        uint32_t offset_local;
        t_stick_info* memstick = NULL;

        for (int i=0; i<list_size(sticks_involucrados); i++) {
            t_stick_info* stick = list_get(sticks_involucrados, i);
            if (dir_fisica_global + bytes_escritos >= stick->base_fisica && dir_fisica_global + bytes_escritos < stick->limite_fisico) {
                memstick = stick;
                offset_local = dir_fisica_global + bytes_escritos - stick->base_fisica;
                break;
            }
        }

        if(memstick == NULL) {
            log_error(logger, "MMU: Error - La dir. fisica %u esta fuera de rango", dir_fisica_global+bytes_escritos);
            list_destroy_and_destroy_elements(sticks_involucrados, liberar_stick_info);
            return false;
        }

        uint32_t max_en_este_stick = (memstick->limite_fisico - memstick->base_fisica) - offset_local;
        uint32_t a_escribir = fmin(tam-bytes_escritos, max_en_este_stick);

        int stick_socket = obtener_socket_stick(memstick->id, memstick->ip, memstick->puerto, logger);
        if (stick_socket == -1) {
            list_destroy_and_destroy_elements(sticks_involucrados, liberar_stick_info);
            return false;
        }

        if(!send_mem_stick_write(stick_socket, offset_local, origen+bytes_escritos, a_escribir)) {
            list_destroy_and_destroy_elements(sticks_involucrados, liberar_stick_info);
            return false;
        }

        //Checkeo del resultado de la escritura en el ms
        if(!recv_mem_stick_write_ok(stick_socket)){
            log_error(logger, "MMU: Error al escribir en el Memory Stick");
            list_destroy_and_destroy_elements(sticks_involucrados, liberar_stick_info);
            return false;
        }

        bytes_escritos += a_escribir;
    }

    list_destroy_and_destroy_elements(sticks_involucrados, liberar_stick_info);

    uint32_t valor_escrito = 0;
    if(tam <= 4) memcpy(&valor_escrito, origen, tam);
    log_info(logger, "PID: %u - Acción: ESCRIBIR - Dirección Física: %u - Valor: %u", pid, dir_fisica_global, valor_escrito);
    return true;
}