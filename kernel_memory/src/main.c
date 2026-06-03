#include "../include/main.h"

char* scripts_basepath = NULL;

int main(int argc, char* argv[]) {
    saludar("kernel_memory");
    //iniciamos con el servidor con el nombre del mismo y la ip 
    // y puerto que tiene asociado.

    if(argc!=2){
        printf("Cantidad de parametros incorrecta. Terminando el programa...");
    
        return EXIT_FAILURE;
    }

    crear_config(argv[1]);
    crear_logger();

    scripts_basepath = obtener_scripts_basepath();
    DIR* dir = opendir(scripts_basepath);
    if (dir) {
        closedir(dir);
    } else {
        log_error(logger, "La ruta de SCRIPTS_BASEPATH ('%s') no es un directorio válido. Terminando el programa...", scripts_basepath);
        destruir_logger();
        return EXIT_FAILURE;
    }
    int segment_max_size = obtener_segment_max_size();
    char* allocation_strategy = obtener_allocation_strategy();
    int instruction_delay = obtener_instruction_delay();
    int compaction_delay = obtener_compaction_delay();
    
    log_info(logger, "Ruta de scripts basepath: %s", scripts_basepath);
    log_info(logger, "Tamaño maximo de segmento: %d", segment_max_size);
    log_info(logger, "Algoritmo de asignación de memoria: %s", allocation_strategy);
    log_info(logger, "Delay de instruccion: %d ms", instruction_delay);
    log_info(logger, "Delay de compactacion: %d ms", compaction_delay);


    inicializar_lista_memory_stick(); //haciendolo antes de inciar el servidor para que ya este listo para recibir conexiones de los sticks

    int socket_kernel_memory = inciarServidor(logger,"Kernel Memory",  obtener_ip_kernel_memory(), obtener_puerto_kernel_memory());
    if (socket_kernel_memory == -1) {
        log_error(logger, "Error al iniciar el servidor Kernel Memory. Terminando programa...");
        destruir_logger();
        return EXIT_FAILURE;
    }
  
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

    

    inicializar_lista_procesos();



    

    /*TODO
    * 1) realizar la logica para identificar qué stick se desconectó, eliminarlo de la lista de memory sticks y pasarle a facu el opcode BSOD
    
    * mockeo de pedidos de lectura y escritura desde scheduler. hacer los opcodes RESPUESTA HANDKSHAKE y que sean Ok o ERROR
    * 2) send guardar datos en kernel memory (esta en server escucha de kernel scheduler, fijarse ahi)
    * 3) send liberar estrcuturas
    * 
    * 4) send pedir dato memoria 
    * 
    * 5) send_allocar_memoria
    *   --> lo que yo le mando: o la direccion del registro, o -1
    * 
    * 6) send_liberar_espacio_en_memoria(socket, PID , IDsegmento a borrar) OJO en el planif.corto plazo esta mal
    *
    * 
    * 

    FUNCIONES SEGUN ENUNCIADO QUE TIENEN QUE ESTAR:
    creacion de proceso OK

    creacion de segmento TODO
        * algoritmo de seleccion de huecos
        * compactacion
    eliminacion de segmento TODO
    suspender proceso TODO
    des-suspender proceso TODO
    finalizar proceso TODO

    lectura de datos TODO
    escritura de datos TODO

    * devolver un valor fijo de espacio libre (mock) --> SEGMENTOS
    * contestar OK a lecturas y escrituras de memoria sin implementarlas --> STICK
    * 
    * HACER recv_etc en FETCH_INSTRUCCION y en PEDIR_CONTEXTO para no desempaquetar lo pedido ahi nomas
    * que en CONTEXTO se use recv_contexto en vez de desempaquetar todo ahi devuelta

    * EN LECTURA MEMORIA RECIBIR (dir_fisica, tamanio), NO LA DIR_LOGICA, EL ENUNCIADO ESTA MAL
    * branchear esta rama a otra asi dejo limpio esta y no queda con nombre descactualizado
    * 
    * 
    * HACER LISTA DE CLIENTES CONECTADOS??? (para identificar qué cliente se desconectó)
    *   en dicha lista, hacer un struct cliente con el socket, tipo de cliente y id si corresponde?

    arreglare este bug encontrado por dante
    10. kernel_memory/src/serverEscucha.c — mismatch de protocolo en SEGMENT_MAX_SIZE

Línea 50
// KM manda
send(socket_cliente, &tam_max_segmento, sizeof(int), 0);  // send CRUDO, 4 bytes

// CPU recibe (cpu/src/main.c:85-90):
op_code respuesta_km = obtener_op_code(socket_km);        // lee 4 bytes → se come el int como opcode
recv_mensaje_handshake(socket_km, &tam_max_segmento_global); // intenta leer más bytes que no existen
KM usa send() directo. CPU usa el protocolo de paquetes (obtener_op_code + recv_mensaje_handshake). Los primeros 4 bytes que manda KM (el valor del segmento) son interpretados por CPU como un op_code. Después recv_mensaje_handshake intenta leer el payload del paquete, que no existe → bloqueo o basura.

    
    */
    
    pthread_join(tid_servidor, NULL);
    int sockets_a_cerrar[] = {socket_kernel_memory};
    terminar_programa(NULL, sockets_a_cerrar, 1);
    destruir_logger();

    return 0;
}