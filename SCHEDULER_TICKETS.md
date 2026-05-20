# Tickets Kernel Scheduler

Ordenados por dependencia: cada bloque depende del anterior.
Archivos relevantes: `kernel_scheduler/include/`, `kernel_scheduler/src/`, `utils/src/utils/protocolos.h`.

---

## Bloque 1 — Estructuras base

### ✅ Definir struct de PCB con PID, estado, prioridad y fd de CPU

**Archivos:**
- `kernel_scheduler/include/pcb.h`
- `kernel_scheduler/src/pcb.c`

**Qué se hizo:**

Enum de 7 estados y struct `t_pcb` con pid, estado, prioridad, fd_cpu, path_proceso y tiempo_en_block.
Funciones `pcb_crear`, `pcb_destruir` y `estado_a_string` (esta última solo para armar los logs obligatorios).
El log de creación `"## (PID) Se crea el proceso - Estado: NEW"` vive dentro de `pcb_crear` usando el logger global.

---

### ✅ Implementar colas por estado (NEW, READY, EXEC, BLOCK, SUSP_BLOCK, SUSP_READY, EXIT)

**Archivos:**
- `kernel_scheduler/include/colas_estado.h`
- `kernel_scheduler/src/colas_estado.c`

**Qué se hizo:**

7 `t_list*` globales, una por estado. Un solo `pthread_mutex_t mutex_colas` protege todas — no un mutex por cola, porque cada transición toca dos colas a la vez y usar uno por cola puede generar deadlock.

El `t_log* logger` también se declara global acá (`extern` en el header, definido en el `.c`) para que todas las funciones del módulo lo usen sin inyección de dependencias.

Semáforos: `sem_procesos_new`, `sem_procesos_ready`, `sem_procesos_susp_ready`.

Función `find_by_pid(t_list*, int)` implementada — usada en serverEscucha para encontrar procesos bloqueados.

---

### ✅ Función centralizada de transición de estado con log obligatorio

**Archivos:**
- `kernel_scheduler/include/colas_estado.h`
- `kernel_scheduler/src/colas_estado.c`

**Qué se hizo:**

```c
void cambiar_estado(t_pcb* pcb, estado_proceso nuevo_estado);
```

1. Lockea `mutex_colas`
2. Saca el PCB de su lista actual con `list_remove_by_condition`
3. Actualiza `pcb->estado`
4. Lo agrega a la lista del nuevo estado
5. Desbloquea el mutex
6. Loguea con el logger global

Log obligatorio: `"## (PID) Pasa del estado X al estado Y"`

---

## Bloque 2 — Largo plazo

### ✅ Largo plazo: crear proceso inicial PID 0 y pasarlo a READY

**Archivos:**
- `kernel_scheduler/src/main.c`
- `kernel_scheduler/src/planificador_largo_plazo.c`

**Qué se hizo:**

`logger` se inicializa como global en `main.c`.
`colas_inicializar()` y `cpus_inicializar()` se llaman al arrancar.
`main.c` crea PID 0, lo agrega a `cola_new` y hace `sem_post(&sem_procesos_new)`.
`planificador_largo_plazo` hace `sem_wait(&sem_procesos_new)`, saca de `cola_new`, llama `cambiar_estado(pcb, READY)` y `sem_post(&sem_procesos_ready)`.

**Logs verificados en ejecución real:**
```
## Conectado a Kernel Memory
## (0) Se crea el proceso - Estado: NEW
## (0) Pasa del estado NEW al estado READY
```

**TODOs pendientes en este bloque:**
- `send_init_proc(socket_km, pcb->pid, pcb->path_proceso)` — notificar a KM del nuevo proceso (bloqueado hasta que KM esté listo)

---

### ⬜ Largo plazo: admitir nuevos procesos desde syscall INIT_PROC

**Archivos a modificar:**
- `kernel_scheduler/src/serverEscucha.c` (agregar case `INIT_PROC`)
- `utils/src/utils/protocolos.h/c` (agregar op_code y send/recv)

**Qué hacer:**

Agregar op_code `INIT_PROC` en protocolos.h.
Cuando la CPU manda `INIT_PROC` con el path del nuevo proceso:

```c
case INIT_PROC: {
    char* path_nuevo;
    recv_init_proc(socket_cliente, &path_nuevo);

    int nuevo_pid = siguiente_pid();  // contador global con mutex
    t_pcb* nuevo = pcb_crear(nuevo_pid, path_nuevo, 0);
    // TODO: send_init_proc(socket_km, nuevo_pid, path_nuevo)
    cambiar_estado(nuevo, READY);
    sem_post(&sem_hay_trabajo);
    free(path_nuevo);
    break;
}
```

`siguiente_pid()`: contador global `int pid_counter` con `pthread_mutex_t mutex_pid`.

**Log obligatorio:** `"## (PID) Se crea el proceso - Estado: NEW"` (ya está dentro de pcb_crear)

**Dependencias:** Bloque 1 + dispatcher.

---

## Bloque 3 — Corto plazo FIFO

### 🔄 Corto plazo FIFO: despachar proceso de READY a CPU libre sin desalojo

**Archivos:**
- `kernel_scheduler/src/planificador_corto_plazo.c`
- `kernel_scheduler/src/serverEscucha.c`
- `kernel_scheduler/src/main.c`

**Estado actual:**

El `planificador_corto_plazo` ya tiene la estructura: espera `sem_procesos_ready`, saca de `cola_ready`.
El `serverEscucha` ya maneja `HANDSHAKE_CPU`: agrega el fd a `cpus_libres` y hace `sem_post(&sem_cpus_libres)`.

**Lo que falta / está comentado:**

```c
// Esto está comentado en planificador_corto_plazo.c — hay que descomentarlo y conectarlo:
sem_wait(&sem_cpus_libres);
int socket_cpu = (intptr_t) list_remove(cpus_libres, 0);
cambiar_estado(pcb, EXEC);
send_ejecutar_proceso_en_cpu(socket_cpu, pcb->pid, pcb->registros);
```

El bloque de `recv` de respuesta de CPU también está comentado — se conecta con Bloque 5.

Falta el `send_init_proc` al KM antes de despachar (bloqueado por integración con KM).

**Dependencias:** Bloque 2 completo + Bloque 5 (respuesta CPU).

---

## Bloque 4 — IO y BLOCK

### ✅ Recibir fin de IO y pasar proceso de BLOCK a READY

**Archivos:**
- `kernel_scheduler/src/serverEscucha.c`

**Qué se hizo:**

`case FIN_IO` implementado: recibe `pid`, busca en `cola_block`, llama `cambiar_estado(pcb, READY)` + `sem_post(&sem_procesos_ready)`.
Si el proceso estaba en `cola_susp_block` → lo mueve a `SUSP_READY` + `sem_post(&sem_procesos_susp_ready)`.

Log obligatorio presente: `"## (PID) finalizó IO y pasa a READY / SUSP. READY"`

---

### ⬜ Syscall IO: pasar proceso a BLOCK y despachar al módulo IO correcto

**Archivos a modificar:**
- `kernel_scheduler/src/serverEscucha.c`
- `utils/src/utils/protocolos.h/c`

**Estado actual:**

`case MENSAJE_STDIN` existe — recibe el mensaje del módulo IO, busca el PCB en `cola_block`, pero el `send` a KM para guardar en memoria está comentado como TODO.

**Lo que falta:**

Al recibir una syscall de IO *desde la CPU* (SLEEP, STDIN, STDOUT): mover el proceso a BLOCK, liberar la CPU, mandar pedido al módulo IO.
Necesitás tabla `tipo_io → fd_socket` que se llena cuando los módulos IO mandan `HANDSHAKE_IO`.

**Log obligatorio:** `"## (PID) - Solicitó syscall: SLEEP/STDIN/STDOUT"`

**Dependencias:** Bloque 3 (dispatcher + cpus_libres).

---

