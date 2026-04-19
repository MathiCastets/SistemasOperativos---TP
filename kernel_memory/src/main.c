#include <utils/hello.h>
#include "../include/main.h"


int main(int argc, char* argv[]) {
    saludar("kernel_memory");

    t_log *logger = log_create("kernel_memory.log","kernelMemory",1,LOG_LEVEL_DEBUG);
    t_config *config;
    char *puerto_kernel_memory;
    char *ip_kernel_memory;

    //iniciamos con el servidor con el nombre del mismo y la ip 
    // y puerto que tiene asociado.

    if(argc!=2){
        log_error(logger, "Cantidad de parametros incorrecta");
    
        return EXIT_FAILURE;
    }

    config = config_create(argv[1]);

    ip_kernel_memory = config_get_string_value(config,"IP_KERNEL_MEMORY");
    puerto_kernel_memory = config_get_string_value(config,"PUERTO_KERNEL_MEMORY");

    int socket_kernel_memory = inciarServidor(logger,"Kernel Memory", ip_kernel_memory, puerto_kernel_memory);
    log_info(logger,"Servidor listo para recibir cliente");


    //while(server_escuchar(logger,"Kernel memory",socket_kernel_memory));

    while(1){
      server_escuchar(logger,"Kernel memory",socket_kernel_memory);

    }

    return 0;
}


