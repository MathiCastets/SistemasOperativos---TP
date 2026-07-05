# Pruebas de Sincronización y Mutex (Herencia de Prioridades)

Esta carpeta contiene los escenarios diseñados para verificar la correcta implementación del algoritmo de **Herencia de Prioridades** para resolver el problema clásico de Inversión de Prioridades sobre semáforos/mutexes mutuos en el planificador.

## 📂 Escenarios y Pruebas

### 1. Inversión de Prioridades con 3 Niveles
*   **Script de Inicio**: `MUTEX_MASTER.txt`
*   **Archivos asociados**: `P_Baja.txt` (Prioridad 3), `P_Media.txt` (Prioridad 2), `P_Alta.txt` (Prioridad 1).
*   **Funcionamiento**:
    1.  Se ejecuta `MUTEX_MASTER.txt`.
    2.  Inicia el proceso `P_Baja` y adquiere un mutex llamado `MutexA` (`MUTEX_LOCK MutexA`).
    3.  `MUTEX_MASTER.txt` hace un sleep corto y lanza `P_Alta`. `P_Alta` pasa al estado `READY`. Al ser más prioritario, desaloja inmediatamente a `P_Baja` y entra en ejecución.
    4.  `P_Alta` intenta adquirir el mismo mutex `MutexA`. Como está retenido por `P_Baja`, el proceso `P_Alta` es bloqueado (`BLOCK`).
    5.  `MUTEX_MASTER.txt` lanza `P_Media` (Prioridad 2) el cual pasa a `READY` y comienza a correr un bucle intensivo.
*   **Criterio de Éxito**:
    *   **Con Herencia de Prioridades (Correcto)**: En cuanto `P_Alta` se bloquea intentando tomar el mutex ocupado por `P_Baja`, el *Kernel Scheduler* debe elevar temporalmente la prioridad de `P_Baja` a 1 (hereda la prioridad de `P_Alta`).
    *   Esto hace que `P_Baja` sea planificado y se ejecute **antes** que `P_Media`, evitando que `P_Media` la retrase de manera indefinida.
    *   Al ejecutar `P_Baja` la instrucción `MUTEX_UNLOCK MutexA`, el mutex se libera, `P_Baja` recupera su prioridad original (3), y `P_Alta` toma el control de la CPU para ejecutar sus instrucciones.
