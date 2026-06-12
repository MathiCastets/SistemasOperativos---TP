#ifndef SERVER_ESCUCHA_H_
#define SERVER_ESCUCHA_H_

#include <utils/hello.h>
#include <commons/log.h>
#include "../include/config_kernel_memory.h"
#include <stdio.h>
#include <commons/string.h>
#include <pthread.h>
#include "../include/procesos.h"
#include "../include/gestion_memoria.h"
#include "../include/logger_kernel_memory.h"
#include "../include/feature/swap.h"

typedef struct {
    t_log *logger;
    int socket_servidor;
    char *server_name;
} args_servidor;

typedef struct {
    t_log *logger;
    int cliente_fd;
    char *server_name;
} args_cliente;

void* servidor_escucha(void* args);

extern int socket_ks_push; // esto de aca es pura y exclusivamente para poder enviar el BSOD al Kernel Scheduler cuando se desconecte un Memory Stick

#endif
