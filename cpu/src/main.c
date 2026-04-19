#include "../include/main.h"



int main(int argc, char* argv[]) { //Al ejecutarse recibe la direccion del config y su identificador para poder comunicarse con los demas

    saludar("cpu");

    char* id_cpu; //id propia del cpu

    int socket_ms = -1;  //Socket para Memory Stick
    int socket_ks = -1;  //Socket para Kernel Scheduler
    int socket_km = -1; //Socket para Kernel memory
    
    char* ip_ms;
    char* ip_ks;
    char* ip_km;

    char* puerto_ms;
    char* puerto_ks;
    char* puerto_km;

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
	ip_ms = config_get_string_value(config,"IP_MEMORY_STICK");
	puerto_ms = config_get_string_value(config,"PUERTO_MEMORY_STICK");

	ip_ks = config_get_string_value(config,"IP_KERNEL_SCHEDULER");
	puerto_ks = config_get_string_value(config,"PUERTO_KERNEL_SCHEDULER");

    ip_km = config_get_string_value(config,"IP_KERNEL_MEMORY");
	puerto_km = config_get_string_value(config,"PUERTO_KERNEL_MEMORY");

    log_info(logger, "CPU: %s intentando conectar a Memory Stick en IP: %s, puerto: %s", id_cpu, ip_ms, puerto_ms);

    /*---------------------CONEXION A MEMORY STICK---------------------------*/
    //Creo una conexion con el servidor Memory Stick
    socket_ms = crear_conexion(logger, "Memory Stick", ip_ms, puerto_ms);

    if(socket_ms != 0){
        send_mensajeConexion(socket_ms, id_cpu);
        log_info(logger, "Conectado a Memory Stick");
    } else {
        log_error(logger, "Fallo al conectar a Memory Stick");
    }

   

    /*---------------------CONEXION A KERNEL SCHEDULER---------------------------*/
    //Creo una conexion con el servidor Kernel Scheduler
    log_info(logger, "CPU: %s intentando conectar a Kernel Scheduler en IP: %s, puerto: %s", id_cpu, ip_ks, puerto_ks);

    socket_ks = crear_conexion(logger, "Kernel Scheduler", ip_ks, puerto_ks);

    
    if(socket_ks != 0){
        op_code handshake_cpu = HANDSHAKE_CPU;
        int id_cpu_int = atoi(id_cpu);
        send_mensaje_handshake(socket_ks, handshake_cpu, id_cpu_int);
        log_info(logger, "Conectado a Kernel Scheduler");
    } else {
        log_error(logger, "Fallo al conectar a Kernel Scheduler");
    }

     /*---------------------CONEXION A KERNEL MEMORY---------------------------*/
    socket_km = crear_conexion(logger, "Kernel Memory", ip_km, puerto_km);


     if(socket_km != 0){
        op_code handshake_cpu = HANDSHAKE_CPU;
        int id_cpu_int = atoi(id_cpu);
        send_mensaje_handshake(socket_km, handshake_cpu, id_cpu_int);
        log_info(logger, "Conectado a Kernel Memory");
    } else {
        log_error(logger, "Fallo al conectar a Kernel Memory");
    }


    /*---------------------LOGICA DEL CPU---------------------------*/
    // TODO: Implementar logica del CPU aqui

    //Usamos la funcion para el cierre exitoso
    terminar_programa(logger, config, socket_ms);
    
    //TODO: funcion auxiliearn en limpieza.c para cerrar varios sockets de una
    liberar_conexion(socket_ks);
    liberar_conexion(socket_km);

    return 0;
}