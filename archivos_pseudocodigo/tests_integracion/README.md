# Guía de Pruebas de Integración (Plug & Pray)

Este directorio contiene un conjunto de escenarios de prueba en pseudocódigo diseñados para validar la interacción entre los distintos módulos del sistema (*Kernel Scheduler*, *CPU*, *Kernel Memory*, *Memory Stick*, *IO* y *SWAP*).

## 🚀 Escenarios de Prueba

A continuación se detallan los casos de prueba incluidos, la funcionalidad que se está validando y las instrucciones para ejecutarlos.

---

### 📂 1. Prueba de Memoria y SWAP (`TEST_MEMORIA_Y_SWAP.txt`)
*   **Módulos involucrados**: CPU, Kernel Memory, Kernel Scheduler y SWAP.
*   **Propósito**: Validar que los segmentos de un proceso se guarden correctamente en SWAP cuando este entra en estado de suspensión (por ejemplo, al hacer un `SLEEP` largo) y que se recuperen en RAM sin pérdida ni corrupción de datos cuando se des-suspende.
*   **Flujo del Test**:
    1.  El proceso reserva un segmento de 32 bytes (`MEM_ALLOC 0 32`).
    2.  Asigna el valor `85` al registro `EBX` y lo escribe en la dirección física correspondiente a la dirección lógica 0 (`MOV_OUT`).
    3.  El proceso realiza una llamada de sistema `SLEEP 10000` (10 segundos). Esto provoca que el *Kernel Scheduler* lo envíe a la cola de bloqueados y, debido al tiempo configurado de suspensión, el *Kernel Memory* decida suspender el proceso liberando su RAM y enviando sus páginas/bloques al módulo de **SWAP**.
    4.  Transcurrido el tiempo del sleep, el proceso es des-suspendido, su segmento se recupera desde **SWAP** y se carga en RAM.
    5.  Se lee el valor de la dirección lógica 0 y se almacena en `ECX` (`MOV_IN`).
    6.  Se verifica mediante los logs de la CPU que `ECX` contiene el valor `85` (confirmando que la ida y vuelta a SWAP mantuvo la integridad de los datos).

---

### 📂 2. Prueba de Planificación y Mutex (`TEST_MUTEX_A.txt` y `TEST_MUTEX_B.txt`)
*   **Módulos involucrados**: CPU, Kernel Scheduler y Kernel Memory.
*   **Propósito**: Evaluar la planificación de corto plazo (FIFO/RR), las colas de bloqueo de Mutex y la sincronización entre procesos evitando condiciones de carrera.
*   **Flujo del Test**:
    1.  Se inician dos procesos concurrentes: Proceso A (`TEST_MUTEX_A.txt`) con prioridad mayor y Proceso B (`TEST_MUTEX_B.txt`) con prioridad menor (o en su defecto en planificación RR).
    2.  El Proceso A crea un mutex llamado `MUTEX_1` (`MUTEX_CREATE`) y lo bloquea (`MUTEX_LOCK`).
    3.  El Proceso A hace un `SLEEP 3000` para ceder la CPU.
    4.  El Proceso B se ejecuta e intenta adquirir el mismo mutex (`MUTEX_LOCK MUTEX_1`). Al estar tomado por el Proceso A, el *Kernel Scheduler* lo bloquea en la cola del mutex.
    5.  El Proceso A despierta, realiza sus operaciones y libera el mutex (`MUTEX_UNLOCK MUTEX_1`).
    6.  El *Kernel Scheduler* desbloquea al Proceso B, pasándolo a `READY` para que continúe su ejecución.

---

### 📂 3. Prueba de Interfaz de Entrada/Salida (`TEST_IO_STDIN_STDOUT.txt`)
*   **Módulos involucrados**: CPU, Kernel Scheduler, Kernel Memory y el módulo IO (STDIN/STDOUT).
*   **Propósito**: Verificar la integración con el proceso independiente de Entrada/Salida para lectura por teclado (`STDIN`) y escritura en pantalla/logs (`STDOUT`).
*   **Flujo del Test**:
    1.  El proceso reserva memoria para almacenar una cadena de caracteres (`MEM_ALLOC 0 64`).
    2.  Establece la dirección lógica en `EAX` (0) y el tamaño a leer/escribir en `EBX` (16 bytes).
    3.  Llama a `STDIN EAX EBX` para que el módulo de E/S solicite al usuario que escriba un texto por teclado.
    4.  La CPU y el Scheduler bloquean al proceso mientras el módulo de E/S lee los datos y los escribe en la dirección física de la memoria RAM del proceso.
    5.  Una vez completada la E/S, el proceso vuelve a `READY` y se ejecuta.
    6.  Llama a `STDOUT EAX EBX`, que lee la cadena guardada en RAM y la imprime en pantalla/logs a través del módulo de E/S.

---

### 📂 4. Prueba de Compactación Dinámica (`TEST_COMPACTACION.txt`)
*   **Módulos involucrados**: CPU, Kernel Memory, Memory Stick (RAM).
*   **Propósito**: Comprobar que el *Kernel Memory* realiza correctamente la compactación de la memoria principal cuando hay espacio libre suficiente pero está fragmentado de forma no contigua.
*   **Flujo del Test**:
    1.  Se reservan tres segmentos contiguos: Seg 0 (32 bytes), Seg 1 (32 bytes) y Seg 2 (32 bytes).
    2.  Se escribe un valor de control (`55`) en el Segmento 0 y otro (`99`) en el Segmento 2.
    3.  Se libera el Segmento 1 (`MEM_FREE 1`), dejando un "hueco" libre de 32 bytes en medio de los otros dos segmentos.
    4.  Se solicita reservar un nuevo Segmento 3 de 48 bytes (`MEM_ALLOC 3 48`).
    5.  Como el hueco libre en medio es de 32 bytes y no alcanza, pero el total libre en la memoria es $32 \text{ (del Seg 1)} + \text{espacio sobrante} \ge 48$, el *Kernel Memory* solicita al *Kernel Scheduler* suspender/frenar los procesos para realizar la **Compactación**.
    6.  Los segmentos 0 y 2 son reubicados en memoria física para quedar contiguos, eliminando la fragmentación.
    7.  Se verifica mediante `MOV_IN` que las lecturas en las nuevas direcciones físicas sigan devolviendo los valores de control correctos (`55` y `99`), demostrando que la compactación no dañó los datos originales.
