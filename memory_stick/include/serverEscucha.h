#ifndef SERVER_ESCUCHA_H_
#define SERVER_ESCUCHA_H_

#include <utils/hello.h>
#include <commons/log.h>
#include <utils/protocolos.h>
#include "memory_storage.h"


int server_escuchar(t_log*logger, char* server_name,int socket_servidor, t_memory_storage* storage);

#endif

