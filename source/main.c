#include <errno.h>
#include <fcntl.h>
#include <libaudit.h>
#include <limits.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ptrace.h>
#include <sys/types.h>
#include <sys/user.h>
#include <sys/wait.h>
#include <unistd.h>

#include "events/events.h"
#include "filter_seccomp/filter.h"
#include "limits_chroot/limits.h"
#include "monitor_ptrace/monitor.h"
#include "rules/rules.h"
#include "setrlimit/limit_recursos.h"
// EL PADRE ES EL PROCESO PRINCIPAL EL IF ES EL HIJO QUE SERA LANZADO CON UN
// ARCHIVO MALICIOSO

int main(int argc, char *argv[]) {
  if (argc != 4) {
    printf("ERROR: Numero de parametros incorrecto\n");
    exit(-1);
  }
  /*
    char politica[] = argv[1];
    char conf[] = argv[2];
  */
  char *nprograma = argv[3];

  int pid = fork();

  // errores pid
  if (pid < 0) {
    printf("ERROR: fallo al crear el hijo\n");
    exit(-1);
  }

  // hijo
  if (pid == 0) {
    ptrace(PTRACE_TRACEME, 0, 0, 0);
    raise(SIGSTOP);

    if (aplicar_limites() == -1) {
      fprintf(stderr, "ERROR: No s'ha pogut aplicar els limits\n");
      _exit(125);
    }

    // Crear el filtre Seccomp
    scmp_filter_ctx ctx = crear_filtro();

    if (ctx == NULL) {
      fprintf(stderr, "ERROR: crear_filtro fallo\n");
      _exit(1);
    }

    // Afegir les regles
    if (añadir_filtros(ctx) < 0) {
      fprintf(stderr, "ERROR: añadir_filtros fallo\n");
      seccomp_release(ctx);
      _exit(1);
    }

    int creat = crea();
    if (creat == 1) {
      exit(-1);
    }
    if (fork() == 0) {
      execlp("cp", "cp", argv[3], "/tmp/jaula/jocs_prova/execucio",
             (char *)NULL);
      // No se ejecuta el exclp.
      return -1;
    }

    sleep(3);

    // lanzador y bajada de permisos
    int jaula = crood();
    if (jaula == 1) {
      exit(-1);
    }

    int cdir1 = cdir();
    int grupos = groups();
    if (cdir1 == 1 || grupos == 1) {
      exit(-1);
    }

    int gid1 = gid(65534);
    int uid1 = uid(65534);
    if (gid1 == 1 || uid1 == 1) {
      exit(-1);
    }
    // Carregar el filtre
    if (cargar_filtro(ctx) < 0) {
      fprintf(stderr, "ERROR: cargar_filtro fallo\n");
      _exit(1);
    }

    execlp(nprograma, nprograma, (char *)NULL);
    printf("ERROR: Fallo en el exclp");
    return -1;

  } else {
    int status;
    pid_t terminado = wait(&status);
    ptrace(PTRACE_SETOPTIONS, pid, 0,
           PTRACE_O_TRACESECCOMP | PTRACE_O_EXITKILL);
    ptrace(PTRACE_CONT, pid, NULL, NULL);

    // OBLIGATORIO: SI EL PROCESO "MALICIOSO HIJO" SE EJECUTA CORRECTAMENTE QUE
    // ACABE EN 0
    char nombre[20] = "benigno";
    int maquina = audit_detect_machine();
    unsigned int contador = 0;
    while (waitpid(pid, &status, 0) != -1) {
      if (WIFEXITED(status) || WIFSIGNALED(status)) {
        kill(pid, SIGKILL);
        printf("Programa %s i numero errors %d", nombre, contador);
        exit(0);
      }

      if ((status >> 16) == PTRACE_EVENT_SECCOMP) {
        contador += 1;
        if (contador > 3 && contador < 5) {
          strcpy(nombre, "sospechoso");
        } else if (contador >= 5) {
          kill(pid, SIGKILL);
          printf("Programa Malicioso");
          exit(0);
        }
        struct user_regs_struct regs;
        ptrace(PTRACE_GETREGS, pid, NULL,
               &regs); // guardo los registros en regs
        imprimir_syscall(&regs, maquina);
      }
      ptrace(PTRACE_CONT, pid, NULL, NULL);
    }
    if (terminado < 0) {
      perror("WAIT FALLO: \n");
    }
  }
}
