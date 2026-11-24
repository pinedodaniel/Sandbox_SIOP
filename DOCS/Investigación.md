# Limitación de recursos con `setrlimit()` – Proyecto Sandbox SIOP

## 1. Orden de funcionamiento de la sandbox

El objetivo es ejecutar un programa dentro de un entorno restringido para evitar que pueda consumir recursos ilimitados o realizar determinadas operaciones peligrosas.

El orden general de ejecución será:

1. **Inicio:** la sandbox arranca con los permisos necesarios (por ejemplo, utilizando `sudo` si vamos a utilizar `chroot()`).
2. **`fork()`:** crea un proceso hijo, que será el encargado de ejecutar el programa que queremos analizar.
3. **`chroot()` y `chdir("/")`:** cambia el directorio raíz visible para el hijo y sitúa su directorio de trabajo en `/`.
4. **`setgroups()`, `setgid()` y `setuid()`:** elimina grupos suplementarios y reduce los privilegios del hijo para que no siga ejecutándose como root.
5. **`setrlimit()`:** establece los límites de recursos (CPU, memoria, archivos abiertos, etc.).
6. **`seccomp`:** se establece `no_new_privs` y se instala un filtro para restringir las llamadas al sistema permitidas.
7. **`execv()`:** ejecuta el programa que queremos analizar, manteniendo las restricciones establecidas.

**Importante:** no es necesario ejecutar como root para utilizar `setrlimit()` dentro de los límites permitidos. Los privilegios elevados se necesitan para determinadas operaciones de aislamiento, como `chroot()`. Además, `chroot()` por sí solo no constituye una sandbox segura.

---

## 2. ¿Qué es `setrlimit()`?

`setrlimit()` es una llamada al sistema de Linux que permite establecer límites sobre los recursos que puede consumir un proceso.

Por ejemplo, podemos impedir que un programa:

- Consuma demasiado tiempo de CPU.
- Reserve una cantidad excesiva de memoria virtual.
- Mantenga demasiados archivos o sockets abiertos.
- Genere archivos demasiado grandes.
- Genere volcados de memoria (*core dumps*).

Esto resulta útil para nuestra sandbox porque, si un programa empieza a consumir demasiados recursos, el propio sistema operativo aplicará las restricciones que hayamos configurado.

### 2.1. ¿Cómo se implementa?

Primero debemos incluir:

```c
#include <sys/resource.h>
```

La función tiene la siguiente declaración:

```c
int setrlimit(int resource, const struct rlimit *rlim);
```

**¿Qué significa cada parámetro?**

- `resource`: indica qué recurso queremos limitar.
- `rlim`: puntero a una estructura que contiene los límites que queremos establecer.

**Valor de retorno:**

- `0`: la operación se ha realizado correctamente.
- `-1`: ha ocurrido un error y se establece `errno`.

Podemos utilizar `perror()` para mostrar información del error.

---

## 3. Primer parámetro: `resource`

Es el recurso que queremos limitar. Algunas de las constantes que podemos utilizar son:

| Constante | ¿Qué limita? |
|---|---|
| `RLIMIT_CPU` | Tiempo de CPU consumido por el proceso, en segundos. |
| `RLIMIT_AS` | Tamaño máximo del espacio de direcciones virtuales, en bytes. |
| `RLIMIT_NOFILE` | Número máximo permitido de descriptores de archivo abiertos. |
| `RLIMIT_NPROC` | Número de procesos/hilos asociados al usuario real. |
| `RLIMIT_FSIZE` | Tamaño máximo de los archivos que puede generar o ampliar. |
| `RLIMIT_STACK` | Tamaño máximo de la pila (*stack*). |
| `RLIMIT_CORE` | Tamaño máximo de los volcados de memoria (*core dumps*). |

### Consideraciones importantes

**`RLIMIT_CPU`:**

Limita el tiempo que el programa consume utilizando CPU, no el tiempo total que permanece ejecutándose.

Por ejemplo, `sleep(100)` espera 100 segundos, pero prácticamente no consume CPU. Por tanto, este límite no sustituye al timeout que implementará el supervisor.

**`RLIMIT_AS`:**

