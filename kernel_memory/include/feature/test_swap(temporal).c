#include "feature/swap.h"
#include "procesos.h"
#include "../../utils/src/utils/protocolos.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main() {
    
    int socket_fake = 0; 
    
    t_proceso* proceso_test = malloc(sizeof(t_proceso));
    proceso_test->pid = 1;
    proceso_test->path_instrucciones = strdup("test_instrucciones");
    proceso_test->tamanio_memoria = 64;
    proceso_test->memoria = malloc(proceso_test->tamanio_memoria);
    memset(proceso_test->memoria, 'A', proceso_test->tamanio_memoria);

   
    printf("TEST: suspender proceso...\n");
    
    printf("TEST: recuperar proceso...\n");
   

    printf("Primer byte de memoria: %c\n", ((char*)proceso_test->memoria)[0]);

    free(proceso_test->memoria);
    free(proceso_test->path_instrucciones);
    free(proceso_test);

    return 0;
}