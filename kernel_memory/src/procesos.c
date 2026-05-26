#include "../include/procesos.h"

 // Al ponerle 'static', la variable se vuelve PRIVADA de este archivo.
// Nadie desde afuera puede tocar la lista directamente.
static t_list* lista_procesos = NULL;

pthread_mutex_t mutex_lista_procesos;

void inicializar_lista_procesos() {
    lista_procesos = list_create();
    
    // Inicializamos el mutex. El segundo parámetro (NULL) es para atributos por defecto.
    pthread_mutex_init(&mutex_lista_procesos, NULL);
    
    //log_info(logger, "Lista de procesos inicializada");
    //TODO: pedirle a GEMINI CLI que me cree un logger_kernel_memory.c y logger_kernel_memory.h, y mueva todo lo relacionado con el logger ahi, asi puedo usar loggera en cualquier modulo sin prolema solo incluyendo logger.h (de la misma forma que ya está config_kernel_memory.h)
}

void agregar_proceso_a_lista(t_proceso* nuevo_proceso) {
    // Tomamos el mutex (wait). Si otro hilo lo tiene, este hilo se bloquea acá hasta que se libere.
    pthread_mutex_lock(&mutex_lista_procesos);
    
    // ZONA CRÍTICA: solo un hilo a la vez puede ejecutar esta línea.
    list_add(lista_procesos, nuevo_proceso);
    
    // Liberamos el mutex (signal), dejando que otro hilo pueda entrar a la zona crítica.
    pthread_mutex_unlock(&mutex_lista_procesos);
}

t_proceso* crear_proceso(int pid, char* path_instrucciones) {
    t_proceso* proceso = malloc(sizeof(t_proceso));
    if (proceso == NULL) return NULL;

    proceso->pid = pid;
    proceso->path_instrucciones = strdup(path_instrucciones);
    if (proceso->path_instrucciones == NULL) {
        free(proceso);
        return NULL;
    }
    
    t_contexto* contexto = crear_contexto(pid);
    if (contexto == NULL) {
        free(proceso->path_instrucciones);
        free(proceso);
        return NULL;
    }

    proceso->contexto = *contexto; 
    free(contexto); // Liberamos el puntero auxiliar para evitar fugas de memoria, ya que la estructura se copió por valor
    return proceso;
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