Limita el espacio de memoria virtual del proceso, no exactamente la RAM física que está utilizando.

**`RLIMIT_NOFILE`:**

Controla los descriptores abiertos simultáneamente. También cuentan los descriptores correspondientes a pipes y sockets.

**`RLIMIT_NPROC`:**

No limita únicamente los hijos de nuestra sandbox. En Linux, afecta al conjunto de procesos e hilos asociados al mismo usuario real y tiene excepciones para procesos privilegiados.

---

## 4. Segundo parámetro: `const struct rlimit *rlim`

Este parámetro es un puntero a una estructura `rlimit`, que contiene dos valores:

```c
struct rlimit {
    rlim_t rlim_cur; // Soft limit
    rlim_t rlim_max; // Hard limit
};
```

Esta es la forma de la estructura que proporciona el sistema. **No tenemos que volver a definirla**, porque ya existe en `<sys/resource.h>`.

Para declarar una variable y asignarle valores, hacemos lo siguiente:

```c
struct rlimit rl = {
    .rlim_cur = 65,
    .rlim_max = 80
};
```

### 4.1. ¿Qué es el soft limit?

El **soft limit (`rlim_cur`)** es el límite que el sistema operativo aplica normalmente al recurso.

Por ejemplo:

```c
.rlim_cur = 65
```

Si corresponde a `RLIMIT_NOFILE`, el proceso tendrá un límite de 65 descriptores abiertos simultáneamente.

Cuando se alcanza el soft limit, el comportamiento depende del recurso: una operación puede fallar o el proceso puede recibir una señal.

### 4.2. ¿Qué es el hard limit?

El **hard limit (`rlim_max`)** es el máximo valor al que un proceso sin los privilegios necesarios puede elevar su soft limit.

Por ejemplo:

```c
.rlim_max = 80
```

El proceso podría elevar su soft limit de 65 a 80, pero no por encima de 80 sin los privilegios necesarios.

**Diferencia importante:**

- El soft limit es el límite aplicado normalmente.
- El hard limit establece hasta dónde puede aumentarse el soft limit.

Esto significa que el programa **no puede superar libremente el soft limit hasta llegar al hard limit**.

Una vez que un proceso sin privilegios reduce su hard limit, tampoco puede volver a aumentarlo.

En nuestra sandbox, normalmente nos interesa establecer ambos valores iguales para impedir que el programa amplíe los límites.

---

## 5. Ejemplo sencillo: limitar los archivos abiertos

Supongamos que queremos limitar el número de descriptores abiertos a 64.

```c
#include <stdio.h>
#include <sys/resource.h>

int main(void)
{
    struct rlimit rl = {
        .rlim_cur = 64,
        .rlim_max = 64
    };

    if (setrlimit(RLIMIT_NOFILE, &rl) == -1) {
        perror("Error en setrlimit");
        return 1;
    }

    printf("Limite aplicado correctamente\n");

    return 0;
}
```

**Explicación:**

1. Declaramos una estructura de tipo `struct rlimit`.
2. Establecemos los valores soft y hard a 64.
3. Llamamos a `setrlimit(RLIMIT_NOFILE, &rl)`.
4. Comprobamos si se ha producido algún error.

El proceso tendrá un límite de 64 descriptores de archivo abiertos simultáneamente.

Esto no significa que pueda abrir 64 archivos nuevos: puede tener descriptores ya abiertos, como la entrada estándar, la salida estándar y el error estándar.

---

## 6. Implementación de los límites en nuestra sandbox

Para organizar mejor el proyecto, podemos implementar una función `aplicar_limites()` que configure varios recursos.

De esta manera, los compañeros encargados del lanzador únicamente tendrán que llamar a nuestra función.

### Archivo `limits.h`

```c
#ifndef LIMITS_H
#define LIMITS_H

int aplicar_limites(void);

#endif
```

Este archivo declara la función que podrá utilizar el resto del proyecto.

### Archivo `limits.c`

