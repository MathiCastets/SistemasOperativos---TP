#include "../include/ciclo_instruccion.h"
#include "../include/instrucciones.h"
#include <utils/protocolos.h> 
#include <sys/socket.h>

void iniciar_ciclo_instruccion(int socket_ks, int socket_km, t_log* logger, t_contexto* contexto_actual) {    
    bool seguir_ejecutando = true;

    while(seguir_ejecutando){        
        // --- FECTH --- //
        log_info(logger, "## PID: %u - FETCH - Program Counter: %u", contexto_actual->pid, contexto_actual->pc);

        //Pide y recibe la instruccion a ejecutar del KMemory
        send_pedir_instruccion(socket_km, contexto_actual->pid, contexto_actual->pc);
        char* instruccion_cruda = recibir_instruccion(socket_km);

        // Control de errores para evitar un SF si la memoria se desconecta/falla
        if (instruccion_cruda == NULL) {
            log_error(logger, "PID: %d - Error al recibir instruccion. Abortando", contexto_actual->pid);
            break;
        }

        // --- DECODE --- //
        char** instruccion_separada = string_split(instruccion_cruda, " "); //Separa la instruccion en partes
        char* operacion = instruccion_separada[0];

        char parametros[256] = "";
        for(int i = 1; instruccion_separada[i] != NULL; i++) {
            strcat(parametros, instruccion_separada[i]);
            if(instruccion_separada[i+1] != NULL) strcat(parametros, " ");
        }

        if(strlen(parametros) > 0){
            log_info(logger, "## PID: %d - Ejecutando: %s - %s", contexto_actual->pid, operacion, parametros);
        } else {
            log_info(logger, "## PID: %d - Ejecutando: %s", contexto_actual->pid, operacion);
        }
        
        // --- EXECUTE --- //
        uint32_t valor_pc_previo = contexto_actual->pc;
        seguir_ejecutando = procesar_instruccion(logger, operacion, instruccion_separada, contexto_actual, socket_km, socket_ks);

        // --- ACTUALIZACION --- //
        if(valor_pc_previo == contexto_actual->pc){ //Si no hubo un salto a causa de una instruccion
            contexto_actual->pc++; //Sigue el orden de ejecucion normal
        } 
        
        // --- LIMPIEZA --- //
        string_array_destroy(instruccion_separada);
        free(instruccion_cruda);

        // --- Cheackear Interrupciones --- //
        if(seguir_ejecutando){
            op_code cop;

            int bytes_recibidos = recv(socket_ks, &cop, sizeof(op_code), MSG_DONTWAIT | MSG_PEEK ); //Miramos si hay algo sin sacarlo del buffer del socket
            
            if (bytes_recibidos > 0 && (cop == INTERRUPCION || cop == DESALOJO_COMPACTACION || cop == DESALOJO_FINALIZAR || cop == DESALOJO)) { //Si hay una interrupcion
                obtener_op_code(socket_ks);
                void* payload = obtener_payload(socket_ks);
                if(payload) free(payload);

                log_info(logger, "## Interrupción recibida - Motivo: %d", cop);

                send_contexto(socket_km, contexto_actual);
                send_motivo_desalojo_cpu(socket_ks, contexto_actual->pid, cop);
                
                seguir_ejecutando = false; // Rompemos el bucle
            }
        }
    }
}