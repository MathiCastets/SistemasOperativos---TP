#ifndef PLANIFICADOR_LARGO_PLAZO
#define PLANIFICADOR_LARGO_PLAZO

#include <commons/log.h>
#include "colas_estado.h"

typedef struct{
    t_log*logger;

}args_planificador_largo_plazo;


void *planificador_largo_plazo(void *args);

#endif