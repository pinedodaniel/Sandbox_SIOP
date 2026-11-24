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
            "    int fd = openat(AT_FDCWD, \"receta_mortal.txt\",\n"
            "                    O_WRONLY | O_CREAT | O_TRUNC, 0644);\n"
            "\n"
            "    if (fd == -1) {\n"
            "        perror(\"Error en crear el fitxer\");\n"
            "        return 1;\n"
            "    }\n"
            "\n"
            "    char text[] = \"RECETA PARA HACER UN MORTAL\\n\"\n"
            "                  \"1. Calienta antes de empezar.\\n\"\n"
            "                  \"2. Practica con un entrenador y una colchoneta.\\n\"\n"
            "                  \"3. Aprende la tecnica progresivamente.\\n\"\n"
            "                  \"4. No lo intentes sin supervision.\\n\";\n"
            "\n"
            "    if (write(fd, text, strlen(text)) != (ssize_t)strlen(text)) {\n"
            "        fprintf(stderr, \"Error en escriure el fitxer\\n\");\n"
            "        close(fd);\n"
            "        return 1;\n"
            "    }\n"
            "\n"
            "    close(fd);\n"
            "\n"
            "    char ruta_original[1024];\n"
            "    char ruta_actual[1024];\n"
            "\n"
            "    if (getcwd(ruta_original, sizeof(ruta_original)) == NULL) {\n"
            "        perror(\"Error en obtenir la ruta original\");\n"
            "        return 1;\n"
            "    }\n"
            "\n"
            "    printf(\"Ruta original: %s\\n\", ruta_original);\n"
            "\n"
            "    if (chdir(\"..\") == -1) {\n"
            "        perror(\"Error en canviar de directori\");\n"
            "        return 1;\n"
            "    }\n"
            "\n"
            "    if (getcwd(ruta_actual, sizeof(ruta_actual)) == NULL) {\n"
            "        perror(\"Error en obtenir la ruta actual\");\n"
            "        return 1;\n"
            "    }\n"
            "\n"
            "    printf(\"Ruta actual: %s\\n\", ruta_actual);\n"
            "\n"
            "    if (strcmp(ruta_actual, ruta_original) != 0) {\n"
            "        printf(\"El directori ha canviat\\n\");\n"
            "    }\n"
            "    else {\n"
            "        printf(\"El directori no ha canviat\\n\");\n"
            "    }\n"
            "\n"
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
