#ifndef CONFIG_KERNEL_MEMORY_
#define CONFIG_KERNEL_MEMORY_

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <commons/config.h>

typedef struct
{
    char *ip_kernel_memory;
    char *puerto_kernel_memory;
    char *log_level;
    int segment_max_size;
    char *allocation_strategy;
    int instruction_delay;
    int compaction_delay;
    char *scripts_basepath;
}t_config_kernel_memory;

extern t_config_kernel_memory config;

void crear_config(char* archivo_config);
char*  obtener_ip_kernel_memory();
char*  obtener_puerto_kernel_memory();
char*  obtener_log_level();
int obtener_segment_max_size();
char* obtener_allocation_strategy();
int obtener_instruction_delay();
int obtener_compaction_delay();
char* obtener_scripts_basepath();

#endif