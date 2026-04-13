#include "../include/main.h"

//Considerar que pueden haber varias CPUs funcionando a la vez (un memory stick puede estar conectado a varias CPU)
int main(int argc, char* argv[]) { // Debe iniciarse con ./bin/memory_stick [Archivo Config] [Tamaño]
    saludar("memory_stick");

    int socket_km= -1;
    int socket_servidor = -1; //Con el que escuchar a los distintos CPUs
    int socket_cpu = -1;
    void* espacio_memoria = NULL; //Inicializamos el puntero como NULL para evitar errores
    char* ip_cpu;
    char* puerto_cpu;
    char* ip_km;
    char* puerto_km;

    //Inicializo logger y config
    t_log* logger = NULL;
    t_config* config = NULL;

    logger = log_create("memory_stick.log","memoryStick",1,LOG_LEVEL_DEBUG);

    //Comprobamos que se hayan pasado los parametros correctamente
    if(argc!=3){
        log_error(logger, "Faltan parametros");
        terminar_programa(logger,config, socket_servidor);
        return EXIT_FAILURE;
    }

    /*--------------------RESERVA DE MEMORIA---------------------------*/
    int tam_memoria = atoi(argv[2]); //Convierto el tamaño recibido en numero

    espacio_memoria = malloc(tam_memoria);

    if (espacio_memoria == NULL) { //Caso de error: hubo un error al intentar reservar el espacio en memoria
        log_error(logger, "No se pudo reservar los %d bytes de memoria", tam_memoria);
        terminar_programa(logger, config, socket_servidor);
        return EXIT_FAILURE;
    }

    log_info(logger, "## Memory Stick de %d bytes conectada", tam_memoria);

    /*--------------------CONFIG---------------------------*/
    config = config_create(argv[1]);

    if(config==NULL){ //Si no se encontro el archivo, config devuelve NULL => termino el programa
        log_error(logger, "No se pudo leer el config");
        terminar_programa(logger, config, socket_servidor);
        return EXIT_FAILURE;
    }

    ip_cpu = config_get_string_value(config, "IP_CPU");
    puerto_cpu = config_get_string_value(config, "PUERTO_CPU");
    //Configs de MS a KM
    ip_km= config_get_string_value(config, "IP_KERNEL_MEMORY");
    puerto_km= config_get_string_value(config, "PUERTO_KM");

    /*---------------------CONEXION COMO CLIENTE (a KM)---------------------------*/
    log_info(logger,"Intentando conectarse al KM en: %s, Puerto %s", ip_km, puerto_km);

    socket_km= crear_conexion(logger, "Kernel Memory", ip_km, puerto_km);

    if(socket_km != -1){ //Si crear_conexion no fallo
            op_code handshake_memory_stick = HANDSHAKE_MEMORY_STICK;
            send_mensaje_handshake(socket_km, handshake_memory_stick, tam_memoria);
    } else {
        log_error(logger, "Fallo al conectar con KM");
    }

    /*---------------------CONEXION COMO SERVIDOR (CPU)---------------------------*/
    //iniciamos con el servidor con el nombre del mismo y la ip 
    // y puerto que tiene asociado.
    socket_servidor = inciarServidor(logger, "Memory Stick", ip_cpu, puerto_cpu);

    log_info(logger,"Servidor (MS) listo para recibir cliente");


    while(server_escuchar(logger,"Memory Stick",socket_servidor)); //TODO

    /*---------------------LIMPIEZA---------------------------*/
    free(espacio_memoria);

    if(socket_km != -1 && socket_km != 0){
        liberar_conexion(socket_km);
    }

    if(socket_cpu != -1){
        liberar_conexion(socket_cpu);
    }

    terminar_programa(logger, config, socket_servidor);
    return 0;
}