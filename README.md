# Proyecto SO: sandbox con análisis de comportamiento

### NOTA: 
En C no son .cpp y .hpp los archivos de especificacion y implementacion son: .c y .h
es necessario instalar esta libreria:

sudo dnf install libseccomp-devel     # Fedora

sudo apt install libseccomp-devel     # Debian/Ubuntu

sudo dnf install audit-libs-devel     # Fedora

sudo apt install libaudit-dev         # Debian/Ubuntu

## Qué es

Un programa en C que ejecuta otro programa no confiable de forma controlada, lo restringe y registra lo que intenta hacer.

```
./sandbox --policy estricta.conf ./programa_sospechoso.static
```

## Qué hace

1. **Lanza y supervisa** el programa (`fork`, `exec`, `waitpid`, timeout con `alarm`/`kill`).
2. **Limita recursos**: CPU, memoria, procesos y ficheros (`setrlimit`).
3. **Bloquea syscalls peligrosas** con un filtro (`seccomp`).
4. **Aísla ficheros** (`chroot`) y baja privilegios.
5. **Observa su comportamiento** (`ptrace` y `/proc`): ficheros que toca, procesos que crea, conexiones que intenta, consumo anómalo.
6. **Da un veredicto** (limpio, sospechoso o malicioso) con puntuación por reglas.

## Temario vs. investigación

- **Del temario**: `fork`, `exec`, `wait`, señales, `open`/`read`/`write`, `dup2`, pipes.
- **A investigar**: `setrlimit`, `seccomp`, `chroot` y, lo más difícil, `ptrace`.

## Reparto (8 personas)

| Módulo | Personas |
|---|---|
| Lanzador y supervisor | 2 |
| Seccomp y perfiles | 1-2 |
| Monitor `ptrace` | 2 |
| Motor de reglas y `/proc` | 1-2 |
| Programas de prueba, tests, memoria y demo | 1-2 |

## Plan (2 semanas)

| Días | Objetivo |
|---|---|
| 1-2 | Formato de eventos, interfaces entre módulos y prototipos aislados |
| 3-6 | Primera integración: lanzar un programa con un filtro y un límite |
| 7-12 | Motor de reglas, perfiles, `chroot`, programas de prueba y tests |
| 13-14 | Memoria, ensayo de la demo y margen para imprevistos |

## Reglas de seguridad

- Probar todo en una VM y siempre con límites.
- Nada de malware real: solo programas de prueba que simulan comportamientos (leer un fichero, conectar a localhost, crear hijos).
- Fijar una arquitectura común (x86_64) para que los números de syscall coincidan.

## Plan B

Si `ptrace` se complica, el proyecto sigue siendo una sandbox sólida con `seccomp`, límites y `/proc`. El motor de reglas puede alimentarse de esas fuentes.
