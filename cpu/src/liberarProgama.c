#include "../include/liberarProgama.h"

void liberar_programa(int socket_km,int socket_ks,int socket_ms,t_log *logger){
    liberar_conexion(socket_km);
    liberar_conexion(socket_ks);
    liberar_conexion(socket_ms);
    log_destroy(logger);
 }