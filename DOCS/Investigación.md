Orden de como funciona:
1. El sandbox arranca como root (o con `sudo`).
2. En el hijo, tras `fork()`: `chroot()` y luego `chdir("/")`.
3. Se baja privilegios: `setgroups`, `setgid`, `setuid`.
4. Se aplican los `setrlimit`.
5. Se instala el filtro `seccomp`.
6. `execv` del programa.

## Setrlimit:
#### Que hace
Setrlimit, bàsicamente limita los recursos que puede consumir un processo.

#### Como se implementa
Este es el include necesario:
`#include <sys/resource.h>`

La funcion esta especificada de la siguiente manera:
`int setrlimit(int resource, const struct rlimit *rlim);´

La llamada devuelve:
- 0 si todo va bien.
- -1 si hay algún error.


**Que es `resource` ?**
Es lo que quieres limitar:

| Constante     | Recurso                                    |
| ------------- | ------------------------------------------ |
| RLIMIT_CPU    | Segundos de CPU                            |
| RLIMIT_AS     | Memoria virtual total (bytes)              |
| RLIMIT_NOFILE | Nº de ficheros abiertos                    |
| RLIMIT_NPROC  | Nº de procesos del usuario                 |
| RLIMIT_FSIZE  | Tamaño máximo de un fichero que se escribe |
| RLIMIT_STACK  | Tamaño de la pila                          |
| RLIMIT_CORE   | Tamaño del core dump                       |


**Que es `const struct rlimit *rlim`?**

Es un struct con dos valores el *hard limit* y el *soft limit*. Siempre se declara asi:
```c
struct rlimit {
    rlim_t rlim_cur = 65;  /* Soft limit (los valores si pueden cambiarse)*/
    rlim_t rlim_max = 80;  /* Hard limit (los valores si pueden cambiarse)*/
};
```

Para que sirve cada uno? Pues una analogia de la IA para entenderlo es esta:
Imagina un límite de velocidad:
- **Soft** = el límite que pone la señal (80 km/h). Es el que te multan.
- **Hard** = lo máximo que el coche puede dar. No puedes configurar la señal por encima.

Es decir que un processo puede pasar el soft limit pero entonces empezara a fallar y, por ejemplo, habra forks que no funcionen.

Y a partir del hard el processo no puede pasar.

**Ejemplo:**
En el siguiente ejemplo se ponen ambos limites a 64 por lo tanto el programa solo podra abrir 64 ficheros.
```c
struct rlimit rl = { .rlim_cur = 64, .rlim_max = 64 };
setrlimit(RLIMIT_NOFILE, &rl);
```


## Seccomp:
Se necesita este include:
`#include <seccomp.h>`

**Que és:**
És un filtro que el kernel consulta antes de ejecutar cualquier syscall (llamadas al sistema como open, write, read, pause, kill, etc.).

**Como se implementa:**
Aqui tenemos una función en la que se aplica un filtro para ver como  funciona.

1. Iniciar:
`scmp_filter_ctx ctx = seccomp_init(SCMP_ACT_KILL_PROCESS);`
Crea un filtro y se guarda la direccion del filtro en **ctx**.
**Parametros:**
- `SCMP_ACT_KILL_PROCESS`: lista blanca (todo prohibido salvo lo que permitas).
- `SCMP_ACT_ALLOW`: lista negra (todo permitido salvo lo que prohíbas).

2. Añadir
`seccomp_rule_add(ctx, SCMP_ACT_ALLOW, permitidas[i], 0)`
Se añade al filtro **ctx** las reglas `permitidas[i]` en este caso és un conjunto de reglas que se definen en un vector.

| ACCION                  | QUE PASA                                                                             | CUANDO USARLA                                                        |
| ----------------------- | ------------------------------------------------------------------------------------ | -------------------------------------------------------------------- |
| `SCMP_ACT_ALLOW`        | La syscall se ejecuta con normalidad                                                 | Lista blanca: lo que el programa sí puede hacer                      |
| `SCMP_ACT_KILL_PROCESS` | Mata **todo el proceso** (con todos sus hilos) con `SIGSYS`                          | Acción por defecto en modo estricto                                  |
| `SCMP_ACT_KILL_THREAD`  | Mata **solo el hilo** que hizo la syscall                                            | Casi nunca; solo si hay hilos y quieres matar uno                    |
| `SCMP_ACT_ERRNO(e)`     | La syscall **no se ejecuta** y devuelve `-1` con `errno = e`; el programa sigue vivo | Modo permisivo: que el programa se entere de que no puede, sin morir |
| `SCMP_ACT_TRAP`         | Envía `SIGSYS` al proceso, que **puede capturarla** con un manejador                 | Depuración o emular syscalls                                         |
| `SCMP_ACT_TRACE(x)`     | Avisa a un `ptrace` que esté vigilando; `x` es un valor que le llega al monitor      | El puente con vuestro módulo `ptrace`                                |
| `SCMP_ACT_LOG`          | La deja pasar pero la **registra** en el log del kernel                              | Observar sin bloquear                                                |
| `SCMP_ACT_NOTIFY`       | Pasa la decisión a un proceso en espacio de usuario (el supervisor)                  | Avanzado; requiere kernel reciente                                   |


Devuelve  0 si va bien -1 si falla en algo?

3. Cargar
`seccomp_load(ctx)`
Hasta llegar a este paso se construia el filtro. Este comando aplica el filtro y es irreversible.

4. Limpiar
`seccomp_release(ctx);`
Vacia memoria del puntero **ctx**.
El filtro sigue activo.

```c
#include <seccomp.h>
#include <stdio.h>

int aplicar_seccomp(void) {
    /* Por defecto: matar el proceso */
    scmp_filter_ctx ctx = seccomp_init(SCMP_ACT_KILL_PROCESS);
    if (ctx == NULL) { fprintf(stderr, "seccomp_init falló\n"); return -1; }

    /* Syscalls permitidas (lista blanca) */
    int permitidas[] = {
        SCMP_SYS(read), SCMP_SYS(write), SCMP_SYS(exit), SCMP_SYS(exit_group),
        SCMP_SYS(brk), SCMP_SYS(mmap), SCMP_SYS(munmap), SCMP_SYS(fstat),
        SCMP_SYS(execve)   /* necesaria: el filtro ya está activo en el exec */
    };

    for (size_t i = 0; i < sizeof(permitidas) / sizeof(permitidas[0]); i++) {
        if (seccomp_rule_add(ctx, SCMP_ACT_ALLOW, permitidas[i], 0) < 0) {
            fprintf(stderr, "seccomp_rule_add falló\n");
            seccomp_release(ctx);
            return -1;
        }
    }

    /* Ejemplo: open falla con EPERM en vez de matar */
    seccomp_rule_add(ctx, SCMP_ACT_ERRNO(EPERM), SCMP_SYS(open), 0);

    if (seccomp_load(ctx) < 0) {      /* aquí se instala de verdad */
        fprintf(stderr, "seccomp_load falló\n");
        seccomp_release(ctx);
        return -1;
    }
    seccomp_release(ctx);              /* libera memoria; el filtro sigue activo */
    return 0;
}
```

## Chroot:

### IMPLEMENTACION EN C:

#### Libreria
`#include <unistd.h>`

#### Comando:
`int chroot(const char *path);`

devuelve 0 si furula y -1 si no (en caso d k no guarda el motivo en errno (no se que es))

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

## Ptrace:





