#include "../include/serverEscucha.h"

static void procesarConexion(t_log *logger, char* server_name, int socket_cliente){
    op_code cop;

    while(socket_cliente != -1){


        if(recv(socket_cliente, &cop,sizeof(op_code),0) != sizeof(op_code)){
            log_info(logger,"disconect");
            return;
        }

            
        switch (cop)
        {
        case MENSAJE:
            char* mensaje;

            if(!recv_mensajeConexion(socket_cliente,&mensaje)){
               
                log_error(logger,"Fallo");
            }

            log_info(logger,"Me llego este mensaje %s\n",mensaje);

            free(mensaje);
            break;
        
        default:
            break;
        }
    }

    log_warning(logger, "El cliente se desconecto de %s server", server_name);
    return;
}


int server_escuchar(t_log*logger, char* server_name,int socket_servidor){
    
    int cliente_fd = esperar_cliente(logger,"Kernel Memory",socket_servidor);
    procesarConexion(logger,server_name,cliente_fd);

    return 0;

}

