# Pruebas de integracion - Memory Stick y Compactacion

Todos los tests asumen `SEGMENT_MAX_SIZE=256` en el config de Kernel Memory.

La MMU traduce la direccion logica asi:
- `num_segmento = dir_logica / 256`
- `offset_en_segmento = dir_logica % 256`

Entonces:
- dir_logica 0   -> segmento 0, offset 0
- dir_logica 512 -> segmento 2, offset 0
- dir_logica 768 -> segmento 3, offset 0

---

## TEST_16_MOV_BASICO

**Que prueba:** escritura real con MOV_OUT seguida de lectura real con MOV_IN sobre el mismo Memory Stick.

**Setup:** 1 Memory Stick de cualquier tamanio >= 32 bytes. 1 CPU. 1 proceso con este archivo.

**Que verificar en los logs:**
- Kernel Memory loguea escritura en dir fisica 0, tamanio 1 byte.
- Memory Stick loguea escritura en offset 0.
- Kernel Memory loguea lectura en dir fisica 0, tamanio 1 byte.
- Memory Stick loguea lectura en offset 0.
- El contexto al finalizar tiene BX = 42 (mismo valor que AX al escribir).

---

## TEST_17_CROSS_STICK

**Que prueba:** escritura y lectura de 4 bytes que cruzan el limite entre dos Memory Sticks.

**Setup:** exactamente 2 Memory Sticks de 64 bytes cada uno (total 128 bytes). 1 CPU. 1 proceso con este archivo. `SEGMENT_MAX_SIZE >= 128`.

**Por que cruza:** se escribe EAX (4 bytes) en dir logica 62 -> dir fisica 62. Los bytes 62 y 63 van al stick 0 [0,64), los bytes 64 y 65 van al stick 1 [64,128).

**Que verificar en los logs:**
- Kernel Memory parte la escritura: loguea una operacion en stick 0 (offset 62, 2 bytes) y otra en stick 1 (offset 0, 2 bytes).
- Kernel Memory parte la lectura de la misma forma.
- El contexto al finalizar tiene EBX = 305419896 (0x12345678, mismo valor que EAX).

---

## TEST_18_COMPACTACION

**Que prueba:** compactacion completa con datos reales. Verifica que los bytes escritos antes de compactar siguen siendo legibles despues, incluso en segmentos que se movieron fisicamente.

**Setup:** exactamente 2 Memory Sticks de 64 bytes cada uno (total 128 bytes). 1 CPU. 1 proceso con este archivo. `ALLOCATION_STRATEGY=BEST` o `WORST` (cualquiera).

**Flujo del test:**
1. Alloca seg0 (32 bytes, base 0), seg1 (32 bytes, base 32), seg2 (32 bytes, base 64).
2. Escribe 10 en seg0 (dir logica 0 -> fisica 0).
3. Escribe 20 en seg2 (dir logica 512 -> fisica 64).
4. Libera seg1 -> quedan dos huecos de 32 bytes en [32,64) y [96,128), no contiguos.
5. Pide seg3 de 64 bytes -> el hueco mas grande es 32 bytes -> se dispara compactacion.
6. Despues de compactar: seg0 en [0,32), seg2 en [32,64), libre [64,128).
7. seg3 se asigna en [64,128).
8. Escribe 30 en seg3 (dir logica 768 -> fisica 64 tras compactar).
9. Lee desde seg0 (dir logica 0 -> fisica 0) -> BX deberia ser 10.
10. Lee desde seg2 (dir logica 512 -> fisica 32, tabla actualizada por compactacion) -> CX deberia ser 20.

**Que verificar en los logs:**
- Kernel Scheduler loguea "## Inicio compactacion".
- Kernel Memory loguea el movimiento de seg2 de base 64 a base 32.
- Kernel Scheduler loguea "## Fin compactacion" y "## Segmento asignado tras compactacion".
- El contexto al finalizar tiene BX = 10 y CX = 20.
