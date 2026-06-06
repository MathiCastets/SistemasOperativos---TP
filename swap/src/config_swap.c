#include "../include/config_swap.h"

t_config_swap config; 

void crear_config(char* archivo_config){
    t_config* config_temporal = config_create(archivo_config);
    if (config_temporal == NULL){
        fprintf(stderr, "ERROR: Archivo de configuración no encontrado en: \"%s\"\n", archivo_config);
        return;
    }

    

    config.ip_kernel_memory = strdup(config_get_string_value(config_temporal, "IP_KERNEL_MEMORY"));
    config.puerto_kernel_memory = strdup(config_get_string_value(config_temporal, "PUERTO_KERNEL_MEMORY"));
    config.log_level = strdup(config_get_string_value(config_temporal, "LOG_LEVEL"));

    config.swap_file_path = strdup(config_get_string_value(config_temporal, "SWAP_FILE_PATH"));
    config.swap_file_size = config_get_int_value(config_temporal, "SWAP_FILE_SIZE");
    config.block_size = config_get_int_value(config_temporal, "BLOCK_SIZE");

    config_destroy(config_temporal);
    return;
};

char* obtener_ip_kernel_memory(){
    return config.ip_kernel_memory;
}

char*  obtener_puerto_kernel_memory(){
    return config.puerto_kernel_memory;
}


char* obtener_log_level(){
    return config.log_level;
}


char* obtener_swap_file_path(){
     return config.swap_file_path; 
     }

size_t obtener_swap_file_size() { 
    return config.swap_file_size; 
}

size_t obtener_block_size() { 
    return config.block_size; 
}