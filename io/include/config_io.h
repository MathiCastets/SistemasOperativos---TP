#ifndef CONFIG_IO_
#define CONFIG_IO_

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <commons/config.h>

typedef struct
{
    char *ip_kernel_scheduler;
    char *puerto_kernel_scheduler;
    char *log_level;

}t_config_io;


extern t_config_io config;

void crear_config(char* archivo_config);
char*  obtener_ip_kernel_scheduler();
char*  obtener_puerto_kernel_scheduler();

char*  obtener_log_level();

#endif