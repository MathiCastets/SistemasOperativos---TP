#include "contexto.h"
#include <stdlib.h>

void inicializar_lista_segmentos(t_contexto* contexto) {
    contexto->tabla_segmentos = list_create();
    pthread_mutex_init(&contexto->mutex_tabla_segmentos, NULL);
}

void destruir_contexto(t_contexto* contexto){
    if(contexto->tabla_segmentos != NULL){//Destruye la lista de segmentos y la memoria interna de c/u
        list_destroy_and_destroy_elements(contexto->tabla_segmentos, free); 
    }
    pthread_mutex_destroy(&contexto->mutex_tabla_segmentos);

    free(contexto); //Libera la estructura del contexto
}