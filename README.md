# Usar bajo riesgo y responsabilidad del usuario.


# Proyecto SO: sandbox con análisis de comportamiento

![Estado: en desarrollo](https://img.shields.io/badge/estado-en%20desarrollo-yellow)
![Licencia: MIT](https://img.shields.io/badge/licencia-MIT-green)
![Lenguaje: C](https://img.shields.io/badge/lenguaje-C-blue)
![Plataforma: Linux](https://img.shields.io/badge/plataforma-Linux-lightgrey)


Librerias necessarias:

sudo dnf install libseccomp-devel     # Fedora

sudo apt install libseccomp-dev     # Debian/Ubuntu

sudo dnf install audit-libs-devel     # Fedora

sudo apt install libaudit-dev         # Debian/Ubuntu

## Qué es

Un programa en C que ejecuta otro programa no confiable de forma controlada, lo restringe y registra lo que intenta hacer.

- Se ejecuta de la siguiente manera:
```
./sandbox --policy estricta.conf ./programa_sospechoso.static
```

- Para compilar el main:
```
make 
```

- Para compilar los juegos de prueba:
```
make jocs-static
```

## Qué hace

1. **Limita recursos**: CPU, memoria, procesos y ficheros (`setrlimit`).
3. **Detecta syscalls peligrosas** con un filtro (`seccomp`).
4. **Aísla ficheros** (`chroot`) y baja privilegios.
5. **Observa su comportamiento** (`ptrace`).
6. **Da un veredicto** (limpio, sospechoso o malicioso) con puntuación por reglas.

## Temario vs. investigación

- **Del temario**: `fork`, `exec`, `wait`, señales, `open`/`read`/`write`.
- **A investigar**: `setrlimit`, `seccomp`, `chroot`,`ptrace` y  mas.


## Apuntes a hacer:

- Es funcional con todos los juegos de prueba y es una versión sencilla y, posiblemente tenga errores al detectar programas complejos o muy grandes.
- La mayoria de juegos de prueva son inofensivos aunque pueden saturar un poco los recursos del sistema.
- Hay ciertos juegos como fork_bomb que pueden llegar a provocar un apagado del ordenador

## TO-DO
- Usar PeekData en ptrace para ver los parametros como texto.
- Añadir un set de rules mejorado para detectar reads de archivos personales y augmentar el contador aun mas.
- Accepto sugerencias
