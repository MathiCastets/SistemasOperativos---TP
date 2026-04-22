#include "../include/config_io.h"

t_config_io config; 

void crear_config(char* archivo_config){
    t_config* config_temporal = config_create(archivo_config);
    if (config_temporal == NULL){
        fprintf(stderr, "ERROR: Archivo de configuración no encontrado en: \"%s\"\n", archivo_config);
        return;
    }

    

    config.ip_kernel_scheduler = strdup(config_get_string_value(config_temporal, "IP_KERNEL_SCHEDULER"));
    config.puerto_kernel_scheduler = strdup(config_get_string_value(config_temporal, "PUERTO_KERNEL_SCHEDULER"));
    config.log_level = strdup(config_get_string_value(config_temporal, "LOG_LEVEL"));


    config_destroy(config_temporal);
    return;
};

char* obtener_ip_kernel_scheduler(){
    return config.ip_kernel_scheduler;
}

char*  obtener_puerto_kernel_scheduler(){
    return config.puerto_kernel_scheduler;
}


char* obtener_log_level(){
    return config.log_level;
}


