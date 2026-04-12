#include "./limpieza.h"

void terminar_programa(t_log* logger, t_config* config, int socket){ //Funcion para limpiar memoria al cerrar los modulos
    if (logger != NULL) {
        log_destroy(logger);
    }
    if (config != NULL) {
        config_destroy(config);
    }
    if (socket != -1) {
        liberar_conexion(socket);
    }
}