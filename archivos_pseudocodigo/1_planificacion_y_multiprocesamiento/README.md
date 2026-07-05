# Pruebas de Planificación y Multiprocesamiento

Esta carpeta contiene las pruebas diseñadas para validar el correcto funcionamiento de los planificadores de corto, mediano y largo plazo del *Kernel Scheduler* y la correcta atención de interrupciones síncronas en la *CPU*.

## 📂 Escenarios y Pruebas

### 1. Planificación FIFO
*   **Configuración**: `PLANIFICATION_ALGORITHM=FIFO`
*   **Script de Inicio**: `FIFO_MASTER.txt`
*   **Archivos asociados**: `FIFO_P1.txt`, `FIFO_P2.txt`, `FIFO_P3.txt`
*   **Funcionamiento**: Al iniciar el proceso inicial con `FIFO_MASTER.txt`, este llama a `INIT_PROC` para inicializar concurrentemente los tres procesos de duraciones largas. Al ser FIFO, se deben ejecutar de principio a fin según su orden de llegada, sin desalojo.
*   **Criterio de Éxito**:
    *   Los logs del Scheduler deben mostrar transiciones estrictas en orden de llegada: `NEW -> READY -> EXEC`.
    *   Ningún proceso debe ser interrumpido ni desalojado por el camino, a menos que realice un bloqueo voluntario.

### 2. Planificación Round Robin (RR)
*   **Configuración**: `PLANIFICATION_ALGORITHM=RR`, `RR_QUANTUM=1000` (1 segundo).
*   **Script de Inicio**: `RR_MASTER.txt`
*   **Archivos asociados**: `RR_P1.txt`, `RR_P2.txt`
*   **Funcionamiento**: Al iniciar el proceso inicial con `RR_MASTER.txt`, este inicializa los dos procesos intensivos de CPU que corren en un bucle infinito. Cada uno debe ser desalojado al agotarse su quantum.
*   **Criterio de Éxito**:
    *   Cada proceso se ejecuta durante exactamente 1 segundo.
    *   Se debe ver el log: `## (PID) - Desalojado por fin de quantum`.
    *   Ambos procesos deben alternar equitativamente en la CPU.

### 3. Colas Multinivel (CMN) con Desalojo
*   **Configuración**: `PLANIFICATION_ALGORITHM=CMN`, `QUEUES_ALGORITHMS=[FIFO,RR]`, `RR_QUANTUM=1000`, `QUEUE_PREEMPTION=TRUE`.
*   **Script de Inicio**: `CMN_MASTER.txt`
*   **Archivos asociados**: `CMN_P_Bajo.txt` (Prioridad 1), `CMN_P_Alto.txt` (Prioridad 0).
*   **Funcionamiento**: `CMN_MASTER.txt` lanza primero el proceso de prioridad baja (1). Tras un segundo, lanza el de prioridad alta (0).
*   **Criterio de Éxito**:
    *   La CPU que ejecuta el proceso de prioridad 1 es interrumpida de inmediato.
    *   El proceso de prioridad 1 vuelve a la cola `READY` de su respectivo nivel.
    *   El proceso de prioridad 0 pasa a ejecutarse.
    *   Se visualiza el log: `## (PID) Prioridad: 1 - Desalojado por cola más prioritaria por el proceso (PID) con prioridad 0`.

### 4. Colas Multinivel (CMN) SIN Desalojo
*   **Configuración**: Igual que el anterior, pero con `QUEUE_PREEMPTION=FALSE`.
*   **Script de Inicio**: `CMN_MASTER.txt`
*   **Criterio de Éxito**:
    *   El proceso de prioridad 0 espera en su cola de `READY`.
    *   El proceso de prioridad 1 continúa ejecutándose en la CPU y solo cede el control voluntariamente al finalizar (`EXIT`) o bloquearse.
