#include "../include/gestion_memoria.h"

// =========================================================
// VARIABLES Y ESTRUCTURAS PRIVADAS
// =========================================================

// Al ponerle 'static', la variable se vuelve PRIVADA de este archivo.
// Nadie desde afuera puede tocar la lista directamente.
static t_list* lista_memory_sticks = NULL;
static t_list* lista_bloques_de_memoria = NULL;
static int contador_id_memory_stick = 0; // Contador para asignar IDs únicos a cada memory stick

pthread_mutex_t mutex_lista_memory_sticks;
pthread_mutex_t mutex_lista_bloques_de_memoria;
pthread_mutex_t mutex_contador_id;

static int id_buscado;
static bool _memory_stick_tiene_id(void* ms) {
    return ((t_memory_stick*)ms)->id_stick == id_buscado;
}

static int tamanio_segmento_buscado;
static bool _es_bloque_libre_y_mayor_o_igual(void* b) {
    t_bloque_de_memoria* bloque = (t_bloque_de_memoria*)b;
    return bloque->tipo == LIBRE && calcular_tamanio_bloque(bloque) >= tamanio_segmento_buscado;
}

static void* _min_tamanio(void* b1, void* b2) {
    t_bloque_de_memoria* bloque1 = (t_bloque_de_memoria*)b1;
    t_bloque_de_memoria* bloque2 = (t_bloque_de_memoria*)b2;
    return calcular_tamanio_bloque(bloque1) <= calcular_tamanio_bloque(bloque2) ? bloque1 : bloque2;
}

static bool _es_bloque_libre(void* b) {
    t_bloque_de_memoria* bloque = (t_bloque_de_memoria*)b;
    return bloque->tipo == LIBRE;
}

static void* _max_tamanio(void* b1, void* b2) {
    t_bloque_de_memoria* bloque1 = (t_bloque_de_memoria*)b1;
    t_bloque_de_memoria* bloque2 = (t_bloque_de_memoria*)b2;
    return calcular_tamanio_bloque(bloque1) >= calcular_tamanio_bloque(bloque2) ? bloque1 : bloque2;
}

// =========================================================
// FUNCIONES DE INICIALIZACION
// =========================================================

void inicializar_lista_memory_stick() {
    lista_memory_sticks = list_create();
    pthread_mutex_init(&mutex_lista_memory_sticks, NULL);
    pthread_mutex_init(&mutex_contador_id, NULL);
    log_info(logger, "Lista de memory sticks inicializada");
}

void inicializar_lista_bloques_de_memoria() {
    lista_bloques_de_memoria = list_create();
    pthread_mutex_init(&mutex_lista_bloques_de_memoria, NULL);
    log_info(logger, "Lista de bloques de memoria inicializada");
}

// =========================================================
// FUNCIONES DE MEMORY STICKS
// =========================================================

t_memory_stick* crear_memory_stick(int tamanio) {
    t_memory_stick* nuevo_memory_stick = malloc(sizeof(t_memory_stick));
    nuevo_memory_stick->id_stick = obtener_nuevo_id_memory_stick();
    nuevo_memory_stick->tamanio = tamanio;
    return nuevo_memory_stick;
}

int obtener_nuevo_id_memory_stick() {
    int id;
    pthread_mutex_lock(&mutex_contador_id);
    id = contador_id_memory_stick;
    contador_id_memory_stick++; // Se incrementa para la próxima llamada
    pthread_mutex_unlock(&mutex_contador_id);
    return id;
}

void agregar_memory_stick_a_lista(t_memory_stick* nuevo_memory_stick) {
    pthread_mutex_lock(&mutex_lista_memory_sticks);
    list_add(lista_memory_sticks, nuevo_memory_stick);
    log_info(logger, "Memory Stick de %d bytes con ID %d agregado a la lista", nuevo_memory_stick->tamanio, nuevo_memory_stick->id_stick);
    pthread_mutex_unlock(&mutex_lista_memory_sticks);

    agregar_bloque_libre_a_lista(nuevo_memory_stick->tamanio);
    log_info(logger, "Tamaño actual de la memoria real: %d bytes", obtener_MEMORIA_REAL_TOTAL());
}

