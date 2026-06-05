#ifndef GESTION_MEMORIA_H_
#define GESTION_MEMORIA_H_

#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <pthread.h>
#include <commons/log.h>
#include <commons/collections/list.h>
#include <commons/config.h>
#include <commons/string.h>
#include <utils/contexto.h>
#include "../include/logger_kernel_memory.h"
#include "procesos.h"


//extern uint64_t MEMORIA_REAL_TOTAL;


// MEMORY STICK
typedef struct {
    int id_stick;
    int tamanio;
} t_memory_stick;

void inicializar_lista_memory_stick();
void agregar_memory_stick_a_lista(t_memory_stick* nuevo_memory_stick);
void eliminar_memory_stick_de_lista(int id_stick);
t_memory_stick* crear_memory_stick(int tamanio);
int obtener_nuevo_id_memory_stick();
uint32_t obtener_MEMORIA_REAL_TOTAL();
char* leer_memoria_en_stick(int dir_fisica, int tamanio_a_leer);
char* escribir_memoria_en_stick(int dir_fisica, char* dato_a_guardar);
int mockCrearSegmento();
    
#endif
