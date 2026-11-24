#include "limit_recursos.h"
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/wait.h>

int main(void)
{
    pid_t pid = fork();

    if (pid == -1) {
        perror("fork");
        return EXIT_FAILURE;
    }

    if (pid == 0) {
        // Proces fill
        if (aplicar_limites() == -1) {
            _exit(125);
        }

        char *args[] = {"./programa", NULL};

        execv("./programa", args);

        perror("execv");
        _exit(127);
    }

    // Proces pare
    int status;

    if (waitpid(pid, &status, 0) == -1) {
        perror("waitpid");
        return EXIT_FAILURE;
    }

    if (WIFEXITED(status)) {
        int codi = WEXITSTATUS(status);

        if (codi == 0) {
            printf("[OK] Programa executat correctament.\n");
        } else if (codi == 125) {
            printf("[ERROR] No s'han pogut aplicar els limits.\n");
        } else if (codi == 127) {
            printf("[ERROR] No s'ha pogut executar el programa.\n");
        } else {
            printf("[AVIS] El programa ha acabat amb error (codi %d).\n",
                   codi);
        }

    } else if (WIFSIGNALED(status)) {
        int senyal = WTERMSIG(status);

        switch (senyal) {
            case SIGSYS:
                printf("[ALERTA] Possible programa malicios: syscall prohibida per Seccomp.\n");
                break;

            case SIGXCPU:
                printf("[ALERTA] Programa sospitos: limit de CPU superat.\n");
                break;

            case SIGXFSZ:
                printf("[ALERTA] Programa sospitos: limit de mida de fitxer superat.\n");
                break;

            case SIGKILL:
                printf("[AVIS] El programa ha estat finalitzat amb SIGKILL.\n");
                break;

            case SIGSEGV:
                printf("[AVIS] El programa ha provocat un error de memoria.\n");
                break;

            default:
                printf("[AVIS] Programa finalitzat pel senyal %d.\n",
                       senyal);
                break;
        }
    }

    return EXIT_SUCCESS;
}