void eliminar_memory_stick_de_lista(int id_stick) {
    pthread_mutex_lock(&mutex_lista_memory_sticks);
    id_buscado = id_stick;
    t_memory_stick* memory_stick = list_remove_by_condition(lista_memory_sticks, _memory_stick_tiene_id);
    pthread_mutex_unlock(&mutex_lista_memory_sticks);

    if (memory_stick != NULL) {
        free(memory_stick);
        log_info(logger, "## Memory Stick con ID %d eliminada de la lista", id_stick);
        log_info(logger, "Tamaño actual de la memoria real: %d bytes", obtener_MEMORIA_REAL_TOTAL());
    }
}

uint32_t obtener_MEMORIA_REAL_TOTAL() {
    uint32_t total = 0;
    pthread_mutex_lock(&mutex_lista_memory_sticks);
    for(int i = 0; i < list_size(lista_memory_sticks); i++) {
        t_memory_stick* ms = list_get(lista_memory_sticks, i);
        total += ms->tamanio;
    }
    pthread_mutex_unlock(&mutex_lista_memory_sticks);
    return total;
}

char* leer_memoria_en_stick(int dir_fisica, int tamanio_a_leer) {
    return strdup("DATO_MOCK");
}

char* escribir_memoria_en_stick(int dir_fisica, char* dato_a_guardar) {
    return strdup("OK_MOCK");
}

// =========================================================
// FUNCIONES DE BLOQUES DE MEMORIA
// =========================================================

t_bloque_de_memoria* crear_bloque_memoria(t_tipo_bloque tipo_bloque, uint32_t base, uint32_t limite, int pid, int id_segmento) {
    t_bloque_de_memoria* bloque = malloc(sizeof(t_bloque_de_memoria));
    bloque->tipo = tipo_bloque;
    bloque->base = base;
    bloque->limite = limite;
    bloque->pid = pid; // No tiene PID porque está libre
    bloque->id_segmento = id_segmento; // No tiene ID de segmento porque está libre
    return bloque;
}

t_bloque_de_memoria* crear_bloque_memoria_libre(uint32_t base, uint32_t limite) {
    return crear_bloque_memoria(LIBRE, base, limite, -1, -1);
}

t_bloque_de_memoria* crear_bloque_memoria_ocupado(uint32_t base, uint32_t limite, int pid, int id_segmento) {
    return crear_bloque_memoria(OCUPADO, base, limite, pid, id_segmento);
}

void agregar_bloque_libre_a_lista(int tamanio) {
    pthread_mutex_lock(&mutex_lista_bloques_de_memoria);
    if (list_is_empty(lista_bloques_de_memoria)) {
        // Si la lista está vacía, agregamos un bloque libre que representa toda la memoria
        t_bloque_de_memoria* bloque_libre = crear_bloque_memoria_libre(0, tamanio);
        list_add(lista_bloques_de_memoria, bloque_libre);
        log_trace(logger, "Primer bloque libre creado: Base = %d, Límite = %d", bloque_libre->base, bloque_libre->limite);
    } else {
        // Si ya hay bloques, agregamos un nuevo bloque libre al final y lo fusionamos si el anterior también es libre
        t_bloque_de_memoria* ultimo_bloque = list_get(lista_bloques_de_memoria, list_size(lista_bloques_de_memoria) - 1);
        if (ultimo_bloque->tipo == LIBRE) {
            // Fusionamos con el último bloque libre
            ultimo_bloque->limite += tamanio;
            log_trace(logger, "Bloque existente extendido: Base = %d, Límite = %d", ultimo_bloque->base, ultimo_bloque->limite);
        } else {
            // Agregamos un nuevo bloque libre al final
            t_bloque_de_memoria* bloque_libre = crear_bloque_memoria_libre(ultimo_bloque->limite,ultimo_bloque->limite + tamanio);
            list_add(lista_bloques_de_memoria, bloque_libre);
            log_trace(logger, "Nuevo bloque libre creado: Base = %d, Límite = %d", bloque_libre->base, bloque_libre->limite);
        }
    }
    pthread_mutex_unlock(&mutex_lista_bloques_de_memoria);
}

int calcular_tamanio_bloque(t_bloque_de_memoria* bloque) {
    return bloque->limite - bloque->base;
}

int obtener_espacio_libre_total_en_memoria() {
    int total_libre = 0;
    pthread_mutex_lock(&mutex_lista_bloques_de_memoria);
    for(int i = 0; i < list_size(lista_bloques_de_memoria); i++) {
        t_bloque_de_memoria* bloque = list_get(lista_bloques_de_memoria, i);
        if(bloque->tipo == LIBRE) {
            total_libre += calcular_tamanio_bloque(bloque);
        }
    }
    pthread_mutex_unlock(&mutex_lista_bloques_de_memoria);
    return total_libre;
}

