#include <utils/hello.h>

int main(int argc, char* argv[]) {
    saludar("swap");

        int socket_km;
    char* puerto;
    char* ip;
    char* valor;

    /*--------------------LOGGER---------------------------*/

    t_log* logger;
    t_config* config;

    logger = log_create("swap.log","swap",true,LOG_LEVEL_INFO);

    log_info(logger,"Hola soy un log");



    /*---------------------CONFIG--------------------*/
    config = config_create("./swap.config");

	valor = config_get_string_value(config,"CLAVE");
	ip = config_get_string_value(config,"IP");
	puerto = config_get_string_value(config,"PUERTO");


    log_info(logger,valor);


    //Creo una conexion con el servidor, para eso paso el nombre del servidor,
    //la ip donde esta el servidor y el puerto de escucha del servidor.
    socket_km= crear_conexion(logger,"Kernel Memory",ip,puerto);

    return 0;
}
