#include <utils/hello.h>
#include "../include/main.h"

int main(int argc, char* argv[]) {
    saludar("kernel_scheduler");

    int socket_km;
    char* puerto;
    char* ip;
    char* valor;

    /*--------------------LOGGER---------------------------*/

    t_log* logger;
    t_config* config;

    logger = log_create("kernel_scheduler.log","kernel_scheduler",true,LOG_LEVEL_INFO);


    if(argc!=3){
        printf("Cantitad de parametros incorrectos");
     
        return EXIT_FAILURE;
    }

    /*---------------------CONFIG--------------------*/
    config = config_create(argv[1]);

	ip = config_get_string_value(config,"IP");
	puerto = config_get_string_value(config,"PUERTO");


    //Creo una conexion con el servidor, para eso paso el nombre del servidor,
    //la ip donde esta el servidor y el puerto de escucha del servidor.
    socket_km= crear_conexion(logger,"Kernel Memory",ip,puerto);
    
    op_code handshake_kernel = HANDSHAKE_KERNEL_SCHEDULER;

    send_mensaje_handshake(socket_km, handshake_kernel, 1);

    return 0;
}
