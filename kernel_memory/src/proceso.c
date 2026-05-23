#include "../include/proceso.h"

//autogenerado por copilot, seguro está mal pero es una 1ra aproximacion
t_proceso* crear_proceso(uint32_t pid, t_contexto contexto, char* path_instrucciones) {
    t_proceso* proceso = malloc(sizeof(t_proceso));
    proceso->pid = pid;
    proceso->pcb = contexto;
    proceso->path_instrucciones = strdup(path_instrucciones);
    return proceso;
}
//segun eunciado, crear_proceso recibe solo PID y path_instrucciones. el contexto lo creo yo y se lo mando yo a scheduler

