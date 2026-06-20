#ifndef SERVER_ESCUCHA_H_
#define SERVER_ESCUCHA_H_

#include <utils/hello.h>
#include <commons/log.h>
#include <utils/protocolos.h>
#include "memory_storage.h"

typedef struct {
    t_log* logger;
    int socket_km;
    t_memory_storage* storage;
} t_args_kernel_memory;

int server_escuchar(t_log*logger, char* server_name,int socket_servidor, t_memory_storage* storage);
void* escuchar_kernel_memory(void* args);

#endif