```c
#include "limits.h"
#include <stdio.h>
#include <sys/resource.h>

// Funcion auxiliar para establecer un limite
static int fijar_limite(int recurso,
                        rlim_t soft,
                        rlim_t hard)
{
    struct rlimit rl = {
        .rlim_cur = soft,
        .rlim_max = hard
    };

    if (setrlimit(recurso, &rl) == -1) {
        perror("Error en setrlimit");
        return -1;
    }

    return 0;
}

// Aplica todos los limites de la sandbox
int aplicar_limites(void)
{
    // CPU: 2 segundos soft, 3 hard
    if (fijar_limite(RLIMIT_CPU, 2, 3) == -1)
        return -1;

    // Memoria virtual: 256 MiB
    if (fijar_limite(RLIMIT_AS,
                     256ULL * 1024 * 1024,
                     256ULL * 1024 * 1024) == -1)
        return -1;

    // Maximo 64 descriptores abiertos
    if (fijar_limite(RLIMIT_NOFILE, 64, 64) == -1)
        return -1;

    // Tamano maximo de archivo: 1 MiB
    if (fijar_limite(RLIMIT_FSIZE,
                     1024ULL * 1024,
                     1024ULL * 1024) == -1)
        return -1;

    // Desactivar core dumps
    if (fijar_limite(RLIMIT_CORE, 0, 0) == -1)
        return -1;

    return 0;
}
```

### ¿Qué hace este código?

Primero definimos una función auxiliar llamada `fijar_limite()`.

Esta recibe tres parámetros:

- `recurso`: el recurso que queremos limitar.
- `soft`: el soft limit.
- `hard`: el hard limit.

La función crea una estructura `rlimit`, llama a `setrlimit()` y comprueba si ha habido algún error.

Después, `aplicar_limites()` utiliza esa función para aplicar todos los límites de nuestra sandbox.

Los valores utilizados son ejemplos iniciales y podrán modificarse según los requisitos del proyecto.

### Límites que hemos configurado

| Recurso | Soft | Hard |
|---|---:|---:|
| CPU | 2 segundos | 3 segundos |
| Memoria virtual | 256 MiB | 256 MiB |
| Descriptores abiertos | 64 | 64 |
| Tamaño de fichero | 1 MiB | 1 MiB |
| Core dump | 0 | 0 |

En el caso de `RLIMIT_CPU`, al alcanzar el soft limit el proceso recibe normalmente `SIGXCPU`. Si continúa consumiendo CPU hasta alcanzar el hard limit, Linux envía `SIGKILL`.

---

## 7. ¿Cómo se integra con `fork()` y `execv()`?

Nuestro módulo debe ejecutarse **en el proceso hijo y antes de `execv()`**.

Por ejemplo, dentro del lanzador podríamos tener este fragmento:

```c
#include "limits.h"
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>

// Fragmento del lanzador
pid_t pid = fork();

if (pid == -1) {
    perror("fork");
    exit(EXIT_FAILURE);
}

if (pid == 0) {
    // Estamos en el proceso hijo

    // Aplicamos los limites
    if (aplicar_limites() == -1) {
        _exit(125);
    }

    // Ejecutamos el programa
    char *args[] = {"./programa", NULL};

    execv("./programa", args);

    // Solo se ejecuta si execv falla
    perror("execv");
    _exit(127);
}

// El padre continua supervisando al hijo
```

Este ejemplo muestra únicamente la integración de nuestro módulo. En la versión completa, antes de `aplicar_limites()` se realizarían las operaciones de aislamiento y bajada de privilegios, y antes de `execv()` se instalaría `seccomp`.

**¿Por qué funciona?**

Cuando hacemos `fork()`, el hijo hereda los límites del padre.

Después, con `setrlimit()`, el hijo establece límites más restrictivos.

Finalmente, cuando se ejecuta `execv()`, las restricciones de recursos se mantienen en el nuevo programa.

De esta manera, **el programa que queremos analizar se ejecuta con los límites ya establecidos**, mientras que el proceso padre conserva sus propios límites y puede continuar supervisándolo.

Si alguna restricción no se puede aplicar, no debemos ejecutar el programa sin ella: el hijo debe informar del error y terminar.

---

## 8. ¿Cómo podemos comprobar que funciona?

