#include "../include/procesos.h"
#include "../include/gestion_memoria.h"
#include "../include/feature/swap.h"


 // Al ponerle 'static', la variable se vuelve PRIVADA de este archivo.
// Nadie desde afuera puede tocar la lista directamente.
static t_list* lista_procesos = NULL;

pthread_mutex_t mutex_lista_procesos;

static uint32_t pid_buscado;
static bool _proceso_tiene_pid(void* p) {
    return ((t_proceso*)p)->pid == pid_buscado;
}

void inicializar_lista_procesos() {
    lista_procesos = list_create();
    
    // Inicializamos el mutex. El segundo parámetro (NULL) es para atributos por defecto.
    pthread_mutex_init(&mutex_lista_procesos, NULL);
    
    log_info(logger, "Lista de procesos inicializada");
}

void agregar_proceso_a_lista(t_proceso* nuevo_proceso) {
    
    pthread_mutex_lock(&mutex_lista_procesos); // WAIT(mutex_lista_procesos);
    list_add(lista_procesos, nuevo_proceso);
    log_info(logger, "Proceso con PID %d agregado a la lista de procesos", nuevo_proceso->pid);
    pthread_mutex_unlock(&mutex_lista_procesos);  // SIGNAL(mutex_lista_procesos);
}

void eliminar_proceso_de_lista(uint32_t pid) {
    pthread_mutex_lock(&mutex_lista_procesos);
    pid_buscado = pid;
    t_proceso* proceso = list_remove_by_condition(lista_procesos, _proceso_tiene_pid);
    pthread_mutex_unlock(&mutex_lista_procesos);

    if (proceso != NULL) {
        for (int i = 0; i < list_size(proceso->contexto.tabla_segmentos); i++) {
            t_segmento* seg = list_get(proceso->contexto.tabla_segmentos, i);
            liberar_espacio_de_la_memoria(proceso->pid, seg->id_segmento);
        }

        liberar_swap_proceso(pid);

        list_destroy_and_destroy_elements(proceso->contexto.tabla_segmentos, free);
        pthread_mutex_destroy(&proceso->contexto.mutex_tabla_segmentos);
        free(proceso->path_instrucciones);
        free(proceso);
        log_info(logger, "## PID: %d - Estructuras del proceso liberadas", pid);
    }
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
    free(contexto); 
    return proceso;
}

t_contexto* crear_contexto(int pid) {
    t_contexto* contexto = malloc(sizeof(t_contexto));
    contexto->pid = pid;
    contexto->pc = 0;
    contexto->ax = contexto->bx = contexto->cx = contexto->dx = 0;
    contexto->eax = contexto->ebx = contexto->ecx = contexto->edx = 0;
    contexto->si = contexto->di = 0;
    inicializar_lista_segmentos(contexto);
    return contexto;
}


t_proceso* obtener_proceso_por_pid(uint32_t pid) {
    pthread_mutex_lock(&mutex_lista_procesos);
    pid_buscado = pid;
    t_proceso* proceso = list_find(lista_procesos, _proceso_tiene_pid);
    pthread_mutex_unlock(&mutex_lista_procesos);

    return proceso;
}

t_list* obtener_todos_los_procesos(void) {
    return lista_procesos;
}

char* obtener_siguiente_instruccion(uint32_t pid, uint32_t pc) {
    log_info(logger, "## PID: %d - Buscando instrucción del PC: %d", pid, pc);
    usleep(obtener_instruction_delay() * 1000); // delay de instruccion

    t_proceso* proceso = obtener_proceso_por_pid(pid);
    if (proceso == NULL) {
        log_error(logger, "Error: No se encontró el proceso con PID %d", pid);
        return strdup("EXIT");
    }

    char* path_archivo = proceso->path_instrucciones;
    char* full_path;
    if (string_ends_with(path_archivo, ".prc") || string_ends_with(path_archivo, ".txt")) {
        full_path = string_from_format("%s/%s", obtener_scripts_basepath(), path_archivo);
    } else {
        full_path = string_from_format("%s/%s.prc", obtener_scripts_basepath(), path_archivo);
        FILE* tmp_f = fopen(full_path, "r");
        if (!tmp_f) {
            free(full_path);
            full_path = string_from_format("%s/%s.txt", obtener_scripts_basepath(), path_archivo);
        } else {
            fclose(tmp_f);
        }
    }

    FILE* f = fopen(full_path, "r");
    if (!f) {
        log_error(logger, "Error: No se pudo abrir el archivo de pseudocodigo en la ruta %s", full_path);
        free(full_path);
        return strdup("EXIT");
    }
    free(full_path);
 
    char* line = NULL;
    size_t len = 0;
    uint32_t current_pc = 0;
    while (getline(&line, &len, f) != -1) {
        if (current_pc == pc) {
            line[strcspn(line, "\r\n")] = 0;
            fclose(f);
            return line;
        }
        current_pc++;
    }
    fclose(f);
    if (line) free(line);
    return strdup("EXIT");
}