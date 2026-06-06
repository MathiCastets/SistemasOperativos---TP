#include <stdlib.h>
#include <string.h>
#include "../../utils/src/utils/protocolos.h"
#include "procesos.h" 
#include <stdbool.h>

bool suspender_proceso_swap(int socket_swap, t_proceso* proceso, int nro_bloque) {
    
    int block_size = 64;

    void* datos = calloc(1, block_size);
    memcpy(datos, proceso->memoria, proceso->tamanio_memoria);

    if (!send_escribir_bloque_swap(socket_swap, nro_bloque, datos, block_size)) {
        free(datos);
        return false;
    }

    if (!recv_escritura_swap_ok(socket_swap)) {
        free(datos);
        return false;
    }

    free(datos);
    return true;
}

bool recuperar_proceso_swap(int socket_swap, t_proceso* proceso, int nro_bloque) {
    void* buffer = malloc(proceso->tamanio_memoria);

    // Pido el bloque a SWAP
    if (!send_leer_bloque_swap(socket_swap, nro_bloque)) {
        free(buffer);
        return false;
    }

    if (!recv_bloque_swap_leido(socket_swap, &buffer)) {
        free(buffer);
        return false;
    }

    // Copia los datos al proceso
    memcpy(proceso->memoria, buffer, proceso->tamanio_memoria);

    free(buffer);
    return true;
}