Una manera sencilla es ejecutar un programa que consuma CPU constantemente.

Archivo `cpu_loop.c`:

```c
int main(void)
{
    volatile unsigned long long i = 0;

    while (1) {
        i++;
    }

    return 0;
}
```

Compilamos:

```bash
gcc -Wall -Wextra cpu_loop.c -o cpu_loop
```

Si nuestro lanzador ejecuta este programa después de configurar `RLIMIT_CPU`, el sistema operativo terminará el proceso al agotarse su tiempo permitido de CPU, salvo que el programa gestione `SIGXCPU` y continúe hasta el hard limit.

Podemos comprobar también los límites activos ejecutando, desde el proceso restringido:

```bash
cat /proc/self/limits
```

Este fichero muestra los límites que tiene establecidos el proceso que lo consulta.

Para comprobar que la sandbox ha funcionado, el supervisor puede utilizar `waitpid()` y las macros `WIFSIGNALED()` y `WTERMSIG()` para detectar si el hijo ha terminado por una señal.

---

## 9. Analogía para entender todo el funcionamiento

Imaginemos que **nuestra sandbox es una empresa que contrata a un trabajador desconocido**.

No sabemos si va a trabajar correctamente o si podría provocar problemas, así que establecemos varias medidas de seguridad.

| Función | Analogía |
|---|---|
| `fork()` | Creamos un nuevo trabajador que realizará una tarea. |
| `chroot()` | Lo colocamos en una zona de trabajo delimitada. |
| `setuid()` / `setgid()` | Le quitamos los permisos de administrador. |
| `setrlimit()` | Limitamos los recursos que puede utilizar. |
| `seccomp` | Establecemos qué operaciones puede realizar. |
| `execv()` | Le damos el trabajo que debe ejecutar. |
| `waitpid()` | El supervisor comprueba cómo ha terminado su trabajo. |

### Analogía específica de soft y hard limit

Imaginemos que la empresa permite utilizar ordenadores:

- **Soft limit = 5 ordenadores:** es la cantidad que el trabajador tiene permitido utilizar actualmente.
- **Hard limit = 8 ordenadores:** es el máximo al que podría ampliar su permiso por sí mismo.

Mientras su soft limit sea 5, no puede utilizar 6 directamente. Primero tendría que solicitar un aumento del soft limit hasta un máximo de 8.

Si configuramos:

```c
struct rlimit rl = {
    .rlim_cur = 5,
    .rlim_max = 5
};
```

El trabajador tiene un máximo de 5 y no puede aumentarlo por su cuenta.

**Esta es la idea de `setrlimit()` en nuestra sandbox:** establecer restricciones que el programa no pueda modificar libremente para evitar que consuma más recursos de los permitidos.

---

## 10. Resumen final

`setrlimit()` es una parte de la sandbox que se encarga de limitar los recursos del proceso hijo.

Nuestra implementación consiste en:

1. Definir los recursos que queremos limitar.
2. Configurar los valores soft y hard.
3. Aplicar los límites mediante `setrlimit()`.
4. Comprobar si se ha producido algún error.
5. Ejecutar el programa con `execv()` una vez establecidas las restricciones.

**La ventaja principal es que el propio sistema operativo aplica estos límites**, sin que tengamos que comprobar continuamente el consumo desde nuestro programa.

Sin embargo, `setrlimit()` no ofrece un aislamiento completo. Por eso lo combinaremos con las otras partes del proyecto: bajada de privilegios, `seccomp`, supervisión del proceso y las medidas de aislamiento que finalmente implementemos.
---


# Seccomp

## ¿Qué es?

**Seccomp (Secure Computing Mode)** es un mecanismo de seguridad de Linux que permite restringir las llamadas al sistema (*syscalls*) que puede realizar un proceso.

Las syscalls son operaciones mediante las cuales un programa solicita servicios al kernel, como `read`, `write`, `open`, `execve`, `kill`, etc.

Mediante un filtro Seccomp podemos decidir qué llamadas están permitidas y qué ocurre cuando un proceso intenta ejecutar una llamada prohibida.

Para utilizar la biblioteca `libseccomp` necesitamos:

