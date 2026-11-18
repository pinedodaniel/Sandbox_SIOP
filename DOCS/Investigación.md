Orden de como funciona:
1. El sandbox arranca como root (o con `sudo`).
2. En el hijo, tras `fork()`: `chroot()` y luego `chdir("/")`.
3. Se baja privilegios: `setgroups`, `setgid`, `setuid`.
4. Se aplican los `setrlimit`.
5. Se instala el filtro `seccomp`.
6. `execv` del programa.

### Setrlimit:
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
### seccomp:



### chroot:



### ptrace:





