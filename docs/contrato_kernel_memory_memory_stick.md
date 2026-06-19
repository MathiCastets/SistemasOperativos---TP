# Contrato Kernel Memory <-> Memory Stick

## Descripcion general

Kernel Memory (KM) actua como cliente de cada Memory Stick (MS). La conexion se inicia desde MS hacia KM al arrancar, y a partir de ese momento KM es quien emite pedidos de lectura y escritura sobre el socket de esa conexion.

La memoria de usuario del sistema se modela como un espacio de direcciones fisicas global contiguo. Cada MS ocupa un rango de ese espacio. Las direcciones fisicas son absolutas (globales) y KM es el unico que las resuelve a offset local dentro de un stick concreto.

---

## Conexion inicial: HANDSHAKE_MEMORY_STICK

Al iniciar, MS se conecta a KM enviando un handshake con su tamanio en bytes.

| Campo     | Tipo  | Descripcion                      |
|-----------|-------|----------------------------------|
| op_code   | int   | `HANDSHAKE_MEMORY_STICK`         |
| tamanio   | int   | Tamanio en bytes del buffer del MS |

Al recibir el handshake, KM:

1. Crea la metadata del stick (`t_memory_stick`) con su socket, tamanio, `base_global` y `limite_global`.
2. El rango global asignado es `[memoria_total_previa, memoria_total_previa + tamanio)`. Los sticks se agregan al final: la base del nuevo stick es el limite del ultimo stick existente.
3. Agrega un bloque libre de ese tamanio al mapa de bloques.
4. Notifica al Kernel Scheduler que hay mas memoria disponible.

Una vez establecida la conexion, KM mantiene el socket abierto y lo usa para todas las operaciones de lectura/escritura hacia ese stick.

---

## Operaciones

### Lectura: MEM_STICK_READ / MEM_STICK_READ_OK

KM quiere leer `tam` bytes a partir del offset local `offset_local` dentro del stick.

**Request (KM -> MS)**

| Campo        | Tipo | Descripcion                          |
|--------------|------|--------------------------------------|
| op_code      | int  | `MEM_STICK_READ`                     |
| offset_local | int  | Posicion dentro del buffer del stick |
| tam          | int  | Cantidad de bytes a leer             |

**Response exitosa (MS -> KM)**

| Campo   | Tipo   | Descripcion                  |
|---------|--------|------------------------------|
| op_code | int    | `MEM_STICK_READ_OK`          |
| tam     | int    | Cantidad de bytes devueltos  |
| content | void*  | Bytes leidos (sin terminador)|

**Response de error (MS -> KM)**

| Campo      | Tipo               | Descripcion           |
|------------|--------------------|-----------------------|
| op_code    | int                | `MEM_STICK_ERR`       |
| error_code | t_mem_stick_error  | Codigo de error       |

---

### Escritura: MEM_STICK_WRITE / MEM_STICK_WRITE_OK

KM quiere escribir `tam` bytes a partir del offset local `offset_local` dentro del stick.

**Request (KM -> MS)**

| Campo        | Tipo  | Descripcion                          |
|--------------|-------|--------------------------------------|
| op_code      | int   | `MEM_STICK_WRITE`                    |
| offset_local | int   | Posicion dentro del buffer del stick |
| tam          | int   | Cantidad de bytes a escribir         |
| content      | void* | Bytes a escribir                     |

**Response exitosa (MS -> KM)**

| Campo   | Tipo | Descripcion          |
|---------|------|----------------------|
| op_code | int  | `MEM_STICK_WRITE_OK` |

Sin payload adicional.

**Response de error (MS -> KM)**

| Campo      | Tipo               | Descripcion      |
|------------|--------------------|------------------|
| op_code    | int                | `MEM_STICK_ERR`  |
| error_code | t_mem_stick_error  | Codigo de error  |

---

## Codigos de error (t_mem_stick_error)

| Codigo                        | Valor | Causa                                      |
|-------------------------------|-------|--------------------------------------------|
| `MEM_STICK_ERR_RECV`          | -1    | Fallo al recibir el payload del pedido     |
| `MEM_STICK_ERR_RANGO_INVALIDO`| -2    | El offset + tam excede el buffer del stick |

