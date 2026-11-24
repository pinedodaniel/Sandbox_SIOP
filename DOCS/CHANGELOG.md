# Changelog

Cambios realizados durante la sesión de trabajo sobre `Sandbox_SIOP`.

##  Sesión actual

### Añadido

- **Target `jocs-static` en `Makefile`**
  - Compila los programas de `jocs_prova/*.c` (excepto `connexio.c`) como binarios estáticos con sufijo `.static`.
  - Objetivo: poder ejecutar pruebas dentro de la jaula sin depender del loader/librerías dinámicas del host.
  - Uso: `make jocs-static`.

- **Seguimiento de procesos descendientes en `source/main.c`**
  - Se añadieron `PTRACE_O_TRACEFORK`, `PTRACE_O_TRACECLONE` y `PTRACE_O_TRACEVFORK` a `PTRACE_SETOPTIONS`.
  - El bucle de espera pasó de `waitpid(pid, ...)` a `waitpid(-1, ...)` para atender a todos los procesos trazados.
  - Se añadió contador `nprocs` para saber cuándo han terminado todos los procesos trazados.
  - Se gestionan eventos `PTRACE_EVENT_FORK/CLONE/VFORK`: se obtiene el PID del nuevo proceso con `PTRACE_GETEVENTMSG`, se incrementa `nprocs` y se continúa el nuevo proceso.
  - Motivo: evitar fallos `ENOSYS` (`Function not implemented`) en syscalls vigiladas con `SCMP_ACT_TRACE` cuando un descendiente no estaba bajo ptrace.

- **Clasificación de syscalls peligrosas en `source/main.c`**
  - Todos los eventos `PTRACE_EVENT_SECCOMP` se siguen registrando con `imprimir_syscall(...)`.
  - Solo las syscalls consideradas peligrosas incrementan el contador de sospecha/malicioso.
  - Motivo: en modo blacklist se vigilan muchas syscalls; contar todas como maliciosas generaba falsos positivos.

### Cambiado

- **Ruta de ejecución dentro de la jaula en `source/main.c`**
  - Antes: se copiaba `argv[3]` a `/tmp/jaula/jocs_prova/execucio` y luego se hacía `execlp(nprograma, nprograma, ...)` con `argv[3]`.
  - Ahora: se copia `argv[3]` a `/tmp/jaula/jocs_prova/program` y se ejecuta `./jocs_prova/program` dentro de la jaula.
  - Motivo: evitar el desajuste entre la ruta copiada y la ruta ejecutada tras `chroot`.

- **Política de seccomp en `source/filter_seccomp/filter.c`**
  - Se pasó de una política allowlist con default `SCMP_ACT_KILL_PROCESS` a una política **blacklist** con default `SCMP_ACT_ALLOW`.

- **Comentarios/documentación de interfaz en `source/filter_seccomp/filter.h`**
  - Actualizados para describir la política blacklist/trace actual.

### Observaciones

- La política actual es más cómoda para depuración/demo, pero **no es segura por defecto**: en blacklist, las syscalls no vigiladas quedan permitidas.
- El contador de `main.c` usa umbrales simples: `> 3 && < 5` => sospechoso, `>= 5` => malicioso. Con la lista de syscalls peligrosas actual, estos umbrales pueden necesitar ajuste según la prueba.
- El flujo de `main.c` sigue copiando el binario con `fork + execlp(cp)` y `sleep(3)`, sin `waitpid`; sería recomendable comprobar el resultado de la copia.
- Para pruebas dentro de la jaula, se recomienda usar binarios `.static` y tener en cuenta que la jaula creada es mínima.
