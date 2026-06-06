#ifndef CONFIG_SWAP_
#define CONFIG_SWAP_

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <commons/config.h>

typedef struct
{
    char *ip_kernel_memory;
    char *puerto_kernel_memory;
    char *log_level;

    char *swap_file_path;
    size_t swap_file_size;
    size_t block_size;
}t_config_swap;


extern t_config_swap config;

void crear_config(char* archivo_config);
char*  obtener_ip_kernel_memory();
char*  obtener_puerto_kernel_memory();

char*  obtener_log_level();

char* obtener_swap_file_path();
size_t obtener_swap_file_size();
size_t obtener_block_size();

#endif