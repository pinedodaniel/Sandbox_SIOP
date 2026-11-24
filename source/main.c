#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <signal.h>

#include "limits.h"
#include "events.h"
#include "filter.h"
#include "monitor.h"
#include "rules.h"
//EL PADRE ES EL PROCESO PRINCIPAL EL IF ES EL HIJO QUE SERA LANZADO CON UN ARCHIVO MALICIOSO

int main(int argc, char *argv[]){
    if (argc != 4){
        printf("ERROR: Numero de parametros incorrecto\n");
        exit (-1);
    }

    char politica[]=argv[1];
    char conf[]=argv[2];
    char nprograma[]=argv[3];

    int pid = fork();

    //errores pid
    if (pid<0){
        printf("ERROR: fallo al crear el hijo\n");
        exit (-1);
    }

    //hijo
    if (pid==0){

        //lanzador y bajada de permisos (chroot)
        int jaula = crood();
        if (jaula==1){
            exit (-1);
        }

        int cdir1 = cdir();
        int grupos = groups();
        if (cdir1==1 || grupos==1){
            exit (-1);
        }

        int gid1 = gid(65534);
        int uid1 = uid(65534);
        if (gid1==1 || uid1==1){
            exit (-1);
        }

        //ptrace para que el padre pueda vigilarle
        ptrace(PTRACE_TRACEME, 0, NULL, NULL);
        raise(SIGSTOP);


        // execlp("./" nprograma) ( de el hijo el programa sospechoso)

    }
    else{
        int status;
        pid_t terminado= wait(&status);

        //while (1){
        //      ptrace(PTRACE_SYSCALL, pid_hijo, NULL, 0);
        //      waitpid(pid_hijo, &status, 0);
        //  }
        int maquina= audit_detect_machine();
        while (waitpid(pid, &status, 0) != -1) {
            if (WIFEEXITED(status)){
                break;
            }
            if (WIFSTOPPED(status)){
                if (entrada){
                    struct user_regs_struct regs;
                    ptrace(PTRACE_GETREGS, pid, NULL, &regs);//guardo los registros en regs
                    imprimir_syscall(regs, maquina);
                }

            }
        }

        //llamar funcion con este maquina() y los registros



        //OBLIGATORIO: SI EL PROCESO "MALICIOSO HIJO" SE EJECUTA CORRECTAMENTE QUE ACABE EN 0

        //MIENTRAS EL HIJO NO TERMINA PADRE VIIGILA HIJO HASTA QUE TRMINE

        if (terminado <0){
            perror ("WAIT FALLO: \n");
        }
    }


}

