#include "../include/main.h"

int main(int argc, char* argv[]) {
    saludar("swap");

    int socket_kernel_memory;
    /*--------------------LOGGER---------------------------*/

    t_log* logger;


    if(argc!=2){
        printf("Cantitad de parametros incorrectos");
     
        return EXIT_FAILURE;
    }

    /*---------------------CONFIG--------------------*/

    crear_config(argv[1]);

    logger = log_create("swap.log","swap",true,log_level_from_string(obtener_log_level()));

if (swap_init_file(obtener_swap_file_path(), obtener_swap_file_size(), obtener_block_size()) == -1) {
        
        log_error(logger, "Error al inicializar archivo SWAP");
        log_destroy(logger);
        
        return EXIT_FAILURE;
}

   
     /*------------------ CONEXIÓN KERNEL MEMORY ------------------*/

    socket_kernel_memory= crear_conexion(logger,"Kernel Memory",obtener_ip_kernel_memory(),obtener_puerto_kernel_memory());
    
    if(socket_kernel_memory != -1){
    op_code handshake_swap = HANDSHAKE_SWAP;
    send_mensaje_handshake(socket_kernel_memory, handshake_swap, 1);
    log_info(logger, "## Conectado a Kernel Memory");
    } else {
    log_error(logger, "Fallo al conectar a Kernel Memory");
    
    swap_close();
    
    log_destroy(logger);
    return EXIT_FAILURE;
    }

    /*--------------- EL SWAP SE QUEDA ESPERANDO PEDIDOS ----------------*/

    while (1) {
    op_code codigo = obtener_op_code(socket_kernel_memory);

    
if(codigo == -1)
{
    log_error(logger,
        "Kernel Memory desconectado");
    break;
}
    switch (codigo) {

        case ESCRIBIR_BLOQUE_SWAP: {
    int nro_bloque;
    void* contenido;

    if (!recv_escribir_bloque_swap(socket_kernel_memory, &nro_bloque, &contenido)) {
        log_error(logger, "Error recibiendo bloque para escribir");
        break;
    }

    swap_write_block(nro_bloque, contenido);

    // --- LOG obligatorio ---
    log_info(logger, "## Escritura del bloque: %d", nro_bloque);

    send_escritura_swap_ok(socket_kernel_memory);
    free(contenido);
    break;
    }

    case LEER_BLOQUE_SWAP: {
    int nro_bloque;
    void* buffer = malloc(obtener_block_size());

    if (!recv_leer_bloque_swap(socket_kernel_memory, &nro_bloque)) {
        log_error(logger, "Error recibiendo bloque para leer");
        free(buffer);
        break;
    }

    swap_read_block(nro_bloque, buffer);

    // --- LOG obligatorio ---
    log_info(logger, "## Lectura del bloque: %d", nro_bloque);

    send_bloque_swap_leido(socket_kernel_memory, buffer, obtener_block_size());
    free(buffer);
    break;
    }

        default:
            log_warning(logger, "Código de operación desconocido en SWAP");
            break;
    }
}

    swap_close();
    log_destroy(logger);
    
    if(socket_kernel_memory != -1){
    liberar_conexion(socket_kernel_memory);
    }
    

    return 0;
}



  






