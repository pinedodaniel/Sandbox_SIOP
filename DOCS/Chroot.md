En la práctica, usar chroot consiste en construir un "mini sistema operativo" dentro de una carpeta normal y luego encerrar un proceso dentro de ella. Si intentas ejecutar chroot sobre una carpeta vacía,
fallará porque dentro de esa carpeta no habrá ni siquiera una terminal (/bin/bash o /bin/sh) que arrancar.


Con Chroot entramos a un repo de archivos con permmisos menores, en este repo no podemos hacer c.. porque para el proceso no existe nada por encima

Permisos de la carpeta: La carpeta que hará de raíz y los ejecutables de su interior deben tener permisos de lectura y ejecución (chmod 755) para el usuario
que vaya a operar dentro, y pertenecer a root:root para que nadie pueda alterar la estructura de la jaula desde dentro.

### Comando en terminal

**sudo chroot [OPCIONES] NUEVO_ROOT [COMANDO [ARGUMENTOS...]]***

[OPCIONES] (opcional): Modificadores que alteran los permisos o el directorio inicial
 antes de lanzar el proceso. Deben colocarse obligatoriamente antes de NUEVO_ROOT:

##### Usuario
**--userspec=usuario:grupo** — Cambia la identidad con la que se ejecutará el comando dentro de la jaula.

##### Grupo
**--groups=grupo1,grupo2** — Define los grupos secundarios del proceso.

NUEVO_ROOT (obligatorio): Ruta original en nuestro ordenador que pasa a comportarse como jaula


Si se hiciese un Chroot sin Opciones de nuevo Root, como el chroot pide sudo para ejecutar el comando entrarias en la "jaula" con permisos de root
Para evitar esto configuramos las opciones especificando los permisos de un usuario y un grupo en especifico.

Para poner un ejemplo usamos el usuario default en linux que es nobody, este no tiene permisos sobre nada pongamos 
un directorio cualquiera que sera nuestra "jaula", el proceso al que queremos bajar permisos para que tenga los de nobody.

##### Ejemplo
El comando con chroot seria : **sudo chroot --userspec=nobody:nogroup --groups='' /tmp/jaula /bin/bash**

el **--groups=**'' es para que el usuario no entre en ningun grupo secundario de nobody (en este caso no tiene) pero es importante ponerlo para otro grupo que podria 
ser que si tenga subrgrupos con algun permiso distinto.

el /temp/jaula es el directorio NUESTRO, DE NUESTRO ORDENADOR que queremos arrancar y que pase a ser como jaula. El /bin/bash es el directorio base que el vera


## IMPLEMENTACION EN C:

#### Libreria
#include <unistd.h>

#### Comando:
int chroot(const char *path);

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
<<<<<<< HEAD:DOCS/chroot.md
```
=======
```
>>>>>>> 996b035 (funcionamiento grandes rasgos chroot):DOCS/Chroot.md
