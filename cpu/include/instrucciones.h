#ifndef INSTRUCCIONES_H_
#define INSTRUCCIONES_H_

#include <string.h>
#include <stdbool.h>
#include <stdlib.h>
#include <commons/log.h>
#include "ciclo_instruccion.h"

bool procesar_instruccion(t_log* logger, char* operacion, char** parametros, t_contexto* contexto);

#endif