```c
#include <seccomp.h>
```

También debemos instalar `libseccomp-dev` y enlazar el programa con `-lseccomp` durante la compilación.

## ¿Cómo se implementa?

### 1. Inicializar el filtro

```c
scmp_filter_ctx ctx = seccomp_init(SCMP_ACT_KILL_PROCESS);
```

Crea un contexto de filtro Seccomp y devuelve su referencia en `ctx`.

El parámetro indica la **acción por defecto** que se aplicará a las syscalls que no coincidan con ninguna regla específica.

Existen dos enfoques habituales:

- **Lista blanca:** `SCMP_ACT_KILL_PROCESS`. Todas las syscalls están prohibidas por defecto, excepto las que permitamos explícitamente.
- **Lista negra:** `SCMP_ACT_ALLOW`. Todas las syscalls están permitidas por defecto, excepto las que bloqueemos explícitamente.

Si `seccomp_init()` falla, devuelve `NULL`.

### 2. Añadir reglas

```c
seccomp_rule_add(ctx, SCMP_ACT_ALLOW, permitidas[i], 0);
```

Añade una regla al filtro `ctx`.

**Parámetros:**

- `ctx`: contexto del filtro.
- `SCMP_ACT_ALLOW`: acción que se aplicará cuando coincida la syscall.
- `permitidas[i]`: identificador de la syscall.
- `0`: número de condiciones adicionales sobre sus argumentos. En este caso, ninguna.

**Valor de retorno:**

- `0`: la regla se ha añadido correctamente.
- Valor negativo: se ha producido un error, representado mediante un código `-errno`.

#### Acciones disponibles

| Acción | Qué ocurre | Cuándo utilizarla |
|---|---|---|
| `SCMP_ACT_ALLOW` | Permite ejecutar la syscall normalmente. | Permitir llamadas en una lista blanca. |
| `SCMP_ACT_KILL_PROCESS` | Termina todo el proceso mediante `SIGSYS`. | Bloquear estrictamente las syscalls prohibidas. |
| `SCMP_ACT_KILL_THREAD` | Termina el hilo que ejecutó la syscall. | Restricciones específicas en programas multihilo. |
| `SCMP_ACT_ERRNO(e)` | Bloquea la syscall y devuelve un error `e`. El proceso puede continuar. | Gestionar llamadas prohibidas sin finalizar el programa. |
| `SCMP_ACT_TRAP` | Genera `SIGSYS`, que puede capturarse mediante un manejador. | Depuración o tratamiento específico de syscalls. |
| `SCMP_ACT_TRACE(x)` | Permite notificar la syscall a un proceso supervisor mediante `ptrace`. | Integración con un monitor basado en `ptrace`. |
| `SCMP_ACT_LOG` | Permite la syscall y solicita registrar el evento, según la configuración del kernel. | Monitorización y diagnóstico. |
| `SCMP_ACT_NOTIFY` | Permite enviar la solicitud a un supervisor en espacio de usuario para que tome una decisión. | Supervisión avanzada de syscalls. |

### 3. Cargar el filtro

```c
seccomp_load(ctx);
```

Instala el filtro en el proceso actual.

Hasta este momento solamente hemos construido el filtro. Después de ejecutar correctamente `seccomp_load()`, las restricciones empiezan a aplicarse.

**El filtro no puede eliminarse una vez instalado.**

Además, normalmente se conserva después de ejecutar `execve()` y se hereda por los procesos hijos.

La función devuelve `0` si funciona correctamente y un código de error negativo si falla.

Para instalar filtros sin privilegios especiales se utiliza `PR_SET_NO_NEW_PRIVS`, que impide que el proceso obtenga nuevos privilegios mediante `execve()`.

### 4. Liberar el contexto

```c
seccomp_release(ctx);
```

Libera los recursos utilizados por la biblioteca para construir el filtro.

**Importante:** liberar `ctx` no desactiva el filtro instalado en el kernel.

Esta función no devuelve ningún valor.

---

## Implementación inicial

Para comprobar que Seccomp funciona correctamente, primero implementaremos una **lista negra** que permite todas las syscalls salvo `getppid`.

