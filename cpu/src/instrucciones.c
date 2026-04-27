#include "../include/instrucciones.h"

//TODO : Compĺetar las instrucciones
bool procesar_instruccion(t_log* logger, char* operacion, char** instruccion_separada, t_contexto* contexto){ //Se encarga de procesar la instruccion de acuerdo al operador recibido.
        if (strcmp(operacion, "NOOP") == 0) {
            // NOOP - Solo consume tiempo de CPU
            log_info(logger, "EXECUTE: Ejecutando NOOP");
        } 
        else if (strcmp(operacion, "SET") == 0) {
            // SET (Registro, Valor) - Asigna al registro el valor pasado como parámetro
            log_info(logger, "EXECUTE: Ejecutando SET | Reg: %s | Valor: %d", instruccion_separada[1], atoi(instruccion_separada[2]));
        }
        else if (strcmp(operacion, "SUM") == 0) {
            // SUM (Registro Destino, Registro Origen) - Suma el RD y el RO, dejando el resultado en RD.
            log_info(logger, "EXECUTE: Ejecutando SUM");
        }
        else if (strcmp(operacion, "SUB") == 0) {
            // SUB (Registro Destino, Registro Origen) - Igual que SUM, pero restando
            log_info(logger, "EXECUTE: Ejecutando SUB");
        }
        else if (strcmp(operacion, "JNZ") == 0) {
            // JNZ (Registro, Instrucción) - Si el valor del registro es distinto de cero, actualiza el program counter al número de instrucción pasada por parámetro.
            log_info(logger, "EXECUTE: Ejecutando JNZ");
        }

        /* --- INSTRUCCIONES DE MEMORIA --- */
        else if (strcmp(operacion, "MOV_IN") == 0) {
            // MOV_IN (Registro Datos) - Lee el valor de memoria correspondiente a la Dir. Logica en el registro SI y lo almacena en Registro Datos
            log_info(logger, "EXECUTE: Ejecutando MOV_IN");
        }
        else if (strcmp(operacion, "MOV_OUT") == 0) {
            // MOV_OUT (Registro Datos) - Lee Registro Datos y lo escribe en la dir. fisica de memoria obtenida a partir de la Dir. Logica almacenada en DI
            log_info(logger, "EXECUTE: Ejecutando MOV_OUT");
        }
        else if (strcmp(operacion, "COPY_MEM") == 0) {
            // COPY_MEM (Registro Tamaño) - Copia un bloque de datos desde SI hacia DI, frenando al alcanzar el valor de Registro Tamaño
            log_info(logger, "EXECUTE: Ejecutando COPY_MEM");
        }

        /* --- SYSCALLS --- */
        else if (strcmp(operacion, "MUTEX_CREATE") == 0) {
            // MUTEX_CREATE (Nombre Mutex)
            log_info(logger, "EXECUTE: Ejecutando MUTEX_CREATE");
        }
        else if (strcmp(operacion, "MUTEX_LOCK") == 0) {
            // MUTEX_LOCK (Nombre Mutex)
            log_info(logger, "EXECUTE: Ejecutando MUTEX_LOCK");
        }
        else if (strcmp(operacion, "MUTEX_UNLOCK") == 0) {
            // MUTEX_UNLOCK (Nombre Mutex)
            log_info(logger, "EXECUTE: Ejecutando MUTEX_UNLOCK");
        }
        else if (strcmp(operacion, "MEM_ALLOC") == 0) {
            // MEM_ALLOC (Id del Segmento, Tamaño)
            log_info(logger, "EXECUTE: Ejecutando MEM_ALLOC");
        }
        else if (strcmp(operacion, "MEM_FREE") == 0) {
            // MEM_FREE (Id del Segmento)
            log_info(logger, "EXECUTE: Ejecutando MEM_FREE");
        }
        else if (strcmp(operacion, "SLEEP") == 0) {
            // SLEEP (Tiempo) 
            log_info(logger, "EXECUTE: Ejecutando SLEEP");
        }
        else if (strcmp(operacion, "STDOUT") == 0) {
            // STDOUT (Registro Dirección Lógica, Registro Tamaño) 
            log_info(logger, "EXECUTE: Ejecutando STDOUT");
        }
        else if (strcmp(operacion, "STDIN") == 0) {
            // STDIN (Registro Dirección Lógica, Registro Tamaño) 
            log_info(logger, "EXECUTE: Ejecutando STDIN");
        }
        else if (strcmp(operacion, "INIT_PROC") == 0) {
            // INIT_PROC (Archivo de instrucciones, Prioridad) 
            log_info(logger, "EXECUTE: Ejecutando INIT_PROC");
        }
        else if (strcmp(operacion, "EXIT") == 0) {
            // EXIT - Rompe el ciclo
            log_info(logger, "EXECUTE: Ejecutando EXIT");
            return false; 
        }
        else {
            log_warning(logger, "Instruccion no reconocida: %s", operacion);
        }

    return true;
}