t_bloque_de_memoria* obtener_bloque_libre_mas_grande() {
    t_bloque_de_memoria* bloque_mas_grande = NULL;

    pthread_mutex_lock(&mutex_lista_bloques_de_memoria);
    
    t_list* bloques_libres = list_filter(lista_bloques_de_memoria, _es_bloque_libre);
    if (!list_is_empty(bloques_libres)) {
        bloque_mas_grande = (t_bloque_de_memoria*) list_get_maximum(bloques_libres, _max_tamanio);
    }
    list_destroy(bloques_libres);

    pthread_mutex_unlock(&mutex_lista_bloques_de_memoria);

    return bloque_mas_grande;
}

t_bloque_de_memoria* obtener_bloque_libre_mas_chico_mayor_a_segmento(int tamanio_segmento) {
    t_bloque_de_memoria* bloque_elegido = NULL;

    pthread_mutex_lock(&mutex_lista_bloques_de_memoria);
    
    tamanio_segmento_buscado = tamanio_segmento;
    t_list* bloques_validos = list_filter(lista_bloques_de_memoria, _es_bloque_libre_y_mayor_o_igual);
    if (!list_is_empty(bloques_validos)) {
        bloque_elegido = (t_bloque_de_memoria*) list_get_minimum(bloques_validos, _min_tamanio);
    }
    list_destroy(bloques_validos);

    pthread_mutex_unlock(&mutex_lista_bloques_de_memoria);

    return bloque_elegido;
}

void unir_bloques_libres(t_bloque_de_memoria* bloque) {
    pthread_mutex_lock(&mutex_lista_bloques_de_memoria);

    int index = -1;
    for(int i = 0; i < list_size(lista_bloques_de_memoria); i++) {
        if(list_get(lista_bloques_de_memoria, i) == bloque) {
            index = i;
            break;
        }
    }

    if (index == -1 || bloque->tipo != LIBRE) {
        pthread_mutex_unlock(&mutex_lista_bloques_de_memoria);
        return;
    }

    // Revisar bloque siguiente
    if (index < list_size(lista_bloques_de_memoria) - 1) {
        t_bloque_de_memoria* bloque_siguiente = list_get(lista_bloques_de_memoria, index + 1);
        if (bloque_siguiente->tipo == LIBRE) {
            bloque->limite = bloque_siguiente->limite;
            list_remove(lista_bloques_de_memoria, index + 1);
            free(bloque_siguiente);
        }
    }

    // Revisar bloque anterior
    if (index > 0) {
        t_bloque_de_memoria* bloque_anterior = list_get(lista_bloques_de_memoria, index - 1);
        if (bloque_anterior->tipo == LIBRE) {
            bloque_anterior->limite = bloque->limite;
            list_remove(lista_bloques_de_memoria, index);
            free(bloque);
        }
    }

    pthread_mutex_unlock(&mutex_lista_bloques_de_memoria);
}

// =========================================================
// FUNCIONES DE ASIGNACION Y SEGMENTOS
// =========================================================

t_segmento* crear_segmento(uint32_t id_segmento, uint32_t base, uint32_t limite) {
    t_segmento* nuevo_segmento = malloc(sizeof(t_segmento));
    nuevo_segmento->id_segmento = id_segmento;
    nuevo_segmento->base = base;
    nuevo_segmento->limite = limite;
    return nuevo_segmento;
}

