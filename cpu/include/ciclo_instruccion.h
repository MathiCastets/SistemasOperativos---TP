#ifndef CICLO_INSTRUCCION_H_
#define CICLO_INSTRUCCION_H_

#include <commons/log.h>
#include <commons/string.h>
#include <stdlib.h>
#include <stdint.h>

typedef struct {
    uint32_t pc; // Program Counter
    // Registros de 1 byte
    uint8_t ax;
    uint8_t bx;
    uint8_t cx;
    uint8_t dx;
    // Registros de 4 bytes
    uint32_t eax;
    uint32_t ebx;
    uint32_t ecx;
    uint32_t edx;
    uint32_t si;
    uint32_t di;
} t_contexto;

void iniciar_ciclo_instruccion(int socket_ks, int socket_km, t_log* logger);

#endif