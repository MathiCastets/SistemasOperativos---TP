#ifndef CICLO_INSTRUCCION_H_
#define CICLO_INSTRUCCION_H_

#include <commons/log.h>
#include <commons/string.h>

typedef struct {
    uint32_t pc; // Program Counter
    //TODO 
    //Sumar los registros
} t_contexto;

void iniciar_ciclo_instruccion(int socket_ks, int socket_km, t_log* logger);

#endif