#include "../include/ciclo_instruccion.h"

void iniciar_ciclo_instruccion(int socket_ks, int socket_km, t_log* logger) {
    // TODO : El contexto debería ser recibido desde Kernel (Dispatch) antes de iniciar el ciclo
    t_contexto contexto_actual;
    contexto_actual.pc = 0; // El proceso arranca en la instruccion 0. DESPUES HABRIA QUE CAMBIARLO
    
    bool seguir_ejecutando = true;

    while(seguir_ejecutando){
        // --- FECTH --- //
        log_info(logger, "FETCH: Solicitando instruccion en PC: %d", contexto_actual.pc);

        //TODO : send() y recv() al socket_km
        char* instruccion_cruda = string_duplicate("MOV_IN AX 1250"); //INSTRUCCION DE PRUEBA

        // --- DECODE --- //
        char** instruccion_separada = string_split(instruccion_cruda, " "); //Separa la instruccion en partes
        char* operacion = instruccion_separada[0];

        log_info(logger, "DECODE: La instruccion decodificada es: %s", operacion);
        
        // --- EXECUTE --- //
        seguir_ejecutando = procesar_instruccion(logger, operacion, instruccion_separada, &contexto_actual);

        //TODO: Chequear interrupciones del KM

        // --- ACTUALIZACION/LIMPIEZA --- //
        contexto_actual.pc++;
        
        string_array_destroy(instruccion_separada);
        free(instruccion_cruda);

        //TODO
        // Por ahora lo rompemos a mano para que no sea un bucle infinito en tus pruebas
        seguir_ejecutando = false; 
    }
}