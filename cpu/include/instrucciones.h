#ifndef INSTRUCCIONES_H_
#define INSTRUCCIONES_H_

#include <string.h>
#include <stdbool.h>
#include <stdlib.h>
#include <commons/log.h>
#include "ciclo_instruccion.h"

bool procesar_instruccion(t_log* logger, char* operacion, char** instruccion_separada, t_contexto* contexto);
uint32_t leer_registro(t_contexto* contexto, char* nombre_registro);
void escribir_registro(t_contexto* contexto, char* nombre_registro, u_int32_t valor);

#endif