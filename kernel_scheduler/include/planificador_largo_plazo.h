#ifndef PLANIFICADOR_LARGO_PLAZO
#define PLANIFICADOR_LARGO_PLAZO

#include <commons/log.h>
#include "colas_estado.h"
#include <utils/protocolos.h>
#include <unistd.h>
#include "iniciar_modulos.h"

typedef struct{
    t_log*logger;

}args_planificador_largo_plazo;


void *planificador_largo_plazo(void *args);
void *atencion_notificaciones(void *args);
void finalizar_procesos();
void vaciar_y_finalizar_cola(t_list* cola);

#endif