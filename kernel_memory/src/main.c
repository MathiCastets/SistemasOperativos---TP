#include "../include/main.h"

int main(int argc, char* argv[]) {
    saludar("kernel_memory");

    t_log *logger;

    //iniciamos con el servidor con el nombre del mismo y la ip 
    // y puerto que tiene asociado.

    if(argc!=2){
        printf("Cantidad de parametros incorrecta");
    
        return EXIT_FAILURE;
    }


    crear_config(argv[1]);
    logger = log_create("kernel_memory.log","kernelMemory",1,log_level_from_string(obtener_log_level()));

    int socket_kernel_memory = inciarServidor(logger,"Kernel Memory",  obtener_ip_kernel_memory(), obtener_puerto_kernel_memory());
  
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
    

    //inicializacion de estructuras basicas
    char* scripts_Basepath = obtener_scripts_basepath();
    int segment_max_size = obtener_segment_max_size();
    char* allocation_strategy = obtener_allocation_strategy();
    int instruction_delay = obtener_instruction_delay();
    int compaction_delay = obtener_compaction_delay();
    
    log_info(logger, "Ruta de scripts basepath: %s", scripts_Basepath);
    log_info(logger, "Tamaño maximo de segmento: %d", segment_max_size);
    log_info(logger, "Algoritmo de asignación de memoria: %s", allocation_strategy);
    log_info(logger, "Delay de instruccion: %d ms", instruction_delay);
    log_info(logger, "Delay de compactacion: %d ms", compaction_delay);


    t_list* lista_procesos = list_create();
    





    /*
    //TODO: 
    * lograr recibir la del scheduler la llamada a la funcion crear_proceso
    enviarle el PCB completo e inicializado
    * recibir el pedido de nueva instruccion desde CPU y enviarsela (usando el pid y el PC que me manda)
    //AHORA: con el mock, cada vez que la CPU me pide una instruccion, le mando la misma (pid0.txt) y le hago un log de lo que me pidio
     * luego, cuando reciba el actualizar contexto, hago un log del PID y el PC que me mandan
     * por ultimo, destruir el contexto recibido para evitar memory leaks
     * LO QUE TENGO QUE HACER:
     * al recibir el pid JUNTO CON SU PATH desde KS, crear el PCB con su tabla de segmentos vacia, y agregarlo a la lista de procesos
     * luego, al recibir el pedido de instruccion desde CPU, buscar el path correspondiente al pid, y enviarle la instruccion correspondiente a su PC

    */





    
    pthread_join(tid_servidor, NULL);
    int sockets_a_cerrar[] = {socket_kernel_memory};
    terminar_programa(logger, sockets_a_cerrar, 1);

    return 0;
}