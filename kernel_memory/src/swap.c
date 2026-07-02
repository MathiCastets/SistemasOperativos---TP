#include "../include/feature/swap.h"
#include "../include/gestion_memoria.h"

int socket_swap = -1;
t_bitarray *bitarray_swap = NULL;
char *bitarray_data_swap = NULL;
t_list *asignaciones_swap = NULL;
int swap_total_size = 0;
int swap_block_size = 0;
pthread_mutex_t mutex_swap;

void inicializar_administracion_swap(int total_size, int block_size)
{
    swap_total_size = total_size;
    swap_block_size = block_size;

    int total_bloques = total_size / block_size;
    int bytes_bitarray = (total_bloques + 7) / 8;
    bitarray_data_swap = calloc(1, bytes_bitarray);
    bitarray_swap = bitarray_create_with_mode(bitarray_data_swap, bytes_bitarray, LSB_FIRST);

    asignaciones_swap = list_create();
    pthread_mutex_init(&mutex_swap, NULL);

    log_info(logger, "## SWAP inicializado: total_size = %d, block_size = %d, total_bloques = %d", total_size, block_size, total_bloques);
}

static t_list *buscar_bloques_libres_swap(int bloques_necesarios)
{
    // creo una lista de bloques que pueden llegar a estar libres en swap
    t_list *bloques_encontrados = list_create();
    int total_bloques = swap_total_size / swap_block_size;

    for (int i = 0; i < total_bloques; i++)
    {
        // recorro el bit array por indice, y aquellos que tengan el bit de uso en 0 me guardo su indice
        if (!bitarray_test_bit(bitarray_swap, i))
        {
            list_add(bloques_encontrados, (void *)(intptr_t)i);

            if (list_size(bloques_encontrados) == bloques_necesarios)
            {
                return bloques_encontrados;
            }
        }
    }

    list_destroy(bloques_encontrados);
    return NULL;
}

static void ocupar_bloques_swap(t_list *bloques)
{
    for (int i = 0; i < list_size(bloques); i++)
    {
        // ocupo el bit array con los bloques que correspondan
        int nro_bloque = (int)(intptr_t)list_get(bloques, i);
        bitarray_set_bit(bitarray_swap, nro_bloque);
    }
}

static void liberar_bloques_swap(t_list *bloques)
{
    if (bloques == NULL)
        return;
    for (int i = 0; i < list_size(bloques); i++)
    {
        // libero el bloque ocupado en el swap
        int nro_bloque = (int)(intptr_t)list_get(bloques, i);
        bitarray_clean_bit(bitarray_swap, nro_bloque);
    }
}

