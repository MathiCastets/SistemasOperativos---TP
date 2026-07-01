# Pruebas de Dispositivos de Entrada/Salida (I/O)

Esta carpeta contiene las pruebas destinadas a validar que los dispositivos de Entrada/Salida bloqueen de forma correcta al proceso que solicita el servicio, liberando la CPU de inmediato y permitiendo que otros procesos READY continúen su ejecución sin generar retrasos.

## 📂 Escenarios y Pruebas

### 1. Bloqueo por SLEEP
*   **Archivos**: `SLEEP_TEST.txt`
*   **Funcionamiento**: Un proceso ejecuta la llamada de sistema `SLEEP 5000` (5 segundos).
*   **Criterio de Éxito**:
    *   El proceso pasa inmediatamente del estado `EXEC` al estado `BLOCK` (asociado a la cola de I/O correspondiente).
    *   La CPU queda libre para ejecutar cualquier otro proceso listo.
    *   Pasados los 5 segundos de temporización, el proceso regresa al estado `READY`.

### 2. Entrada/Salida Concurrente (STDIN y STDOUT)
*   **Script de Inicio**: `IO_CONCURRENT_MASTER.txt`
*   **Archivos asociados**: `CONCURRENT_IO.txt`, `CONCURRENT_CPU.txt`
*   **Funcionamiento**:
    1.  Se lanza el proceso inicial `IO_CONCURRENT_MASTER.txt`.
    2.  Este inicializa al Proceso A (`CONCURRENT_IO.txt`) que solicita interactuar por consola utilizando la llamada `STDIN`, y al Proceso B (`CONCURRENT_CPU.txt`) que realiza un cómputo continuo.
    3.  Mientras el Proceso A espera a que el usuario digite los datos en la terminal del módulo I/O, se ejecuta concurrentemente el Proceso B.
*   **Criterio de Éxito**:
    *   El Proceso A queda bloqueado en el estado `BLOCK` correspondiente a la interfaz I/O.
    *   El Proceso B se ejecuta en la CPU de manera ininterrumpida y a la velocidad esperada, demostrando que la interfaz es no-bloqueante para el resto del sistema mientras espera la interacción con el usuario.
