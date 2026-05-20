#include "../include/config_kernel.h"

t_config_kernel_scheduler config; 

void crear_config(char* archivo_config){
    t_config* config_temporal = config_create(archivo_config);
    if (config_temporal == NULL){
        fprintf(stderr, "ERROR: Archivo de configuración no encontrado en: \"%s\"\n", archivo_config);
        return;
    }

    

    config.ip_kernel_memory = strdup(config_get_string_value(config_temporal, "IP_KERNEL_MEMORY"));
    config.puerto_kernel_memory = strdup(config_get_string_value(config_temporal, "PUERTO_KERNEL_MEMORY"));
    config.puerto_kernel_scheduler = strdup(config_get_string_value(config_temporal, "PUERTO_KERNEL_SCHEDULER"));
    config.ip_kernel_scheduler = strdup(config_get_string_value(config_temporal, "IP_KERNEL_SCHEDULER"));
    config.log_level = strdup(config_get_string_value(config_temporal, "LOG_LEVEL"));
    char* alg_str = config_get_string_value(config_temporal, "PLANIFICATION_ALGORITHM");
    if      (strcmp(alg_str, "FIFO") == 0) config.algoritmo_planificacion = ALGORITMO_FIFO;
    else if (strcmp(alg_str, "RR")   == 0) config.algoritmo_planificacion = ALGORITMO_RR;
    else if (strcmp(alg_str, "CMN")  == 0) config.algoritmo_planificacion = ALGORITMO_CMN;
    else                                   config.algoritmo_planificacion = ALGORITMO_DESCONOCIDO;

    config.suspension_timeout = config_get_int_value(config_temporal, "SUSPENSION_TIMEOUT");
    config.rr_quantum = config_get_int_value(config_temporal, "RR_QUANTUM");

    config_destroy(config_temporal);
    return;
};

char* obtener_ip_kernel_memory(){
    return config.ip_kernel_memory;
}

char*  obtener_puerto_kernel_memory(){
    return config.puerto_kernel_memory;
}

char* obtener_puerto_kernel_scheduler(){
    return config.puerto_kernel_scheduler;
}

char* obtener_ip_kernel_scheduler(){
    return config.ip_kernel_scheduler;
}

char* obtener_log_level(){
    return config.log_level;
}

t_algoritmo_planificacion obtener_algoritmo_planificacion(){
    return config.algoritmo_planificacion;
}

int obtener_rr_quantum(){
    return config.rr_quantum;
}


int obtener_suspension_timeout(){
    return config.suspension_timeout;
}