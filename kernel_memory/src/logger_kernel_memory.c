#include "../include/logger_kernel_memory.h"
#include "../include/config_kernel_memory.h"
#include <stdlib.h>

t_log* logger = NULL;

void crear_logger() {
    logger = log_create("kernel_memory.log", "kernelMemory", 1, log_level_from_string(obtener_log_level()));
}

void destruir_logger() {
    if (logger != NULL) {
        log_destroy(logger);
        logger = NULL;
    }
}
