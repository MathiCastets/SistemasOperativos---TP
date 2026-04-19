#include <utils/hello.h>

int main(int argc, char* argv[]) {
    saludar("io");

    int socket= -1;
    char* ip_ks;
    char* puerto_ks;
    char* id;
    /*--------------------LOGGER---------------------------*/

    //Inicializo las variables
    t_log* logger = NULL; 
    t_config* config = NULL;

    logger = log_create("io.log","io",true,LOG_LEVEL_INFO);

    if(argc!=3){ // Validamos parametros
        log_error(logger, "Parametros incorrectos");
        terminar_programa(logger, config, socket);
        return EXIT_FAILURE;
    }

    log_info(logger,"Inicializo log de io");

    id = argv[2];

     /*--------------------CONFIG---------------------------*/
    config = config_create(argv[1]);

     if(config==NULL){ //Si no se encontro el archivo, config devuelve NULL => termino el programa
        log_error(logger, "No se pudo leer el config");
        terminar_programa(logger, config, socket);
        return EXIT_FAILURE;
    }

	//valor = config_get_string_value(config,"CLAVE"); //Le voy a pasar su ID como clave
	ip_ks = config_get_string_value(config,"IP_KERNEL_SCHEDULER");
	puerto_ks = config_get_string_value(config,"PUERTO_KERNEL_SCHEDULER");

    log_info(logger, "CPU: %s intentando conectar a IP: %s, puerto_ks: %s", id, ip_ks, puerto_ks);

    //Creo una conexion con el servidor, para eso paso el nombre del servidor,
    //la ip donde esta el servidor y el puerto de escucha del servidor.
    socket= crear_conexion(logger,"Kernel Scheduler",ip_ks,puerto_ks);
    
    op_code handshake_kernel_io = HANDSHAKE_IO;

    send_mensaje_handshake(socket,handshake_kernel_io,1);
   

    //Usamos la funcion para el cierre exitoso
    terminar_programa(logger, config, socket);


    return 0;
}