int asignar_espacio_en_memoria(int pid, int id_segmento, int tamanio_segmento) {
    int espacio_libre_total_en_memoria = obtener_espacio_libre_total_en_memoria();
    t_bloque_de_memoria *bloque_libre_mas_grande = NULL;
    t_bloque_de_memoria *bloque_libre_mas_chico_mayor_a_segmento = NULL;

    if (espacio_libre_total_en_memoria < tamanio_segmento) { // si el espacio libre total en memoria < tamanio_segmento
        // NO HAY ESPACIO EN MEMORIA, devolver opcode SIN_ESPACIO (segun el issue de facu este escenario no lo van a testear)
        log_error(logger, "No hay espacio suficiente en memoria para asignar el segmento. Espacio libre total: %d bytes, Tamaño del segmento: %d bytes", espacio_libre_total_en_memoria, tamanio_segmento);
        return -1;
    }

    else { // si el espacio libre total en memoria >= tamanio_segmento...
        bloque_libre_mas_grande = obtener_bloque_libre_mas_grande();
        if (calcular_tamanio_bloque(bloque_libre_mas_grande) < tamanio_segmento) { // si el hueco mas grande  encontrado es < tamanio_segmento
            // DISPARAR COMPACTACION: implementar despues
            /* code */
            log_error(logger, "compactacion necesaria pero no implementada");
            return -1;
        }
        else { // sino (si el hueco mas grande es >= tamanio_segmento --> en algun bloque libre (hueco) el segmento sí va a entrar)
            int base_nuevo_segmento;
            if (string_equals_ignore_case(obtener_allocation_strategy(), "BEST")) {
                bloque_libre_mas_chico_mayor_a_segmento = obtener_bloque_libre_mas_chico_mayor_a_segmento(tamanio_segmento);

                base_nuevo_segmento = colocar_segmento_en_bloque_libre(bloque_libre_mas_chico_mayor_a_segmento, pid, id_segmento, tamanio_segmento);
                return base_nuevo_segmento;
            }
            else if (string_equals_ignore_case(obtener_allocation_strategy(), "WORST")) { // hueco mas grande ya calculado al ppio
                base_nuevo_segmento = colocar_segmento_en_bloque_libre(bloque_libre_mas_grande, pid, id_segmento, tamanio_segmento);
                return base_nuevo_segmento;
            }
            else {
                log_error(logger, "Algoritmo de asignación desconocido: %s", obtener_allocation_strategy());
                return -1;
            }
        }
    }
}

uint32_t colocar_segmento_en_bloque_libre(t_bloque_de_memoria *bloque, int pid, int id_segmento, int tamanio_segmento) {
    pthread_mutex_lock(&mutex_lista_bloques_de_memoria);
    bloque->tipo = OCUPADO;
    bloque->pid = pid;
    bloque->id_segmento = id_segmento;
    int espacio_sobrante = calcular_tamanio_bloque(bloque) - tamanio_segmento;
    if (espacio_sobrante > 0) {
        t_bloque_de_memoria* bloque_libre_sobrante = crear_bloque_memoria_libre(bloque->base + tamanio_segmento, bloque->limite);

        t_list_iterator* iterador = list_iterator_create(lista_bloques_de_memoria);
        while (list_iterator_has_next(iterador)) {
            if (list_iterator_next(iterador) == bloque) {
                list_iterator_add(iterador, bloque_libre_sobrante);
                break;
            }
        }
        list_iterator_destroy(iterador);
        bloque->limite = bloque->base + tamanio_segmento; // ajustar el límite del bloque ocupado al tamaño del segmento
    }
    pthread_mutex_unlock(&mutex_lista_bloques_de_memoria);
    return bloque->base; // Retorna la dirección física absoluta donde se colocó el segmento
}

void liberar_segmento_de_la_memoria(int pid, int id_segmento) {
    pthread_mutex_lock(&mutex_lista_bloques_de_memoria);
    t_bloque_de_memoria* bloque_a_liberar = NULL;

    for (int i = 0; i < list_size(lista_bloques_de_memoria); i++) {
        t_bloque_de_memoria* bloque = list_get(lista_bloques_de_memoria, i);
        if (bloque->tipo == OCUPADO && bloque->pid == pid && bloque->id_segmento == id_segmento) {
            bloque_a_liberar = bloque;
            break;
        }
    }

    if (bloque_a_liberar != NULL) {
        bloque_a_liberar->tipo = LIBRE;
        bloque_a_liberar->pid = -1;
        bloque_a_liberar->id_segmento = -1;
        pthread_mutex_unlock(&mutex_lista_bloques_de_memoria);
        
        unir_bloques_libres(bloque_a_liberar);
        log_info(logger, "PID: %d - Segmento: %d liberado correctamente.", pid, id_segmento);
    } else {
        pthread_mutex_unlock(&mutex_lista_bloques_de_memoria);
        log_warning(logger, "No se encontró el segmento %d del PID %d para liberar.", id_segmento, pid);
    }
}

