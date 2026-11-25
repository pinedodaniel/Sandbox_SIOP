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
   * version con fscanf tambien se puede hacer con read pero es mas dificil aunque tiene mas a ver con el temario
   * Para esta version habria que eliminarlo de abajo
   * 
    char peligrosas[100][64]; //tabla de 100 filas i cada una con espacio para 63 caracteres.
    int n; //numero de syscalls
    FILE *f fopen(argv[2], "r"); //abrimos el fichero de configuracion i f es el puntero de lectura que va avanzando
    fscanf(f, "%d", &n); // guardamos el numero de syscalls en N
    for(int i = 0; i < n; i++){
		fscanf(f, "%63s", peligrosas[i]); vamos guardando cada linea en peligrosas
    }
    fclose(f);
 */
 //--------------------------
 
 /* 
  * Esta version parece mas compleja pero se lee todo el texto del .conf en el buf i despues se va extrayendo linea por linea i se pone peligrosas.
  * igualmente hay que eliminar el peligrosas de a bajo.
  * 
  * char buf[4096];
	char peligrosas[100][64];
	
	int fd = open(argv[2], O_RDONLY);
	int len = read(fd, buf, sizeof(buf-1));
	close(fd);
	buf[len] = '\0';
	int n = atoi(buf);
	int pos = 0;
	while(buf[pos] != '\n') pos++;
	pos++;
	
	for(int i = 0; i < n && buf[pos] != '\0'){
		int j = 0;
		while(buf[pos] != '\n' && buf[pos] != '\0'){
			peligrosas[i][j] = buf[pos];
			j++;
			pos++;
		}
		peligrosas[i][j] = '\0';
		pos++;
	} 
   */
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
      execlp("cp", "cp", argv[3], "/tmp/jaula/jocs_prova/program",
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

    execlp("./jocs_prova/program", "./jocs_prova/program", (char *)NULL);
    fprintf(stderr, "execlp: %s\n", strerror(errno));
    _exit(127);

  } else {
    int status;
    pid_t terminado = waitpid(pid, &status, 0);
    if (terminado < 0) {
      perror("WAIT FALLO");
      exit(1);
    }

    ptrace(PTRACE_SETOPTIONS, pid, 0,
           PTRACE_O_TRACESECCOMP | PTRACE_O_EXITKILL | PTRACE_O_TRACEFORK |
               PTRACE_O_TRACECLONE | PTRACE_O_TRACEVFORK);

    ptrace(PTRACE_CONT, pid, NULL, NULL);

    char nombre[20] = "benigno";
    int maquina = audit_detect_machine();
    unsigned int contador = 0;
    int nprocs = 1;

    while (nprocs > 0) {
      pid_t wpid = waitpid(-1, &status, 0);
      if (wpid == -1) {
        if (errno == ECHILD)
          break;
        perror("waitpid");
        break;
      }

      if (WIFEXITED(status) || WIFSIGNALED(status)) {
        nprocs--;
        if (nprocs <= 0) {
          printf("Programa %s i numero errors %u\n", nombre, contador);
          exit(0);
        }
        continue;
      }

      if (!WIFSTOPPED(status)) {
        ptrace(PTRACE_CONT, wpid, NULL, NULL);
        continue;
      }

      unsigned int event = (unsigned int)status >> 16;
      if (event == PTRACE_EVENT_FORK || event == PTRACE_EVENT_VFORK ||
          event == PTRACE_EVENT_CLONE) {
        unsigned long new_pid = 0;
        if (ptrace(PTRACE_GETEVENTMSG, wpid, 0, &new_pid) == 0) {
          nprocs++;
          ptrace(PTRACE_CONT, (pid_t)new_pid, NULL, NULL);
        }
        ptrace(PTRACE_CONT, wpid, NULL, NULL);
        continue; // salta todo lo que queda de bucle i va a la siguiente
                  // iteracion de while.
      }

      if (event == PTRACE_EVENT_SECCOMP) {
        struct user_regs_struct regs;
        ptrace(PTRACE_GETREGS, wpid, NULL, &regs);
        imprimir_syscall(&regs, maquina);
		contador +=1;
        const char *sc = audit_syscall_to_name((int)regs.orig_rax, maquina);
        int sospechosa = 0;
        if (sc) {
		// Eliminar esto si usamos archivos de configuracion.
          const char *peligrosas[] = {
              "execve",       "execveat",
              "fork",         "vfork",
              "clone",        "clone3",
              "open",         "openat",
              "openat2",      "creat",
              "unlink",       "unlinkat",
              "rename",       "renameat",
              "renameat2",    "socket",
              "connect",      "bind",
              "listen",       "accept",
              "accept4",      "sendto",
              "sendmsg",      "sendmmsg",
              "recvfrom",     "recvmsg",
              "recvmmsg",     "ptrace",
              "mount",        "umount2",
              "pivot_root",   "setuid",
              "setgid",       "setreuid",
              "setregid",     "setresuid",
              "setresgid",    "setgroups",
              "capset",       "unshare",
              "setns",        "init_module",
              "finit_module", "delete_module",
              "kexec_load",   "kexec_file_load",
              "reboot",       "chroot",
              "kill",         "tkill",
              "tgkill",
          };
          for (int i = 0; i < 51; i++) {
            if (strcmp(sc, peligrosas[i]) == 0) {
              sospechosa = 1;
              break;
            }
          }
        }

        if (sospechosa) {
          contador += 1;
        }
        if (contador > 3 && contador < 5) {
			strcpy(nombre, "sospechoso");
        } else if (contador >= 5) {
            kill(wpid, SIGKILL);
            printf("Programa Malicioso\n");
            exit(0);
        }
      }

      ptrace(PTRACE_CONT, wpid, NULL, NULL);
    }

    printf("Programa %s i numero errors %u\n", nombre, contador);
  }
}