bool suspender_proceso_swap(int pid)
{
    pthread_mutex_lock(&mutex_swap);

    t_proceso *proceso = obtener_proceso_por_pid(pid);
    if (proceso == NULL)
    {
        log_error(logger, "No se encontró el proceso con PID %d para suspender", pid);
        pthread_mutex_unlock(&mutex_swap);
        return false;
    }

    pthread_mutex_lock(&proceso->contexto.mutex_tabla_segmentos);
    // me guardo una lista de los segmentos asignados al proceso
    t_list *copia_segmentos = list_duplicate(proceso->contexto.tabla_segmentos);
    pthread_mutex_unlock(&proceso->contexto.mutex_tabla_segmentos);

    t_list *temp_asignaciones = list_create();
    bool exito = true;

    for (int i = 0; i < list_size(copia_segmentos); i++)
    {
        // obtenemos el primer segmento
        t_segmento *seg = list_get(copia_segmentos, i);
        int tamanio_segmento = seg->limite - seg->base;

        // para saber cuantos bloques tiene que ocupar en swap
        //"+ swap_block_size - 1" esto esta porque c redondea para abajo, porque por ejemplo
        // sino tuviese un segmento de 9bytes y un bloque de 8bytes, la division me daria que tengo que ocupar un solo bloque
        int bloques_necesarios = (tamanio_segmento + swap_block_size - 1) / swap_block_size;

        // busco los bloques necesarios para el segmento
        t_list *bloques = buscar_bloques_libres_swap(bloques_necesarios);
        if (bloques == NULL)
        {
            log_error(logger, "## PID: %d - Sin espacio suficiente en SWAP para segmento ID %d (%d bloques)", pid, seg->id_segmento, bloques_necesarios);
            exito = false;
            break;
        }

        // los ocupo (pongo el bit en 1 en el bitmap de bloques libres)
        ocupar_bloques_swap(bloques);

        char *datos_leidos = leer_memoria_en_stick(seg->base, tamanio_segmento);
        if (datos_leidos == NULL)
        {
            log_error(logger, "## PID: %d - Error al leer segmento ID %d de RAM", pid, seg->id_segmento);
            liberar_bloques_swap(bloques);
            list_destroy(bloques);
            exito = false;
            break;
        }

        // itero por cada bloque que tenga que ocupar en swap
        for (int j = 0; j < bloques_necesarios; j++)
        {
            int block_num = (int)(intptr_t)list_get(bloques, j);

            // donde comienza el puntero del bloque
            int offset = j * swap_block_size;

            // si el tamanio a ocupar es mas chico que el bloque, ocupamos lo necesario. Sino ocupamos todo el bloque
            int bytes_a_copiar = (tamanio_segmento - offset < swap_block_size) ? (tamanio_segmento - offset) : swap_block_size;

            void *temp_buffer = calloc(1, swap_block_size);
            memcpy(temp_buffer, datos_leidos + offset, bytes_a_copiar);

            if (!send_escribir_bloque_swap(socket_swap, block_num, temp_buffer, swap_block_size))
            {
                log_error(logger, "## PID: %d - Error al enviar bloque %d a SWAP", pid, block_num);
                free(temp_buffer);
                liberar_bloques_swap(bloques);
                list_destroy(bloques);
                exito = false;
                break;
            }

            if (!recv_escritura_swap_ok(socket_swap))
            {
                log_error(logger, "## PID: %d - Error al recibir OK de escritura para bloque %d", pid, block_num);
                free(temp_buffer);
                liberar_bloques_swap(bloques);
                list_destroy(bloques);
                exito = false;
                break;
            }

            free(temp_buffer);
        }

        free(datos_leidos);

        if (!exito)
        {
            break;
        }

        // creamos una estructura para saber el id del proceso y el segmento suspendido y en que bloque ocurrio
        t_asignacion_swap *asig = malloc(sizeof(t_asignacion_swap));
        asig->pid = pid;
        asig->id_segmento = seg->id_segmento;
        asig->tamanio_segmento = tamanio_segmento;
        asig->bloques_swap = bloques;
        list_add(temp_asignaciones, asig);

        // liberar el espacio en RAM y borrar el segmento de la tabla del proceso
        liberar_espacio_de_la_memoria(pid, seg->id_segmento);
    }

    list_destroy(copia_segmentos);

    // Si salio todo bien guardamos todos bloques asignados de swap al proceso
    if (exito)
    {
        for (int i = 0; i < list_size(temp_asignaciones); i++)
        {
            list_add(asignaciones_swap, list_get(temp_asignaciones, i));
        }
        list_destroy(temp_asignaciones);
        log_info(logger, "## PID: %d - Suspendido correctamente", pid);
        pthread_mutex_unlock(&mutex_swap);
        return true;
    }
    else
    {
        // Rollback swap allocation
        for (int i = 0; i < list_size(temp_asignaciones); i++)
        {
            t_asignacion_swap *asig = list_get(temp_asignaciones, i);
            liberar_bloques_swap(asig->bloques_swap);
            list_destroy(asig->bloques_swap);
            free(asig);
        }
        list_destroy(temp_asignaciones);
        log_error(logger, "## PID: %d - Suspensión fallida", pid);
        pthread_mutex_unlock(&mutex_swap);
        return false;
    }
}

