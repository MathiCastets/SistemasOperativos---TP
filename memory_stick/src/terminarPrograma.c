#include "../include/terminarPrograma.h"

void terminar_programa_stick(int socket_servidor, int socket_km,t_log* logger){
    liberar_conexion(socket_servidor);
    liberar_conexion(socket_km);
    log_destroy(logger);

}