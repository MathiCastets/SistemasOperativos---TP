# Pruebas de Memoria, MMU y Segmentación Pura

Esta carpeta contiene las pruebas destinadas a validar la correcta traducción de direcciones lógicas a físicas mediante segmentación pura, el funcionamiento de los algoritmos de asignación Best Fit y Worst Fit, la fragmentación física a través de múltiples Sticks de Memoria, y la detección de fallos de protección (Segmentation Fault).

## 📂 Escenarios y Pruebas

### 1. Asignación Best Fit vs. Worst Fit
*   **Script de Inicio**: `ALLOC_MASTER.txt`
*   **Archivos asociados**: `ALLOC_STRATEGY.txt`
*   **Funcionamiento**:
    1.  Se inicia `ALLOC_MASTER.txt`.
    2.  Se asignan cuatro segmentos de distintos tamaños: S1 (64B), S2 (32B), S3 (128B) y S4 (32B).
    3.  Se liberan S1 y S3 (quedando dos huecos libres: uno de 64B y otro de 128B).
    4.  Se intenta crear un nuevo segmento de 32B.
*   **Criterio de Éxito**:
    *   **Con Best Fit (`ALLOCATION_STRATEGY=BEST`)**: El nuevo segmento de 32B debe alojarse en el hueco del segmento liberado S1 (64B), dejando 32B libres en él, ya que es el que mejor se adapta.
    *   **Con Worst Fit (`ALLOCATION_STRATEGY=WORST`)**: El nuevo segmento de 32B debe alojarse en el hueco del segmento liberado S3 (128B), dejando 96B libres, ya que maximiza el tamaño de la fragmentación restante.

### 2. Acceso Cruzando Memory Sticks
*   **Script de Inicio**: `CROSS_STICKS_MASTER.txt`
*   **Archivos asociados**: `CROSS_STICKS.txt`
*   **Requisito previo**: Dos Memory Sticks de 128B cada uno conectados en red.
*   **Funcionamiento**: Se reserva un segmento grande de 200B que se extiende físicamente a través de ambos Sticks. Se realiza una escritura (`MOV_OUT`) y una lectura (`MOV_IN`) en la dirección física fronteriza (desplazamiento 127 y 128).
*   **Criterio de Éxito**:
    *   La CPU/MMU identifica que los bytes de la dirección lógica mapean a dos Sticks de memoria distintos.
    *   Se envían dos paquetes independientes a través de sockets TCP a cada Stick de Memoria.
    *   Los datos se consolidan de forma transparente y la CPU lee el valor sin corrupción ni interrupción.

### 3. Error de Acceso - Segmentation Fault (SEG_FAULT)
*   **Script de Inicio**: `SEG_FAULT_MASTER.txt`
*   **Archivos asociados**: `SEG_FAULT.txt`
*   **Funcionamiento**: El proceso aloja un segmento de 64B (`MEM_ALLOC 1 64`) e intenta realizar una escritura en la dirección lógica 65 (desplazamiento 65, fuera del límite del segmento).
*   **Criterio de Éxito**:
    *   La MMU de la CPU detecta el desbordamiento de límites: `desplazamiento (65) >= limite (64)`.
    *   La CPU aborta inmediatamente el ciclo de instrucción del proceso.
    *   El proceso es enviado de vuelta al Kernel Scheduler con causa de finalización fallida.
    *   El Kernel finaliza el proceso con el log obligatorio: `## (PID) finalizó su ejecución con motivo de Error: Segmentation Fault (SEG_FAULT)`.
