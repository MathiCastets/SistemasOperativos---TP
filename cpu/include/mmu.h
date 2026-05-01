#ifndef MMU_H_
#define MMU_H_

#include <stdint.h>
#include <math.h>
#include <commons/log.h>
#include <utils/contexto.h> //Archivo con la estrucutra del Registro

uint32_t traducir_direccion(uint32_t dir_logica, int tam_a_leer, t_contexto* contexto, int tam_max_segmento, t_log* logger);

#endif