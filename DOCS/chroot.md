En la práctica, usar chroot consiste en construir un "mini sistema operativo" dentro de una carpeta normal y luego encerrar un proceso dentro de ella. Si intentas ejecutar chroot sobre una carpeta vacía,
 fallará porque dentro de esa carpeta no habrá ni siquiera una terminal (/bin/bash o /bin/sh) que arrancar.


Con Chroot entramos a un repo de archivos con permmisos menores, en este repo no podemos hacer c.. porque para el proceso no existe nada por encima

Permisos de la carpeta: La carpeta que hará de raíz y los ejecutables de su interior deben tener permisos de lectura y ejecución (chmod 755) para el usuario
que vaya a operar dentro, y pertenecer a root:root para que nadie pueda alterar la estructura de la jaula desde dentro.

sudo chroot [OPCIONES] NUEVO_ROOT [COMANDO [ARGUMENTOS...]]

[OPCIONES] (opcional): Modificadores que alteran los permisos o el directorio inicial
 antes de lanzar el proceso. Deben colocarse obligatoriamente antes de NUEVO_ROOT:


--userspec=usuario:grupo — Cambia la identidad con la que se ejecutará el comando dentro de la jaula.

--groups=grupo1,grupo2 — Define los grupos secundarios del proceso.


NUEVO_ROOT (obligatorio): Ruta original en nuestro ordenador que pasa a comportarse como jaula


Si se hiciese un Chroot sin Opciones de nuevo Root, como el chroot pide sudo para ejecutar el comando entrarias en la "jaula" con permisos de root
Para evitar esto configuramos las opciones especificando los permisos de un usuario y un grupo en especifico.

Para poner un ejemplo usamos el usuario default en linux que es nobody, este no tiene permisos sobre nada pongamos 
un directorio cualquiera que sera nuestra "jaula", el proceso al que queremos bajar permisos para que tenga los de nobody.

El comando con chroot seria : sudo chroot --userspec=nobody:nogroup --groups='' /tmp/jaula /bin/bash

el --groups='' es para que el usuario no entre en ningun grupo secundario de nobody (en este caso no tiene) pero es importante ponerlo para otro grupo que podria 
ser que si tenga subrgrupos con algun permiso distinto.

el /temp/jaula es el directorio NUESTRO, DE NUESTRO ORDENADOR que queremos arrancar y que pase a ser como jaula. El /bin/bash es el directorio base que el vera