Cuando el programa intente ejecutar `getppid`, el filtro impedirá la llamada y devolverá el error `EPERM` (*Operation not permitted*).

### Archivo `filtro_seccomp.c`

```c
#include "filtro_seccomp.h"

#include <stdio.h>
#include <errno.h>
#include <string.h>
#include <seccomp.h>
#include <sys/prctl.h>

int aplicar_seccomp(void)
{
    // Permitir todas las syscalls por defecto
    scmp_filter_ctx ctx = seccomp_init(SCMP_ACT_ALLOW);

    if (ctx == NULL) {
        fprintf(stderr, "Error en seccomp_init\n");
        return -1;
    }

    // Prohibir getppid devolviendo EPERM
    int ret = seccomp_rule_add(
        ctx,
        SCMP_ACT_ERRNO(EPERM),
        SCMP_SYS(getppid),
        0
    );

    if (ret < 0) {
        fprintf(stderr, "seccomp_rule_add: %s\n",
                strerror(-ret));
        seccomp_release(ctx);
        return -1;
    }

    // Evitar que el proceso obtenga nuevos privilegios
    if (prctl(PR_SET_NO_NEW_PRIVS, 1, 0, 0, 0) == -1) {
        perror("prctl");
        seccomp_release(ctx);
        return -1;
    }

    // Instalar el filtro
    ret = seccomp_load(ctx);

    if (ret < 0) {
        fprintf(stderr, "seccomp_load: %s\n",
                strerror(-ret));
        seccomp_release(ctx);
        return -1;
    }

    // Liberar el contexto
    seccomp_release(ctx);

    return 0;
}
```

### Archivo `filtro_seccomp.h`

```c
#ifndef FILTRO_SECCOMP_H
#define FILTRO_SECCOMP_H

int aplicar_seccomp(void);

#endif
```

## Funcionamiento dentro de la sandbox

La función `aplicar_seccomp()` debe ejecutarse en el **proceso hijo**, antes de ejecutar el programa que queremos supervisar.

El orden de ejecución es:

1. El proceso padre crea un hijo utilizando `fork()`.
2. El hijo aplica el filtro mediante `aplicar_seccomp()`.
3. El hijo ejecuta el programa mediante `execv()`.
4. El programa se ejecuta con las restricciones de Seccomp activas.
5. El proceso padre espera su finalización mediante `waitpid()`.

## Pruebas

La primera prueba consiste en ejecutar un programa que intenta utilizar la syscall `getppid`.

El resultado esperado es:

```text
OK: getppid bloquejada amb EPERM
El fill ha acabat amb codi 0
```

Esto demuestra que el kernel ha bloqueado la syscall y que el filtro sigue activo después de `execv()`.

Posteriormente probaremos `SCMP_ACT_KILL_PROCESS`, que permite comprobar que una syscall prohibida puede finalizar el proceso mediante `SIGSYS`.

## Consideraciones para la versión final

La implementación anterior utiliza una lista negra únicamente para comprobar el funcionamiento de Seccomp.

**Para la sandbox definitiva utilizaremos una política más restrictiva basada en una lista blanca**, permitiendo solamente las syscalls necesarias para ejecutar los programas que queramos admitir.

Debemos tener en cuenta que los programas compilados con GCC pueden necesitar llamadas adicionales para cargar bibliotecas e inicializarse, como `openat`, `close`, `mprotect` o `arch_prctl`.

Por eso, la lista de syscalls permitidas deberá adaptarse al entorno de ejecución. Una lista incompleta puede provocar que el programa termine antes de ejecutar su función `main()`.

La política definitiva también deberá coordinarse con los módulos `setrlimit`, `chroot`, gestión de privilegios y supervisión de procesos.

## Chroot:

### IMPLEMENTACION EN C:

#### Libreria
`#include <unistd.h>`

#### Comando:
`int chroot(const char *path);`

