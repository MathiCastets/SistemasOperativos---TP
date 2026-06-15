#ifndef PCB_H_
#define PCB_H_

#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

typedef enum {
    NEW,
    READY,
    EXEC,
    EXIT,
    BLOCK,
    SUSP_BLOCK,
    SUSP_READY
} estado_proceso;

typedef struct {
    int pid;
    estado_proceso estado;
    int prioridad;
    int temp_prioridad; //campo utilizado como prioridad temporal para cuando la hereda de otro proceso
    int fd_cpu;         // socket de la CPU que lo ejecuta (-1 si no está en EXEC)
    char* path_proceso; // path al archivo de pseudocódigo
    long tiempo_en_suspension; // timestamp (ms) de cuando entró a SUSP-BLOCK, para el mediano plazo
    int direccion_fisica; //Para la stdin y stdout
    bool ya_esta_inicializado;
} t_pcb;


t_pcb* pcb_crear(int pid, char* path, int prioridad);
void   pcb_destruir(t_pcb* pcb);
char*  estado_a_string(estado_proceso estado);

#endif
