#include "../include/procesos.h"


int crear_proceso(int pid, char* path_instrucciones) {
    t_proceso* proceso = malloc(sizeof(t_proceso));
    if (proceso == NULL) return -1;

    proceso->pid = pid;
    proceso->path_instrucciones = strdup(path_instrucciones);
    if (proceso->path_instrucciones == NULL) {
        free(proceso);
        return -1;
    }
    
    t_contexto* contexto = crear_contexto(pid);
    if (contexto == NULL) {
        free(proceso->path_instrucciones);
        free(proceso);
        return -1;
    }

    proceso->contexto = *contexto; 
    free(contexto); // Liberamos el puntero auxiliar para evitar fugas de memoria, ya que la estructura se copió por valor
    return 0;
}

t_contexto* crear_contexto(int pid) {
    t_contexto* contexto = malloc(sizeof(t_contexto));
    contexto->pid = pid;
    contexto->pc = 0;
    contexto->ax = contexto->bx = contexto->cx = contexto->dx = 0;
    contexto->eax = contexto->ebx = contexto->ecx = contexto->edx = 0;
    contexto->si = contexto->di = 0;
    contexto->tabla_segmentos = list_create();
    return contexto;
}

