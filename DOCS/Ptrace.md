

EJEMPLO PRACTICO QUE SOLO HACE UN WRITE Y LO DETECTA COMO MALO

```c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/ptrace.h>
#include <sys/user.h>
#include <sys/syscall.h>

int main(void)
{
    pid_t hijo = fork(); // Crea el proceso padre/hijo

    if (hijo < 0) { // Comprueba si fork ha fallado
        perror("fork");
        return 1;
    }

    // ------------------ HIJO ------------------
    if (hijo == 0) {
        // Permite que el padre vigile este proceso
        ptrace(PTRACE_TRACEME, 0, NULL, NULL);

        // Se detiene hasta que el padre lo configure
        raise(SIGSTOP);

        // Syscall que el padre debe detectar
        char texto[] = "hola desde el proceso malicioso\n";
        write(STDOUT_FILENO, texto, strlen(texto));

        exit(0);
    }

    // ------------------ PADRE ------------------
    int estado;
    int entrando = 1;

    // Espera la primera parada del hijo
    waitpid(hijo, &estado, 0);

    // Configura ptrace para detenerse en cada syscall
    ptrace(PTRACE_SETOPTIONS, hijo, NULL,
           PTRACE_O_EXITKILL | PTRACE_O_TRACESYSGOOD);

    // Reanuda el hijo hasta su primera syscall
    ptrace(PTRACE_SYSCALL, hijo, NULL, NULL);

    // Vigila al hijo continuamente
    while (waitpid(hijo, &estado, 0) != -1) {
        // Termina el bucle si el hijo ya ha muerto o salido
        if (WIFEXITED(estado) || WIFSIGNALED(estado))
            break;

        // Comprueba que el hijo está detenido
        if (WIFSTOPPED(estado)) {
            // Comprueba si la parada corresponde a una syscall
            if (WSTOPSIG(estado) == (SIGTRAP | 0x80)) {
                struct user_regs_struct registros;

                // Lee los registros del proceso hijo
                ptrace(PTRACE_GETREGS, hijo, NULL, &registros);

                // PTRACE_SYSCALL produce una parada al entrar
                // y otra al salir de cada syscall
                if (entrando) {
                    // orig_rax contiene el número de syscall
                    if (registros.orig_rax == SYS_write) {
                        int fd = registros.rdi;
                        unsigned long direccion = registros.rsi;
                        unsigned long longitud = registros.rdx;
                        char buffer[100] = {0};

                        // Lee el texto escrito por el hijo
                        for (unsigned long i = 0;
                             i < longitud && i < sizeof(buffer) - 1;
                             i += sizeof(long)) {
                            long palabra = ptrace(
                                PTRACE_PEEKDATA,
                                hijo,
                                (void *)(direccion + i),
                                NULL
                            );

                            memcpy(buffer + i, &palabra, sizeof(long));
                        }

                        printf("Syscall detectada: write\n");
                        printf("fd: %d\n", fd);
                        printf("Texto: %s\n", buffer);
                        printf("Longitud: %lu\n", longitud);
                        printf("MALICIOSO: el proceso sera detenido\n");

                        // Mata al proceso hijo
                        kill(hijo, SIGKILL);
                        waitpid(hijo, &estado, 0);
                        break;
                    }

                    entrando = 0; // Ahora sigue la salida de la syscall
                } else {
                    entrando = 1; // Ahora sigue la entrada de la siguiente
                }
            }
        }

        // Reanuda al hijo hasta su siguiente syscall
        ptrace(PTRACE_SYSCALL, hijo, NULL, NULL);
    }

    printf("El proceso hijo ha sido matado\n");

    return 0;
}
```


Tabla registros de llamadas

| Registro | Argumento          |
| -------- | ------------------ |
| `rdi`    | Primer argumento   |
| `rsi`    | Segundo            |
| `rdx`    | Tercero            |
| `r10`    | Cuarto             |
| `r8`     | Quinto             |
| `r9`     | Sexto              |
| `rax`    | Resultado o salida |