# Pruebas de Hot-plugging de Memoria

Esta carpeta contiene los escenarios diseñados para simular fallas de hardware y la expansión de memoria principal en caliente (Hot-plugging), que son críticos para la filosofía "Plug & Pray".

## 📂 Escenarios y Pruebas

### 1. Conexión en Caliente (Plug)
*   **Script de Inicio**: `PLUG_MASTER.txt`
*   **Archivos asociados**: `PLUG_P1.txt`, `PLUG_P2.txt`
*   **Funcionamiento**:
    1.  Iniciar el sistema con un solo Memory Stick de 128 bytes.
    2.  Lanzar el proceso inicial `PLUG_MASTER.txt`.
    3.  Este inicializa a `PLUG_P1.txt` (que aloja 100 bytes, dejando 28 bytes libres) y a `PLUG_P2.txt` (que intenta alojar 40 bytes).
    4.  El proceso `PLUG_P2.txt` quedará bloqueado o fallará por falta de espacio en memoria principal.
    5.  Conectar un segundo Stick de Memoria de 128 bytes en caliente (iniciando el proceso del nuevo Memory Stick).
*   **Criterio de Éxito**:
    *   El módulo *Kernel Memory* detecta la nueva conexión por socket, añade los 128 bytes adicionales al espacio total direccionable y notifica al *Kernel Scheduler*.
    *   El *Kernel Scheduler* despierta y des-suspende los procesos en cola que estaban bloqueados por falta de memoria, permitiendo que `PLUG_P2.txt` aloje sus bytes correctamente y ambos finalicen exitosamente.

### 2. Desconexión en Caliente (Pray / Failure)
*   **Script de Inicio**: `PRAY_MASTER.txt`
*   **Archivos asociados**: `PRAY_P1.txt`
*   **Funcionamiento**:
    1.  Iniciar el sistema con dos Memory Sticks conectados.
    2.  Lanzar el proceso inicial `PRAY_MASTER.txt`.
    3.  Este inicializa a `PRAY_P1.txt`, el cual distribuye sus segmentos a lo largo de ambos Sticks de Memoria (alojando dos segmentos de 100 bytes cada uno).
    4.  A mitad de la ejecución, desconectar físicamente el primer Memory Stick (matando el proceso correspondiente o cerrando abruptamente su socket TCP).
*   **Criterio de Éxito**:
    *   *Kernel Memory* detecta la desconexión del socket del Memory Stick.
    *   Determina que la memoria del sistema está corrupta y notifica de inmediato al *Kernel Scheduler*.
    *   El *Kernel Scheduler* detiene abruptamente todos los procesos en ejecución y lanza una **Blue Screen of Death (BSOD)**, cerrando de forma segura el sistema para evitar inconsistencias.
