#include <utils/hello.h>

int main(int argc, char* argv[]) {
    saludar("swap");

    int socket_kernel_memory;
    char* puerto_kernel_memory;
    char* ip_kernel_memory;


    /*--------------------LOGGER---------------------------*/

    t_log* logger;
    t_config* config;

    logger = log_create("swap.log","swap",true,LOG_LEVEL_INFO);

    log_info(logger,"Hola soy un log");


    if(argc!=2){
        printf("Cantitad de parametros incorrectos");
     
        return EXIT_FAILURE;
    }

    /*---------------------CONFIG--------------------*/
    config = config_create(argv[1]);

	ip_kernel_memory = config_get_string_value(config,"IP_KERNEL_MEMORY");
	puerto_kernel_memory = config_get_string_value(config,"PUERTO_KERNEL_MEMORY");





    //Creo una conexion con el servidor, para eso paso el nombre del servidor,
    //la ip donde esta el servidor y el puerto de escucha del servidor.
    socket_kernel_memory= crear_conexion(logger,"Kernel Memory",ip_kernel_memory,puerto_kernel_memory);
    op_code handshake_swap = HANDSHAKE_SWAP;
    send_mensaje_handshake(socket_kernel_memory,handshake_swap,1);

    return 0;
}



  






