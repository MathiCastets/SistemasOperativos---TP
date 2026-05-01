#ifndef CICLO_INSTRUCCION_H_
#define CICLO_INSTRUCCION_H_

#include <commons/log.h>
#include <commons/string.h>
#include <stdlib.h>
#include <utils/contexto.h> //Archivo con la estrucutra del Registro

void iniciar_ciclo_instruccion(int socket_ks, int socket_km, t_log* logger, int tam_max_segmento);

#endif