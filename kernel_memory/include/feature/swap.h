#ifndef SWAP_H_
#define SWAP_H_

#include <stdlib.h>
#include <string.h>
#include "../../utils/src/utils/protocolos.h"
#include "../procesos.h" 
#include <stdbool.h>

/* Funciones para comunicarse con SWAP */

// Suspende un proceso y lo guarda en SWAP
bool suspender_proceso_swap(int socket_swap, t_proceso* proceso, int nro_bloque);

// Recupera un proceso desde SWAP
bool recuperar_proceso_swap(int socket_swap, t_proceso* proceso, int nro_bloque);



#endif