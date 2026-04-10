#include <utils/hello.h>
#include "../include/main.h"


int main(int argc, char* argv[]) {
    saludar("kernel_memory");

    t_log *logger = log_create("kernel_Memory.log","kernelMemory",1,LOG_LEVEL_DEBUG);

    //iniciamos con el servidor con el nombre del mismo y la ip 
    // y puerto que tiene asociado.
    int server_fd = inciarServidor(logger,"Kernel Memory", "127.0.0.1", "4444");
    log_info(logger,"Servidor listo para recibir cliente");


    while(server_escuchar(logger,"Kernel memory",server_fd));

    //while(1){
    ///    int cod_op = recibir_operacion(cliente_fd);

    //}

    return 0;
}


