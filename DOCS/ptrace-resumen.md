# ptrace: parámetros, requests y opciones

```c
#include <sys/ptrace.h>
long ptrace(enum __ptrace_request request, pid_t pid, void *addr, void *data);
```

`ptrace` permite que un proceso (el **tracer**, normalmente el padre) **pare a otro (el **tracee**, el hijo), mire sus registros y su memoria, y decida cuándo continúa**. Es lo que usan `strace` y `gdb`.

> Analogía: es la cámara con pausa remota del director de la cárcel. Puede congelar al preso, ver qué tiene en las manos y decidir si le deja seguir.

---

## 1. Los 4 parámetros

| Parámetro | Qué es |
|---|---|
| `request` | La **orden** (`PTRACE_CONT`, `PTRACE_GETREGS`...). Decide el significado de los otros tres. |
| `pid` | El **proceso vigilado** (tracee) al que va dirigida la orden. |
| `addr` | Una **dirección** o un **offset**: dirección de memoria del hijo, offset en `struct user`, tipo de conjunto de registros... |
| `data` | Un **dato**: una señal, un puntero a un buffer (para leer o escribir), un valor a escribir, una máscara de opciones... |

Cuando un request no usa un parámetro, se pasa `0`.

### Valor de retorno

- La mayoría de requests devuelven `0` si va bien y `-1` si falla (con `errno`).
- Los `PEEK*` devuelven **el dato leído**, que puede ser `-1` de forma legítima. Por eso hay que poner `errno = 0` antes y comprobarlo después.

---

## 2. Empezar y terminar la vigilancia

| Request | `pid` | `addr` | `data` | Qué hace |
|---|---|---|---|---|
| `PTRACE_TRACEME` | ignorado | ignorado | ignorado | El **hijo** declara "mi padre me vigila". Es el único request que llama el tracee. |
| `PTRACE_ATTACH` | proceso a vigilar | ignorado | ignorado | Te enganchas a un proceso **ya existente** y le manda `SIGSTOP`. |
| `PTRACE_SEIZE` | proceso a vigilar | ignorado | opciones | Como `ATTACH`, pero **sin pararlo** y con opciones ya puestas. Versión moderna. |
| `PTRACE_DETACH` | tracee | ignorado | señal a entregar (0 = ninguna) | Dejas de vigilarlo; sigue libre. |
| `PTRACE_KILL` | tracee | ignorado | ignorado | Lo mata. **Obsoleto**: usa `kill(pid, SIGKILL)`. |

---

## 3. Controlar la ejecución

Todos exigen que el tracee esté **parado**.

| Request | `data` | Qué hace |
|---|---|---|
| `PTRACE_CONT` | señal a entregar (0 = ninguna) | Reanuda hasta la siguiente parada. |
| `PTRACE_SYSCALL` | señal | Reanuda y **para en cada entrada y salida de syscall**. Es lo que usa `strace`. |
| `PTRACE_SINGLESTEP` | señal | Ejecuta **una sola instrucción** y para. Lo usa `gdb` para ir paso a paso. |
| `PTRACE_SYSEMU` | señal | Como `SYSCALL`, pero **la syscall no se ejecuta**: la emulas tú. |
| `PTRACE_INTERRUPT` | ignorado | Para a un tracee enganchado con `SEIZE`. |
| `PTRACE_LISTEN` | ignorado | Reanuda un tracee en parada de grupo, sin ejecutarlo, esperando eventos. |

**Importante sobre `data` en `CONT`:** cuando el hijo se para por una señal normal (por ejemplo `SIGUSR1`), esa señal queda **interceptada**. Si no se la reenvías en `data`, el hijo nunca la recibe.

---

## 4. Leer y escribir memoria

| Request | `addr` | `data` | Qué hace |
|---|---|---|---|
| `PTRACE_PEEKTEXT` / `PEEKDATA` | dirección **del hijo** | ignorado | **Devuelve** una palabra (8 bytes en 64 bits) de la memoria del hijo. |
| `PTRACE_POKETEXT` / `POKEDATA` | dirección del hijo | palabra a escribir | Escribe una palabra en la memoria del hijo. |
| `PTRACE_PEEKUSER` | offset en `struct user` | ignorado | Lee un registro o campo concreto. |
| `PTRACE_POKEUSER` | offset | valor a escribir | Escribe en ese campo (por ejemplo, registros de depuración). |

- En Linux `TEXT` y `DATA` son **idénticos** (la distinción es histórica).
- Se lee de 8 en 8 bytes: para cadenas largas hay que repetir en bucle.
- Para bloques grandes es más rápido `process_vm_readv()` o leer `/proc/<pid>/mem`.

---

## 5. Registros

| Request | `addr` | `data` | Qué hace |
|---|---|---|---|
| `PTRACE_GETREGS` | ignorado | puntero a `struct user_regs_struct` | Copia **todos los registros generales** del hijo. |
| `PTRACE_SETREGS` | ignorado | puntero a `struct user_regs_struct` | **Escribe** los registros del hijo (permite cambiar argumentos o el valor de retorno de una syscall). |
| `PTRACE_GETFPREGS` / `SETFPREGS` | ignorado | puntero a `struct user_fpregs_struct` | Lo mismo para registros de coma flotante. |
| `PTRACE_GETREGSET` / `SETREGSET` | tipo de conjunto (`NT_PRSTATUS`, `NT_FPREGSET`...) | puntero a `struct iovec` | Versión **genérica y portable** entre arquitecturas (necesaria en ARM). |