---

## Mapeo de direccion fisica global a stick y offset local

KM mantiene una lista de `t_memory_stick`, cada uno con `base_global` y `limite_global`. Para resolver una direccion fisica global:

1. Se itera la lista buscando el stick donde `base_global <= direccion < limite_global`.
2. El offset local dentro de ese stick es `direccion - base_global`.
3. Los bytes disponibles desde esa posicion en ese stick son `limite_global - direccion`.

Esta logica esta implementada en `gestion_memoria.c` mediante los metodos `contiene_direccion`, `offset_local` y `bytes_disponibles_desde` del struct `t_memory_stick`.

---

## Operaciones que cruzan el limite entre sticks

Una lectura o escritura puede abarcar mas de un stick si la direccion de inicio esta cerca del final de un stick y el tamanio solicitado excede sus bytes disponibles.

En ese caso KM parte la operacion en fragmentos, uno por stick involucrado, en orden creciente de direccion. Para cada fragmento:

- Calcula cuantos bytes puede atender el stick actual (`bytes_disponibles_desde`).
- Emite un pedido `MEM_STICK_READ` o `MEM_STICK_WRITE` al stick correspondiente con el offset local y el tamanio del fragmento.
- Avanza la direccion global y repite con el siguiente stick.

Para lectura, los fragmentos se ensamblan en un unico buffer contiguo que se devuelve al caller. Para escritura, se confirma exito solo si todos los fragmentos fueron escritos correctamente.

---

## Desconexion de un Memory Stick

Si el socket de un MS se cierra inesperadamente, KM detecta la desconexion al recibir `op_code == -1` en el loop del servidor.

Acciones que toma KM:

1. Elimina el `t_memory_stick` de la lista (`eliminar_memory_stick_de_lista`). Su rango global queda huerfano — no se reasigna a ningun otro stick.
2. Envia `BLUE_SCREEN` al Kernel Scheduler para notificarle que la memoria esta corrompida.
3. El Kernel Scheduler es responsable de manejar el BSOD a partir de ese momento.

No existe recuperacion automatica: una vez que un stick se desconecta, el sistema entra en estado de error terminal (BSOD). Los datos que estaban en ese stick se pierden.

---

## Funciones del protocolo (utils/src/utils/protocolos.h)

| Funcion                    | Lado   | Descripcion                                    |
|----------------------------|--------|------------------------------------------------|
| `send_mem_stick_read`      | KM     | Envia pedido de lectura con offset y tamanio   |
| `recv_mem_stick_read`      | MS     | Recibe pedido de lectura                       |
| `send_mem_stick_read_ok`   | MS     | Envia bytes leidos                             |
| `recv_mem_stick_read_ok`   | KM     | Recibe bytes leidos (aloca buffer en heap)     |
| `send_mem_stick_write`     | KM     | Envia offset, tamanio y bytes a escribir       |
| `recv_mem_stick_write`     | MS     | Recibe pedido de escritura (aloca buffer heap) |
| `send_mem_stick_write_ok`  | MS     | Confirma escritura exitosa                     |
| `recv_mem_stick_write_ok`  | KM     | Recibe confirmacion de escritura               |
| `send_mem_stick_err`       | MS     | Envia codigo de error                          |
| `recv_mem_stick_err`       | KM     | Recibe codigo de error                         |

**Nota sobre memoria:** `recv_mem_stick_read_ok` y `recv_mem_stick_write` alocan el buffer de contenido con `malloc`. El caller es responsable de hacer `free` sobre ese buffer.

---

## Invariantes del protocolo

- Los bytes se transportan como `void*` con tamanio explicito. No se usa `strlen` ni terminador `\0` para determinar longitud.
- KM nunca envia un `offset_local + tam` que exceda el tamanio del stick. La validacion de rango global se hace en KM antes de emitir el pedido (`rango_memoria_global_valido`).
- MS valida igualmente el rango en su lado antes de operar sobre el buffer. Si el rango es invalido responde `MEM_STICK_ERR` con `MEM_STICK_ERR_RANGO_INVALIDO`.
- El protocolo es sincrono: KM emite un pedido y espera la respuesta antes de emitir el siguiente al mismo stick.
