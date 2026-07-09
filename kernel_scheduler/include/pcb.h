#ifndef PCB_H_
#define PCB_H_

#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <commons/log.h>
#include <stdint.h>

typedef enum {
    NEW,
    READY,
    EXEC,
    EXIT,
    BLOCK,
    SUSP_BLOCK,
    SUSP_READY
} estado_proceso;

typedef struct t_pcb {
    int pid;
    estado_proceso estado;
    int prioridad; //prioridad inicial
    int temp_prioridad; // prioridad efectiva; puede cambiar temporalmente por herencia
    int fd_cpu;         // socket de la CPU que lo ejecuta (-1 si no está en EXEC)
    char* path_proceso; // path al archivo de pseudocódigo
    long tiempo_en_suspension; // timestamp (ms) de cuando entró a SUSP-BLOCK, para el mediano plazo
    int direccion_fisica; //Para la stdin y stdout
    bool ya_esta_inicializado;
    int tamanio_io; //para stdin/stdout
    uint64_t block_id;

    void (*set_temp_prioridad)(struct t_pcb* self, int nueva_prioridad, t_log* logger); //creamos un setter para la variable!
} t_pcb;


t_pcb* pcb_crear(int pid, char* path, int prioridad);
void   pcb_destruir(t_pcb* pcb);
char*  estado_a_string(estado_proceso estado);

#endif
