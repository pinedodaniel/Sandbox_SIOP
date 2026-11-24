
#include "limit_recursos.h"
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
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
        printf("El fill ha acabat amb codi %d\n",
               WEXITSTATUS(status));
    } else if (WIFSIGNALED(status)) {
        printf("El fill ha acabat pel senyal %d\n",
               WTERMSIG(status));
    }

    return EXIT_SUCCESS;
}
