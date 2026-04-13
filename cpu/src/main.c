#include <utils/hello.h>



int main(int argc, char* argv[]) { //Al ejecutarse recibe la direccion del config y su identificador para poder comunicarse con los demas

    saludar("cpu");

    int socket_ms = -1; //Inicializo como socket invalido para evitar posibles core dump
    char* puerto;
    char* ip;
    char* id_cpu;
    /*--------------------LOGGER---------------------------*/

    //Inicializo las variables
    t_log* logger = NULL; 
    t_config* config = NULL;

    logger = log_create("cpu.log","cpu",true,LOG_LEVEL_INFO);

    if(argc!=3){//Si no recibo el config y el identificador por argumento, entonces esta mal inicializado.
        log_error(logger, "Cantidad de parametros incorrecta");
        terminar_programa(logger, config, socket_ms);
        return EXIT_FAILURE;
    }

    log_info(logger,"Inicializacion del log de CPU");

    id_cpu = argv[2];

    /*---------------------CONFIG--------------------*/
    config = config_create(argv[1]); //"./cpu.config"
    
    if(config==NULL){ //Si no se encontro el archivo, config devuelve NULL => termino el programa
        log_error(logger, "No se pudo leer el config");
        terminar_programa(logger, config, socket_ms);
        return EXIT_FAILURE;
    }

	//valor = config_get_string_value(config,"CLAVE"); //Le voy a pasar su ID como clave
	ip = config_get_string_value(config,"IP");
	puerto = config_get_string_value(config,"PUERTO");

    log_info(logger, "CPU: %s intentando conectar a IP: %s, puerto: %s", id_cpu, ip, puerto);

    //Creo una conexion con el servidor, para eso paso el nombre del servidor,
    //la ip donde esta el servidor y el puerto de escucha del servidor.
    socket_ms= crear_conexion(logger,"Memory Stick",ip,puerto);
    
    send_mensajeConexion(socket_ms,id_cpu);
   

    //Usamos la funcion para el cierre exitoso
    terminar_programa(logger, config, socket_ms);
    return 0;
}