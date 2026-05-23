#include "../include/serverEscucha.h"

// PROCESO
typedef struct {
    uint32_t pid;
    t_pcb pcb;                 
    char* path_instrucciones; 
} t_proceso;


// PCB, Contiene los registros físicos Y la tabla de gestión de memoria
typedef struct {
    uint32_t pc;
    uint8_t ax, bx, cx, dx;
    uint32_t eax, ebx, ecx, edx;
    uint32_t si, di;
    t_list* segmentos; // La tabla de segmentos va acá adentro
} t_pcb;

// SEGMENTO
typedef struct {
    uint32_t id_segmento;
    uint32_t base; //direccion fisica donde comienza a almacenarse este segmento
    uint32_t limite; // tamaño en bytes que ocupa
} t_segmento;


