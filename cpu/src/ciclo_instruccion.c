#include "../include/ciclo_instruccion.h"
#include "../include/instrucciones.h"

void iniciar_ciclo_instruccion(int socket_ks, int socket_km, t_log* logger, int tam_max_segmento) {
    // TODO : El contexto debería ser recibido desde Kernel (Dispatch) antes de iniciar el ciclo
    t_contexto contexto_actual;
    contexto_actual.pc = 0; // El proceso arranca en la instruccion 0. DESPUES HABRIA QUE CAMBIARLO
    
    bool seguir_ejecutando = true;

    while(seguir_ejecutando){        
        // --- FECTH --- //
        log_info(logger, "FETCH: Solicitando instruccion en PC: %u", contexto_actual.pc);

        //TODO : send() y recv() al socket_km
        
        // TODO: Borrar cuando se implemente el FETCH real de Memoria
        char* instruccion_cruda = string_duplicate("SET AX 10"); // INSTRUCCION DE PRUEBA

        // --- DECODE --- //
        char** instruccion_separada = string_split(instruccion_cruda, " "); //Separa la instruccion en partes
        char* operacion = instruccion_separada[0];

        log_info(logger, "DECODE: La instruccion decodificada es: %s", operacion);
        
        // --- EXECUTE --- //
        uint32_t valor_pc_previo = contexto_actual.pc;
        seguir_ejecutando = procesar_instruccion(logger, operacion, instruccion_separada, &contexto_actual, tam_max_segmento);

        //TODO : Chequear interrupciones del KS

        // --- ACTUALIZACION/LIMPIEZA --- //
        if(valor_pc_previo == contexto_actual.pc){ //Si no hubo un salto a causa de una instruccion
            contexto_actual.pc++; //Sigue el orden de ejecucion normal
        } 
        
        string_array_destroy(instruccion_separada);
        free(instruccion_cruda);

        //TODO
        // TEMPORALMENTE lo rompemos a mano para que no sea un bucle infinito 
        seguir_ejecutando = false; 
    }
}