## Bloque 5 — Manejo de respuestas de CPU

### ✅ Recibir resultado de CPU: manejar EXIT, syscall y quantum

**Archivos:**
- `kernel_scheduler/src/serverEscucha.c`
- `utils/src/utils/protocolos.h/c`

**Estado:** Implementado (confirmado en Trello). Puede estar en branch sin mergear a main todavía.

Op_codes de respuesta de CPU:
```c
RESPUESTA_EXIT,
RESPUESTA_SYSCALL,
RESPUESTA_QUANTUM,
```

Este handler recibe el op_code de la CPU y delega al handler correspondiente.

---

### ✅ Syscall EXIT: finalizar proceso y notificar a Kernel Memory

**Estado:** Implementado junto con el ticket anterior.

```c
void manejar_exit(int pid) {
    t_pcb* pcb = buscar_pcb_por_pid_en(cola_exec, pid);
    int cpu_fd = pcb->fd_cpu;

    cambiar_estado(pcb, EXIT);

    pthread_mutex_lock(&mutex_cpus);
    list_add(cpus_libres, (void*)(intptr_t)cpu_fd);
    pthread_mutex_unlock(&mutex_cpus);
    sem_post(&sem_cpus_libres);

    send_fin_proceso(socket_km, pid);
    log_info(logger, "## (%d) finalizó su ejecución con motivo de EXIT", pid);
    pcb_destruir(pcb);
}
```

**Log obligatorio:** `"## (PID) finalizó su ejecución con motivo de EXIT"`

---

## Bloque 6 — Round Robin

### 🔄 Corto plazo RR: implementar timer de quantum por CPU

**Archivos a modificar:**
- `kernel_scheduler/src/planificador_corto_plazo.c`

**Qué hacer:**

En `planificador_corto_plazo.c`, dentro del `else if (strcmp(planificador,"RR") == 0)` (actualmente vacío):
Al despachar, lanzar un thread de quantum:

```c
void* thread_quantum(void* arg) {
    t_quantum_args* qa = (t_quantum_args*) arg;
    usleep(obtener_rr_quantum() * 1000);

    pthread_mutex_lock(&mutex_colas);
    bool sigue_en_exec = (find_by_pid_no_remove(cola_exec, qa->pid) != NULL);
    pthread_mutex_unlock(&mutex_colas);

    if (sigue_en_exec) {
        // mandar señal de desalojo a la CPU
        op_code desalojo = DESALOJO;
        send(qa->cpu_fd, &desalojo, sizeof(op_code), 0);
        log_info(logger, "## (%d) - Desalojado por fin de quantum", qa->pid);
    }

    free(qa);
    return NULL;
}
```

**Log obligatorio:** `"## (PID) - Desalojado por fin de quantum"`

**Dependencias:** Bloque 3 + Bloque 5 (respuesta CPU).

---

### 🔄 RR: manejar desalojo por fin de quantum y volver a encolar

**Archivos a modificar:**
- `kernel_scheduler/src/serverEscucha.c`

**Qué hacer:**

Al recibir `RESPUESTA_QUANTUM` de la CPU: guardar contexto actualizado en el PCB, `cambiar_estado(pcb, READY)` (va al **final** de la cola), liberar CPU (agregar fd a `cpus_libres`), `sem_post(&sem_cpus_libres)`.

**Dependencias:** ticket anterior.

---

## Bloque 7 — MUTEX

### ⬜ MUTEX_CREATE: registrar mutex con nombre en tabla global

**Archivos a crear:**
- `kernel_scheduler/include/mutex_scheduler.h`
- `kernel_scheduler/src/mutex_scheduler.c`

**Qué hacer:**

```c
typedef struct {
    char* nombre;
    int pid_dueño;        // -1 si libre
    t_list* cola_espera;
} t_mutex_scheduler;

t_dictionary* tabla_mutex;
pthread_mutex_t mutex_tabla;
```

Al recibir `SYSCALL_MUTEX_CREATE` de la CPU: crear entrada en el diccionario.

**Dependencias:** Bloque 1.

