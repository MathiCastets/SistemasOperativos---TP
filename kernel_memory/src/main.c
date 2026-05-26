#include "../include/main.h"

t_log *logger = NULL;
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
    logger = log_create("kernel_memory.log","kernelMemory",1,log_level_from_string(obtener_log_level()));

    scripts_basepath = obtener_scripts_basepath();
    DIR* dir = opendir(scripts_basepath);
    if (dir) {
        closedir(dir);
    } else {
        log_error(logger, "La ruta de SCRIPTS_BASEPATH ('%s') no es un directorio válido. Terminando el programa...", scripts_basepath);
        log_destroy(logger);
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

    * 1) recibir el pedido de nueva instruccion desde CPU y enviarsela (usando el pid y el PC que me manda)
        se llama send init proc
    * 
    * 
    * 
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
    * 
    */

/*

    * poner en server escuchar case SEND_INIT_PROC
    * crear bool prot_inic PROC_INIT returnee 1 o -1 si lo creó o no


*/



    
    pthread_join(tid_servidor, NULL);
    int sockets_a_cerrar[] = {socket_kernel_memory};
    terminar_programa(logger, sockets_a_cerrar, 1);

    return 0;
}