void eliminar_segmento_de_proceso(t_proceso* proceso, uint32_t id_segmento_a_eliminar) {                                                                                                     
        t_list* tabla = proceso->contexto.tabla_segmentos;                                                                                                                                                     
                                                                                                                                                                                                               
        for (int i = 0; i < list_size(tabla); i++) {                                                                                                                                                           
            t_segmento* segmento = list_get(tabla, i);                                                                                                                                                         
                                                                                                                                                                                                               
            if (segmento->id_segmento == id_segmento_a_eliminar) {                                                                                                                                             
                                                                                                               
                list_remove_and_destroy_element(tabla, i, free);                                                                                                                                               
                break;                                                                                                                           
            }                                                                                                                                                                                                  
        }                                                                                                                                                                                                      
    }

// =========================================================
// MOCKS Y EXTRAS
// =========================================================


// FUNCIONES DE SEGMENTOS

/*
  En lugar de tener una lista de "huecos" y otra de "segmentos", la mejor forma de gestionar la segmentación pura (y lo que suele hacerse en sistemas operativos reales) es
  tener una única lista de bloques de memoria física, ordenados por su dirección base absoluta.

  Cada nodo de esa lista representaría un "pedazo" de la memoria total, esté libre u ocupado:
    typedef enum {
        LIBRE,
        OCUPADO
    } t_tipo_bloque;

    typedef struct {
        uint32_t base;      // Absoluta (0 a N-1)
        uint32_t limite;    // Tamaño del bloque
        t_tipo_bloque tipo;
        uint32_t pid;       // Solo si está OCUPADO
        uint32_t id_seg;    // Solo si está OCUPADO
    } t_bloque_memoria;

  ¿Por qué esto es mejor según el enunciado?

   1. Algoritmos de Selección (Best/Worst Fit): Simplemente iterás la lista buscando nodos con tipo == LIBRE. Es muy fácil comparar tamaños.
   2. Liberación de Memoria: Cuando hacés MEM_FREE, cambiás el tipo a LIBRE y te fijás si el nodo anterior o el siguiente también están libres para unirlos en uno solo en el
      momento.
   3. Compactación (La clave): Es trivial. Recorrés la lista y "empujás" todos los bloques OCUPADO hacia el inicio de la memoria (actualizando sus bases) y acumulás todo el
      espacio LIBRE en un solo bloque gigante al final.
   4. Traducción a Sticks: Como cada bloque tiene una base absoluta, usás el cálculo que mencionamos antes (restar los tamaños de los sticks anteriores) para saber a qué
      Stick mandarle el pedido.

  El cálculo de traducción (KM y CPU)
  Tanto el Kernel Memory (para compactar/suspender) como la CPU (para leer/escribir) van a necesitar la misma lógica. Te sugiero tener una función en tus utils o en el KM
  que haga esto:

// Retorna el ID del stick y la dirección relativa dentro de él
t_direccion_fisica_relativa traducir_a_relativa(uint32_t dir_absoluta) {
    uint32_t offset = 0;
    for (int i = 0; i < list_size(lista_sticks); i++) {
        t_memory_stick* ms = list_get(lista_sticks, i);
        if (dir_absoluta < (offset + ms->tamanio)) {
            return (t_direccion_fisica_relativa){
                .id_stick = ms->id_stick,
                .dir_relativa = dir_absoluta - offset
            };
        }
        offset += ms->tamanio;
    }
}
  Ojo con un detalle del enunciado:
  Si una operación (ej: MOV_IN de 4 bytes) empieza al final de un stick y termina en el otro, la CPU/KM tiene que ser capaz de picar la operación en dos:
   * Pedido 1: Stick N, Dir Relativa X, Tamaño 2 bytes.
   * Pedido 2: Stick N+1, Dir Relativa 0, Tamaño 2 bytes.

  ¿Te convence más esta idea de la lista unificada de bloques para evitar el lío de tener los huecos por separado? Tené en cuenta que al inicio, tu lista tendría un solo
  nodo de tipo LIBRE con base 0 y tamaño igual a la suma de todas las sticks conectadas.


 creo que entiendo, pero como se crearian esos bloques en estado libre? es decir: yo empiezo a correr mi modulo, recibo la memoria libre del/los stick/s, y esa lista de   
   bloques que me decis.. la inicliaizo y dejo vacia? o creo bloques libres? y si creo bloques libres, de cuanto tamaño los creo?                                            
   ademas, entiendo que es facil crear bloques ocupados por un segmento (cuando me llega la orden de reservar memoria para un segmento), pero ¿en que momento creo los       
   bloques libres?

Esta es la clave para entender la segmentación pura: los bloques no tienen un tamaño fijo, sino que se adaptan dinámicamente a lo que necesitás.

  Aquí te explico el "ciclo de vida" de esos bloques para que veas cuándo se crean y de qué tamaño:

  1. El Inicio: El "Gran Hueco"
  Cuando arranca tu sistema y se conecta el primer Memory Stick (pongamos de 100 bytes), tu lista de bloques no está vacía. Tiene exactamente un bloque:
   * Bloque 1: Tipo = LIBRE, Base = 0, Límite = 100.

  Si se conecta un segundo Stick de 50 bytes, ese bloque libre simplemente se "estira" (o agregás otro bloque libre al final y los unís):
   * Bloque 1: Tipo = LIBRE, Base = 0, Límite = 150.

  2. El momento de la Reserva: El "Split" (División)
  ¿En qué momento se crean los demás? Cuando reservás memoria para un segmento.

  Si te piden crear un segmento de 40 bytes:
   1. Buscás un bloque LIBRE que sea ≥ 40. Encontrás el Bloque 1 (150 bytes).
   2. Como es más grande de lo que necesitás, lo dividís (split) en dos:
       * Bloque 1: Tipo = OCUPADO, Base = 0, Límite = 40 (aquí va el segmento).
       * Bloque 2 (NUEVO): Tipo = LIBRE, Base = 40, Límite = 150 (lo que sobró).

  Ahora tenés dos bloques en tu lista.

  3. El momento de la Liberación: El "Merge" (Fusión)
  ¿Cuándo vuelven a ser libres? Cuando borrás un segmento (MEM_FREE) o suspendés un proceso.

  Supongamos que tenés esta memoria:
  [OCUPADO 40b] [OCUPADO 30b] [LIBRE 80b]


  [LIBRE 40b] [OCUPADO 30b] [LIBRE 80b] ==mem libre total 120b

  disparo compactacion

   [OCUPADO 30b] [LIBRE 40b]  [LIBRE 80b]

   [OCUPADO 30b] [LIBRE 120b]

   
  Si liberás el primer segmento (el de 40b):
   1. Pasás ese bloque a tipo LIBRE.
   2. IMPORTANTE: Mirás a tus vecinos. Si el de al lado también es LIBRE, los fundís en uno solo para evitar que la memoria se llene de "pedacitos" chiquitos. A esto se le
      llama Coalescencia.

  4. Resumen de tus dudas:
   * ¿La inicializo y la dejo vacía? No, la inicializás con un bloque LIBRE que represente toda la memoria física disponible en ese momento.
   * ¿De cuánto tamaño los creo? Del tamaño total de la memoria. En segmentación pura, "libre" significa "todo lo que no está ocupado por un segmento".
   * ¿En qué momento creo los libres?
       1. Al inicio (o cuando se conecta un stick).
       2. Al hacer un "sobrante" después de un split.
       3. Al fusionar dos bloques que quedaron libres uno al lado del otro.

  ¿Cómo se vería en código (pseudo-C)?

    1 void crear_segmento(int pid, int id_seg, int tamanio) {
    2     // 1. Buscar bloque libre según Best/Worst Fit
    3     t_bloque* bloque_elegido = buscar_hueco(tamanio);
    4
    5     if (bloque_elegido->limite > tamanio) {
    6         // 2. SPLIT: El bloque libre es más grande, lo partimos
    7         t_bloque* nuevo_libre = malloc(sizeof(t_bloque));
    8         nuevo_libre->tipo = LIBRE;
    9         nuevo_libre->base = bloque_elegido->base + tamanio;
   10         nuevo_libre->limite = bloque_elegido->limite - tamanio;
   11
   12         bloque_elegido->limite = tamanio; // El elegido ahora mide solo lo que pedí
   13         
   14         // Insertar nuevo_libre en la lista después de bloque_elegido
   15         list_add_after(lista_bloques, bloque_elegido, nuevo_libre);
   16     }
   17
   18     // 3. Ocupar
   19     bloque_elegido->tipo = OCUPADO;
   20     bloque_elegido->pid = pid;
   21     bloque_elegido->id_seg = id_seg;
   22 }

  ¿Ves cómo la lista va creciendo y achicándose sola? La clave es que nunca tenés dos bloques libres contiguos, porque siempre los deberías fusionar.

*/
