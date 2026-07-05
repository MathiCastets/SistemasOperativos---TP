# Pruebas de Multiprocesamiento Concurrente y Selección de Víctimas

Esta carpeta contiene los escenarios avanzados diseñados para probar la concurrencia física (múltiples CPUs reales ejecutando en paralelo) en la planificación, sincronización y acceso compartido a recursos.

## 📂 Escenarios y Pruebas

### 1. Selección de Víctima de Menor Prioridad en Desalojo Multiprocesador
*   **Configuración**: Módulo CPU configurado con 2 núcleos/CPUs activos. Algoritmo de planificación `CMN` y `QUEUE_PREEMPTION=TRUE`.
*   **Script de Inicio**: `VICTIMA_MASTER.txt`
*   **Archivos asociados**: `P1_BAJA.txt` (Prioridad 3), `P2_MEDIA.txt` (Prioridad 2), `P3_ALTA.txt` (Prioridad 1).
*   **Funcionamiento**:
    1.  Se ejecuta `VICTIMA_MASTER.txt`.
    2.  Se ejecutan `P1_BAJA` en la CPU 0 y `P2_MEDIA` en la CPU 1 de forma paralela.
    3.  Pasa al estado `READY` el nuevo proceso `P3_ALTA`.
*   **Criterio de Éxito**:
    *   El planificador determina qué CPU aloja al proceso de menor prioridad global (la prioridad numéricamente más alta, que es `P1_BAJA` con prioridad 3).
    *   Envía la señal de interrupción síncrona únicamente a la CPU 0.
    *   El proceso `P1_BAJA` es desalojado y enviado a su cola `READY`.
    *   `P3_ALTA` entra a ejecutarse en la CPU 0.
    *   La CPU 1 sigue corriendo `P2_MEDIA` sin interrupción alguna.

### 2. Carrera Concurrente por un Mutex Compartido
*   **Script de Inicio**: `MUTEX_RACE_MASTER.txt`
*   **Archivos asociados**: `LOCK_A.txt`, `LOCK_B.txt`
*   **Funcionamiento**: Dos procesos corriendo en paralelo en dos CPUs distintas intentan adquirir simultáneamente un mismo mutex llamado `MutexGlobal`.
*   **Criterio de Éxito**:
    *   Los semáforos y bloqueos internos en el código del Scheduler aseguran la exclusión mutua atómica.
    *   Solo una de las CPUs recibe la confirmación de éxito de bloqueo.
    *   La otra CPU recibe un fallo, suspende su proceso, lo coloca en la cola de `BLOCK` del mutex, y el núcleo de CPU queda libre para planificar otro proceso `READY` inmediatamente.

### 3. Liberación de CPU por Syscalls de E/S Concurrentes
*   **Script de Inicio**: `IO_RELEASE_MASTER.txt`
*   **Archivos asociados**: `IO_RELEASE_A.txt`, `IO_RELEASE_B.txt`
*   **Funcionamiento**: Se ejecutan en paralelo múltiples procesos que realizan ráfagas muy cortas de CPU seguidas de llamadas rápidas a `SLEEP`.
*   **Criterio de Éxito**:
    *   Al llamar a `SLEEP`, la CPU se libera de manera inmediata.
    *   El planificador asigna al instante otro proceso en espera sin provocar retrasos ni esperas activas (busy waiting) en los núcleos de CPU. Ambas CPUs permanecen ocupadas de manera óptima.

### 4. Acceso Concurrente Multihilo a Memory Sticks
*   **Script de Inicio**: `MEM_CONCURRENCY_MASTER.txt`
*   **Archivos asociados**: `MEM_WRITE.txt`, `MEM_READ.txt`
*   **Funcionamiento**: Dos procesos corren en paralelo en distintas CPUs. Uno escribe continuamente a una dirección física de memoria y el otro lee del mismo Memory Stick.
*   **Criterio de Éxito**:
    *   El servidor multihilo de *Kernel Memory* serializa de forma segura y consistente las peticiones TCP paralelas.
    *   Se completan las lecturas y escrituras sin colisiones de sockets, Segmentation Faults erróneos ni bloqueos mutuos (deadlocks).