Con `SETREGS` puedes, por ejemplo, poner `orig_rax = -1` para **anular una syscall**, o cambiar `rax` para devolver un error falso.

### Registros en x86_64

| Registro | Contenido |
|---|---|
| `orig_rax` | Número de la syscall |
| `rdi`, `rsi`, `rdx`, `r10`, `r8`, `r9` | Argumentos 1 a 6 |
| `rax` | Valor de retorno |

Ejemplo: en `openat(dirfd, ruta, flags)` la ruta es el segundo argumento, es decir `rsi`. En `open(ruta, flags)` sería `rdi`.

---

## 6. Información sobre la parada

| Request | `data` | Qué hace |
|---|---|---|
| `PTRACE_GETSIGINFO` | puntero a `siginfo_t` | Info de la señal que causó la parada (quién la envió, dirección del fallo...). |
| `PTRACE_SETSIGINFO` | puntero a `siginfo_t` | Modifica esa info antes de entregarla. |
| `PTRACE_GETEVENTMSG` | puntero a `unsigned long` | Datos extra del último evento. Con seccomp devuelve **el valor `x` de `SCMP_ACT_TRACE(x)`**; con fork/clone, el PID del proceso nuevo. |
| `PTRACE_GET_SYSCALL_INFO` | buffer | (Kernel 5.3+) Info estructurada de la syscall: número, argumentos, si es entrada o salida. Evita depender de nombres de registros. |
| `PTRACE_SECCOMP_GET_FILTER` | buffer BPF | Lee el filtro seccomp instalado en el hijo. |

---

## 7. `PTRACE_SETOPTIONS`

`addr` se ignora y `data` es una **máscara de bits** que se combina con `|`.

| Opción | Qué hace |
|---|---|
| `PTRACE_O_TRACESYSGOOD` | En paradas por syscall, `WSTOPSIG` es `SIGTRAP \| 0x80`, para distinguirlas de un `SIGTRAP` normal. |
| `PTRACE_O_TRACESECCOMP` | Para al hijo cuando salta una regla `SCMP_ACT_TRACE`. |
| `PTRACE_O_EXITKILL` | Si el padre muere, el kernel manda `SIGKILL` al hijo. Evita presos sueltos. |
| `PTRACE_O_TRACEFORK` / `VFORK` / `CLONE` | **Sigue automáticamente a los procesos o hilos que cree el hijo**, para que no escapen a la vigilancia. |
| `PTRACE_O_TRACEEXEC` | Para al hijo cuando hace `execve`. Sin ella, tras el `exec` llega un `SIGTRAP` suelto. |
| `PTRACE_O_TRACEVFORKDONE` | Para al padre cuando termina un `vfork`. |
| `PTRACE_O_TRACEEXIT` | Para al hijo justo antes de terminar, cuando aún puedes mirar su estado. |
| `PTRACE_O_SUSPEND_SECCOMP` | Suspende los filtros seccomp del tracee. Requiere privilegios y es delicado. |

---


## 8. Esqueleto completo con seccomp

**Hijo (antes del `execv`):**

```c
ptrace(PTRACE_TRACEME, 0, 0, 0);
raise(SIGSTOP);              // espera a que el padre se configure
// chroot, chdir, setgroups/setgid/setuid, setrlimit...
// seccomp_rule_add(ctx, SCMP_ACT_TRACE(1), SCMP_SYS(openat), 0);
// seccomp_load(ctx);
execv(prog, argv);
```

**Padre:**

```c
int st;
waitpid(pid, &st, 0);        // primera parada: el SIGSTOP del hijo
ptrace(PTRACE_SETOPTIONS, pid, 0,
       PTRACE_O_TRACESECCOMP | PTRACE_O_EXITKILL);
ptrace(PTRACE_CONT, pid, 0, 0);

while (1) {
    waitpid(pid, &st, 0);
    if (WIFEXITED(st) || WIFSIGNALED(st)) break;

    int sig = 0;
    if ((st >> 8) == (SIGTRAP | (PTRACE_EVENT_SECCOMP << 8))) {
        struct user_regs_struct r;
        ptrace(PTRACE_GETREGS, pid, 0, &r);
        if (r.orig_rax == SYS_openat) {
            char ruta[256];
            leer_cadena(pid, r.rsi, ruta, sizeof ruta);
            printf("openat(\"%s\")\n", ruta);
            // decidir: dejar pasar o kill(pid, SIGKILL)
        }
    } else if (WIFSTOPPED(st) && WSTOPSIG(st) != SIGTRAP) {
        sig = WSTOPSIG(st);  // reenviar señales normales al hijo
    }
    ptrace(PTRACE_CONT, pid, 0, sig);
}
```

**Leer una cadena de la memoria del hijo:**

```c
void leer_cadena(pid_t pid, unsigned long addr, char *buf, size_t max) {
    size_t i = 0;
    while (i + 8 < max) {
        errno = 0;
        long w = ptrace(PTRACE_PEEKDATA, pid, addr + i, 0);
        if (errno) break;
        memcpy(buf + i, &w, 8);
        if (memchr(&w, 0, 8)) break;   // fin de cadena
        i += 8;
    }
    buf[max - 1] = '\0';
}
```
