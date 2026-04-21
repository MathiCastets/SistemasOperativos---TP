#include <utils/hello.h>
#include "../include/main.h"
#include "../include/serverEscucha.h"
#include <pthread.h>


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

    pthread_t tid_servidor;
    args_servidor contexto_servidor = {
        .logger = logger,
        .socket_servidor = socket_kernel_memory,
        .server_name = "Kernel Memory"
    };

    if(pthread_create(&tid_servidor, NULL, servidor_escucha, &contexto_servidor) != 0){
        log_error(logger, "Error al crear thread servidor");
        return EXIT_FAILURE;
    }

    /*---------------------LOGICA PRINCIPAL---------------------------*/
    pthread_join(tid_servidor, NULL);

    return 0;
}


