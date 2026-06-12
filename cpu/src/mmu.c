#include "../include/mmu.h"

bool traducir_direccion(uint32_t dir_logica, int tam_a_leer, t_contexto* contexto, t_log* logger, uint32_t* dir_fisica_final){
    
    //Traducir direccion logica
    uint32_t num_segmento = dir_logica / tam_max_segmento_global;
    uint32_t desplazamiento_segmento = dir_logica % tam_max_segmento_global;

    t_segmento* segmento_encontrado = NULL;

    //Busca el segmento en la tabla de segmentos del contexto
    for(int i = 0; i < list_size(contexto->tabla_segmentos); i++) {
            t_segmento* seg = list_get(contexto->tabla_segmentos, i);
            if(seg->id_segmento == num_segmento) {
                segmento_encontrado = seg;
                break;
            }
    }

    //Control de error: el proceso intento acceder a un segmento que no tiene
    if (segmento_encontrado == NULL) {
            log_error(logger, "MMU: El segmento %u no existe en la tabla", num_segmento);
            return false;
    }

    //Control de error: limite de segmento rebasado
    if((segmento_encontrado->base + desplazamiento_segmento + tam_a_leer) > segmento_encontrado->limite){
        log_error(logger, "MMU: Segmentation Fault - dir. logica %u (Seg: %u)", dir_logica, num_segmento);
        return false;
    }

    //Calculomos direccion fisica final
    uint32_t dir_fisica = segmento_encontrado->base + desplazamiento_segmento;
    log_info(logger, "MMU: Dir. Logica: %u traducida a la Dir. Fisica: %u", dir_logica, dir_fisica);

    *dir_fisica_final = dir_fisica;
    return true;
}