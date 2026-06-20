#ifndef MMU_H_
#define MMU_H_

#include <stdint.h>
#include <stdbool.h>
#include <commons/log.h>
#include <utils/contexto.h> //Archivo con la estrucutra del Registro
#include <pthread.h>
#include <commons/collections/list.h>
#include <utils/protocolos.h>

// Declaramos que esta variable existe de forma global
extern int tam_max_segmento_global;

bool traducir_direccion(uint32_t dir_logica, int tam_a_leer, t_contexto* contexto, t_log* logger, uint32_t* dir_fisica_final);
bool mmu_leer(uint32_t pid, uint32_t dir_logica, uint32_t tam, void* destino, t_contexto* contexto, t_log* logger, int socket_km);
bool mmu_escribir(uint32_t pid, uint32_t dir_logica, uint32_t tam, void* origen, t_contexto* contexto, t_log* logger, int socket_km);

#endif