devuelve 0 si va y -1 si no (en caso de que no guarda el motivo en errno (variable donde se gurdan los errores)

**MUY IMPORTANTE**: despues de hacer un chroot(direccion) hay que hacer un chdir("/") para definir el directorio de trabajo como el mas alto posible

Como implementarlo? Codigo Ejemplo:
```c
#define _DEFAULT_SOURCE
#include <unistd.h>

int main() {
	//DEFINES LAS "VARIABLES" del chroot antes de lanzar el comando
    const char *nueva_raiz = "/tmp/jaula";
    uid_t uid_limitado = 65534; // nobody (modificable a cualquier usuario que prefeiras, he elegido el nobody porque ya viene sin permisos)
    gid_t gid_limitado = 65534; // nogroup (el codigo default para que no se meta en ningun subgrupo)

    // 1. Cambiar la raíz del sistema de archivos para este proceso
    if (chroot(nueva_raiz) != 0) {
        perror("Error en chroot (¿ejecutaste con sudo?)");
        return 1;
    } 

 	//este if ya te ha hecho el chroot, solo te dara 1 si ha dado un error

    // 2. OBLIGATORIO: mover el directorio actual al nuevo "/"
    if (chdir("/") != 0) {
        perror("Error en chdir");
        return 1;
    }

    // 3. Soltar privilegios de root (equivalente a --groups='' y --userspec)
    if (setgroups(0, NULL) != 0) {
        perror("Error al limpiar grupos suplementarios");
        return 1;
    }
	//aqui configuramos los grupos


    if (setgid(gid_limitado) != 0) {
        perror("Error en setgid");
        return 1;
    }
	//aqui configuramos los subrgrupos

    if (setuid(uid_limitado) != 0) {
        perror("Error en setuid");
        return 1;
    }
	//aqui configuramos el usuario y los permisos, aplicamos al proceso el permiso usuario x (uid en este caso)



    // 4. A partir de aquí, tu código C ya está aislado y sin privilegios
    printf("Encerrado correctamente. Mi UID actual es: %d\n", getuid());
}
```


---

## Ptrace:

Se declara de la siguiente manera:
`long ptrace(enum __ptrace_request request, pid_t pid, void *addr, void *data);`

### Opciones

Hay muchissimas opciones para verlas todas id a ptrace-resumen.md 
aqui hay las mas relevantes.

| Dónde         | Request / opción                        | Para qué                                          |
| ------------- | --------------------------------------- | ------------------------------------------------- |
| Hijo          | `PTRACE_TRACEME`                        | Declararse vigilado antes del `execv`.            |
| Padre, config | `PTRACE_SETOPTIONS` + `TRACESECCOMP`    | Enterarse cuando salta `SCMP_ACT_TRACE`.          |
| Padre, config | `PTRACE_O_EXITKILL`                     | Que el hijo muera si el padre muere.              |
| Padre, config | `TRACEFORK \| TRACEVFORK \| TRACECLONE` | Solo si permites crear procesos o hilos.          |
| Padre, bucle  | `PTRACE_CONT`                           | Reanudar al hijo (reenviando la señal en `data`). |
| Padre, bucle  | `PTRACE_GETREGS` (o `GET_SYSCALL_INFO`) | Saber qué syscall y con qué argumentos.           |
| Padre, bucle  | `PTRACE_PEEKDATA`                       | Leer rutas y cadenas de la memoria del hijo.      |
| Padre, bucle  | `PTRACE_GETEVENTMSG`                    | Distinguir qué regla `TRACE(x)` saltó.            |
| Opcional      | `PTRACE_SETREGS`                        | Anular o falsear una syscall.                     |



**Cómo funciona con seccomp**

1. El hijo se declara vigilado (`PTRACE_TRACEME`).
2. Instalas el filtro con `SCMP_ACT_TRACE(x)` para las syscalls que quieres ver (por ejemplo `openat`).
3. Cuando el hijo la llama, el kernel **lo congela** y despierta al padre en su `waitpid`.
4. El padre lee los registros (qué syscall, qué argumentos), lee la memoria del hijo (la ruta) y lo reanuda o lo mata.




---


## wait4():
Es como un waitpid() pero con la diferencia de que guarda que ha hecho el hijo
Se declara asi:
`pid_t wait4(pid_t pid, int *wstatus, int options, struct rusage *rusage);`


Con los mismos parametros de waitpid y el struct rusage que guarda en los campos del struct:
- `ru_utime` ->Tiempo de CPU en modo usuario (`struct timeval`).
- `ru_stime`->Tiempo de CPU en modo kernel (mucho `stime` indica muchas syscalls).
- `ru_maxrss`->Memoria residente máxima, en **KB** en Linux.
- `ru_minflt`->Fallos de página sin y con acceso a disco.
- `ru_nvcsw`->Cambios de contexto voluntarios e involuntarios.

---

## Analogia:

Imagina que el sandbox es una **cárcel de máxima seguridad** y tu programa es un **preso nuevo** al que quieres tener controlado. El orden del proceso es el orden en que lo vas preparando:

**1. Empiezas como director (root).** Solo el director tiene llaves para montar todas las medidas de seguridad. Por eso el sandbox arranca con permisos de root: sin ellos no podrías aplicar lo siguiente.

**2. `fork()`: llega el preso.** Se crea el proceso hijo. Todo lo que sigue se le aplica solo a él, no al director.

**3. `chroot()` + `chdir("/")`: lo metes en su celda.**  
`chroot("/tmp/jaula")` es decirle: “tu mundo entero es esta celda”. Para él, `/tmp/jaula` pasa a ser “la raíz de todo” y no puede ver ningún pasillo ni edificio de fuera. El `chdir("/")` es **colocarlo físicamente dentro de la celda**. Sin eso, el preso tendría el cuerpo todavía en el pasillo (su directorio de trabajo antiguo) aunque le hayas dicho que su mundo es la celda, y eso es una fuga.

**4. `setgroups`, `setgid`, `setuid`: le quitas el uniforme de director.**  
Hasta ahora el preso conservaba las llaves y credenciales de root. Le quitas la placa de los grupos especiales (`setgroups`), le cambias de departamento (`setgid`) y le pones el uniforme de “nobody” (`setuid`), un usuario sin ningún permiso. Importa el **orden**: si te quitas primero el uniforme de director (`setuid`), ya no tienes autoridad para cambiarte lo demás. Y a partir de aquí **no hay vuelta atrás**.

**5. `setrlimit`: le racionas los recursos.**  
Es el reglamento de la celda: máximo 64 ficheros abiertos (como máximo 64 libros de la biblioteca), un tiempo de CPU limitado (tiempo de patio), memoria limitada (espacio en la celda), etc. El límite de velocidad de tu analogía encaja aquí:

- **Soft** = la señal de 80 km/h: si te pasas, te multan (empiezan a fallar cosas).
- **Hard** = lo máximo que el coche da: ni queriendo puedes pasarlo.

**6. `seccomp`: la lista de acciones permitidas.**  
Los syscalls son las “peticiones” que el preso le hace al kernel (el funcionario de la cárcel): abrir un fichero, escribir, matar a otro proceso... Seccomp es un **guardia en la puerta de la celda con una lista**:

- `SCMP_ACT_KILL_PROCESS` por defecto = “si lo que pides no está en la lista, te elimino”.
- `SCMP_ACT_ALLOW` = las cosas de la lista blanca (`read`, `write`, `exit`...), que sí puede hacer.
- `SCMP_ACT_ERRNO(EPERM)` = “eso no puedes, pero no te castigo”: te digo que no y sigues vivo.
- `seccomp_load` = el guardia empieza a trabajar. **Irreversible**: no se puede despedir al guardia.
- `seccomp_release` = tirar el papel borrador donde apuntaste la lista; el guardia ya la tiene memorizada.

**7. `execv`: por fin empieza su condena.**  
Ahora sí, le entregas el programa real que va a ejecutar. Ya está en su celda, sin credenciales, con recursos limitados y vigilado. Por eso `execve` debe estar en la lista blanca: el guardia ya está activo cuando el preso hace esa última petición.

**Resumen del orden:** primero lo encierras (chroot), luego le quitas los poderes (setuid), después le pones límites (setrlimit), luego lo vigilas (seccomp) y solo entonces lo dejas actuar (execv). Si cambias el orden, el preso puede escapar o tú mismo te quedas sin permisos para terminar de prepararlo.