---

### ⬜ MUTEX_LOCK: tomar mutex libre o bloquear proceso en cola de espera

**Archivos a modificar:**
- `kernel_scheduler/src/mutex_scheduler.c`

**Qué hacer:**

Si el mutex está libre → el proceso lo toma, CPU sigue ejecutando.
Si está ocupado → `cambiar_estado(pcb, BLOCK)`, liberar CPU, encolar proceso en la cola del mutex.

**Log obligatorio:** `"## (PID) Toma el Mutex NOMBRE"`

**Dependencias:** MUTEX_CREATE + Bloque 3.

---

### ⬜ MUTEX_UNLOCK: liberar mutex y despertar primer proceso de la cola

**Archivos a modificar:**
- `kernel_scheduler/src/mutex_scheduler.c`

**Qué hacer:**

Si hay procesos esperando: sacar el primero, darle el mutex, `cambiar_estado(pcb, READY)`, `sem_post(&sem_cpus_libres)`.
Si no hay: mutex queda libre.

**Logs obligatorios:**
- `"## (PID) Libera el Mutex NOMBRE"`
- `"## (PID) Toma el Mutex NOMBRE"` (el siguiente)

**Dependencias:** MUTEX_LOCK.

---

## Resumen de estado actual

```
✅ PCB struct
  └── ✅ Colas por estado + semáforos
        └── ✅ Transición centralizada (cambiar_estado)
              ├── ✅ Largo plazo: PID 0 → NEW → READY
              │     └── ⬜ Largo plazo: INIT_PROC desde CPU
              └── 🔄 Dispatcher FIFO (esqueleto listo, dispatch a CPU comentado)
                    ├── ✅ Fin de IO → BLOCK a READY/SUSP_READY
                    ├── ⬜ Syscall IO desde CPU → BLOCK + envío a módulo IO
                    ├── ✅ Recibir resultado CPU (EXIT/syscall/quantum) [en branch]
                    │     ├── ✅ Syscall EXIT [en branch]
                    │     ├── 🔄 Timer quantum RR
                    │     │     └── 🔄 Desalojo RR → volver a encolar
                    │     └── (conecta con Syscall IO)
                    └── ⬜ MUTEX_CREATE
                          ├── ⬜ MUTEX_LOCK
                          └── ⬜ MUTEX_UNLOCK
```

## Logs obligatorios de la consigna

| Evento | Formato exacto | Estado |
|--------|---------------|--------|
| Conexión a KM | `## Conectado a Kernel Memory` | ✅ |
| Conexión CPU | `## CPU <ID> Conectada al Kernel Scheduler` | ✅ |
| Creación proceso | `## (<PID>) Se crea el proceso - Estado: NEW` | ✅ |
| Cambio de estado | `## (<PID>) Pasa del estado <X> al estado <Y>` | ✅ |
| Syscall recibida | `## (<PID>) - Solicitó syscall: <NOMBRE>` | ⬜ |
| Fin de IO | `## (<PID>) finalizó IO y pasa a READY / SUSP. READY` | ✅ |
| Mutex tomado | `## (<PID>) Toma el Mutex <NOMBRE>` | ⬜ |
| Mutex liberado | `## (<PID>) Libera el Mutex <NOMBRE>` | ⬜ |
| Cambio de prioridad | `## <PID> Cambio de prioridad: <X> - <Y>` | ⬜ |
| Desalojo quantum | `## (<PID>) - Desalojado por fin de quantum` | 🔄 |
| Fin de proceso | `## (<PID>) finalizó su ejecución con motivo de <MOTIVO>` | ✅ [en branch] |

## Check 2 — 23/05/2026 (próximo viernes)

Mínimo necesario:
- [ ] Dispatcher FIFO funcional (desbloquear el código comentado + integrar con CPUs)
- [ ] Recibir respuesta de CPU (mergear el branch con EXIT/syscall/quantum)
- [ ] Round Robin timer + desalojo
- [ ] FIFO y RR corriendo con procesos reales
