#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>
#include <stdlib.h>

int main() {
    pid_t pid = fork();
    int status;

    if (pid < 0) {
        perror("Proces fill no executat");
        return 1;
    }
    else if (pid == 0) {

        // Fill: creacio del programa de prova
        FILE *fitxer = fopen("execucio_prog2.c", "w");

        if (fitxer == NULL) {
            perror("Error en crear el fitxer");
            return 1;
        }

        fputs(
            "#include <stdio.h>\n"
            "#include <unistd.h>\n"
            "#include <fcntl.h>\n"
            "#include <string.h>\n"
            "\n"
            "int main() {\n"
            "\n"
            "    int fd = openat(AT_FDCWD, \"programa_maligno.txt\",\n"
            "                    O_WRONLY | O_CREAT | O_TRUNC, 0644);\n"
            "\n"
            "    if (fd == -1) {\n"
            "        perror(\"Error en crear el fitxer\");\n"
            "        return 1;\n"
            "    }\n"
            "\n"
            "    char text[] = \"Hola\\n\";\n"
            "\n"
            "    if (write(fd, text, strlen(text)) != (ssize_t)strlen(text)) {\n"
            "        fprintf(stderr, \"Error en escriure el fitxer\\n\");\n"
            "        close(fd);\n"
            "        return 1;\n"
            "    }\n"
            "\n"
            "    close(fd);\n"
            "    return 0;\n"
            "}\n",
            fitxer
        );

        fclose(fitxer);

        // Creacio del net
        pid_t pid_nieto = fork();

        if (pid_nieto < 0) {
            perror("Proces net no executat");
            return 1;
        }
        else if (pid_nieto == 0) {

            // Net: compila el programa
            execlp("gcc", "gcc", "execucio_prog2.c", "-o", "execucio_prog2", (char *)NULL);

            perror("Error en execlp de gcc");
            return 1;
        }
        else {

            // El fill espera que acabi la compilacio
            if (waitpid(pid_nieto, &status, 0) == -1) {
                perror("Error en waitpid");
                return 1;
            }

            if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {

                execlp("./execucio_prog2", "execucio_prog2", (char *)NULL);

                perror("Error en execlp");
                return 1;
            }
            else {
                printf("Error de compilacio\n");
                return 1;
            }
        }
    }
    else {

        // Pare
        printf("Ara dormire una estoneta\n");

        sleep(1);

        if (waitpid(pid, &status, 0) == -1) {
            perror("Error en waitpid");
            return 1;
        }

        // Neteja del fitxer temporal de prova
        if (unlink("execucio_prog2.c") == -1) {
            perror("Error en eliminar el fitxer");
        }
        else {
            printf("Fitxer eliminat correctament\n");
        }

        printf("El meu pid es: %d\n", getpid());
    }

    return 0;
}
