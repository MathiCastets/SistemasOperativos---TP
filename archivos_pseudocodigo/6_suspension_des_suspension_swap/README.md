# Pruebas de Suspensión, Des-suspensión y Módulo SWAP

Esta carpeta contiene las pruebas orientadas a validar el ciclo de vida completo de un proceso en estado de suspensión (por mediano plazo), su paso de RAM a disco en formato no contiguo de bloques, y la re-asignación posterior con consistencia de datos.

## 📂 Escenarios y Pruebas

### 1. Suspensión por Timeout de Bloqueo
*   **Configuración**: `SUSPENSION_TIMEOUT=5000` (5 segundos).
*   **Script de Inicio**: `TIMEOUT_MASTER.txt`
*   **Archivos asociados**: `TIMEOUT_SUSP.txt`
*   **Funcionamiento**:
    1.  Se inicia el proceso inicial `TIMEOUT_MASTER.txt`.
    2.  Este inicializa a `TIMEOUT_SUSP.txt`, el cual realiza una llamada de Entrada/Salida larga mediante `STDIN`.
    3.  No se ingresan datos por teclado en la terminal del módulo I/O durante más de 5 segundos.
*   **Criterio de Éxito**:
    *   Pasados los 5 segundos de espera en `BLOCK`, el *Kernel Scheduler* inicia la transición a `SUSP_BLOCKED`.
    *   Envía la directiva de suspensión a *Kernel Memory*.
    *   *Kernel Memory* lee los datos de RAM del proceso y escribe bloque por bloque en el archivo del proceso independiente de **SWAP**.
    *   Logs esperados en el proceso SWAP: `## Escritura del bloque: <NRO_BLOQUE>`.
    *   El espacio en los Memory Sticks de la RAM del proceso suspendido se libera físicamente, permitiendo que otros procesos lo usen.

### 2. Des-suspensión y Consistencia de Datos
*   **Script de Inicio**: `CONSISTENCY_MASTER.txt`
*   **Archivos asociados**: `CONSISTENCY_TEST.txt`
*   **Funcionamiento**:
    1.  Se inicia el proceso inicial `CONSISTENCY_MASTER.txt`.
    2.  Este inicializa a `CONSISTENCY_TEST.txt`, el cual reserva un segmento (`MEM_ALLOC 0 32`), asigna el valor `99` al registro `EAX` y lo escribe con `MOV_OUT`.
    3.  Invoca un `SLEEP 10000` (10 segundos) provocando la suspensión del proceso. Sus datos viajan al archivo de **SWAP**.
    4.  Transcurrido el tiempo, el proceso regresa a la cola de `READY`. Al haber memoria física disponible, se lee del **SWAP** bloque a bloque y se reubica el segmento en la memoria RAM principal.
    5.  El proceso continúa su ejecución y ejecuta `MOV_IN EBX` desde la dirección lógica 0.
*   **Criterio de Éxito**:
    *   El registro `EBX` debe contener exactamente el valor `99`.
    *   Se comprueba la consistencia de datos de extremo a extremo (de RAM a SWAP y de regreso a RAM).