int recuperar_proceso_swap(int pid)
{
    pthread_mutex_lock(&mutex_swap);

    t_proceso *proceso = obtener_proceso_por_pid(pid);
    if (proceso == NULL)
    {
        log_error(logger, "No se encontró el proceso con PID %d para recuperar", pid);
        pthread_mutex_unlock(&mutex_swap);
        return DESUSPENSION_SIN_ESPACIO;
    }

    // filtrar las asignaciones de bloque de este PID
    t_list *asignaciones_filtradas = list_create();
    for (int i = 0; i < list_size(asignaciones_swap); i++)
    {
        t_asignacion_swap *asig = list_get(asignaciones_swap, i);
        if (asig->pid == pid)
        {
            list_add(asignaciones_filtradas, asig);
        }
    }

    if (list_is_empty(asignaciones_filtradas))
    {
        list_destroy(asignaciones_filtradas);
        pthread_mutex_unlock(&mutex_swap);
        return DESUSPENSION_OK; // no hay nada en SWAP, consideramos OK
    }

    // intentar allocar todos los segmentos en RAM
    t_list *asignaciones_exitosas = list_create();
    bool exito_alloc = true;

    for (int i = 0; i < list_size(asignaciones_filtradas); i++)
    {
        t_asignacion_swap *asig = list_get(asignaciones_filtradas, i);
        int base = asignar_espacio_en_memoria(pid, asig->id_segmento, asig->tamanio_segmento);
        if (base == OUT_OF_MEMORY || base == SE_REQUIERE_DESALOJO_POR_COMPACTACION)
        {
            log_warning(logger, "## PID: %d - Falló al allocar segmento ID %d (%d bytes) para des-suspensión", pid, asig->id_segmento, asig->tamanio_segmento);
            exito_alloc = false;
            break;
        }
        //si hay espacio para crear al segmento se guarda la informacion del segmento asignado
        list_add(asignaciones_exitosas, asig);
    }

    if (!exito_alloc)
    {
        // rollback RAM allocations
        for (int i = 0; i < list_size(asignaciones_exitosas); i++)
        {
            t_asignacion_swap *asig = list_get(asignaciones_exitosas, i);
            liberar_espacio_de_la_memoria(pid, asig->id_segmento);
        }
        list_destroy(asignaciones_exitosas);
        list_destroy(asignaciones_filtradas);
        pthread_mutex_unlock(&mutex_swap);
        return DESUSPENSION_SIN_ESPACIO;
    }

    // si todo se alloco correctamente, recorremos todas las asignacion de bloques que hay en la swap y le pedimos los datos
    for (int i = 0; i < list_size(asignaciones_filtradas); i++)
    {
        t_asignacion_swap *asig = list_get(asignaciones_filtradas, i);
        int tamanio_segmento = asig->tamanio_segmento;
        int tamanio_bloque_swap = swap_block_size;
        //calculo la cantidad de bloques que ocupa en swap
        int cantidad_bloques = (tamanio_segmento + tamanio_bloque_swap - 1) / tamanio_bloque_swap;

        char *datos_reconstruidos = malloc(tamanio_segmento);
        bool read_ok = true;

        //recorro bloque a bloque
        for (int j = 0; j < cantidad_bloques; j++)
        {
            int nro_bloque = (int)(intptr_t)list_get(asig->bloques_swap, j);

            if (!send_leer_bloque_swap(socket_swap, nro_bloque))
            {
                log_error(logger, "Error al pedir bloque %d para des-suspensión del PID %d", nro_bloque, pid);
                read_ok = false;
                break;
            }

            void *temp_buffer = NULL;
            if (!recv_bloque_swap_leido(socket_swap, &temp_buffer))
            {
                log_error(logger, "Error al recibir bloque %d para des-suspensión del PID %d", nro_bloque, pid);
                read_ok = false;
                break;
            }

            int offset = j * tamanio_bloque_swap;
            int bytes_a_copiar = (tamanio_segmento - offset < tamanio_bloque_swap) ? (tamanio_segmento - offset) : tamanio_bloque_swap;
            memcpy(datos_reconstruidos + offset, temp_buffer, bytes_a_copiar);
            free(temp_buffer);
        }

        if (!read_ok)
        {
            log_error(logger, "Falló la lectura desde SWAP para el PID %d", pid);
            free(datos_reconstruidos);
            for (int k = 0; k < list_size(asignaciones_filtradas); k++)
            {
                t_asignacion_swap *rollback_asig = list_get(asignaciones_filtradas, k);
                liberar_espacio_de_la_memoria(pid, rollback_asig->id_segmento);
            }
            list_destroy(asignaciones_exitosas);
            list_destroy(asignaciones_filtradas);
            pthread_mutex_unlock(&mutex_swap);
            return DESUSPENSION_SIN_ESPACIO;
        }

        // Buscar la base del segmento recién allocado en la tabla de segmentos del proceso
        uint32_t base_global = 0;
        pthread_mutex_lock(&proceso->contexto.mutex_tabla_segmentos);
        for (int k = 0; k < list_size(proceso->contexto.tabla_segmentos); k++)
        {
            t_segmento *seg = list_get(proceso->contexto.tabla_segmentos, k);
            if (seg->id_segmento == asig->id_segmento)
            {
                base_global = seg->base;
                break;
            }
        }
        pthread_mutex_unlock(&proceso->contexto.mutex_tabla_segmentos);

        char *confirmacion = escribir_memoria_en_stick(base_global, datos_reconstruidos, tamanio_segmento);
        if (confirmacion != NULL)
        {
            free(confirmacion);
        }

        free(datos_reconstruidos);

        // Liberar bloques en SWAP
        liberar_bloques_swap(asig->bloques_swap);
        list_destroy(asig->bloques_swap);

        // Remover de la lista global
        list_remove_element(asignaciones_swap, asig);
        free(asig);
    }

    list_destroy(asignaciones_exitosas);
    list_destroy(asignaciones_filtradas);

    log_info(logger, "## PID: %d - Des-suspendido y cargado en memoria", pid);
    pthread_mutex_unlock(&mutex_swap);
    return DESUSPENSION_OK;
}

void liberar_swap_proceso(int pid)
{
    if (asignaciones_swap == NULL)
    {
        return;
    }
    pthread_mutex_lock(&mutex_swap);
    for (int i = 0; i < list_size(asignaciones_swap); i++)
    {
        t_asignacion_swap *asig = list_get(asignaciones_swap, i);
        if (asig->pid == pid)
        {
            liberar_bloques_swap(asig->bloques_swap);
            list_destroy(asig->bloques_swap);
            list_remove(asignaciones_swap, i);
            free(asig);
            i--;
        }
    }
    pthread_mutex_unlock(&mutex_swap);
}
