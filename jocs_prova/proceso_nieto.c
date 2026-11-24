#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>
#include <stdlib.h>

/* Creem un procés fill, aquest ha d'imprimir el pid del seu pare i el propi i després el pare espera pel fill
 * i imprimeix el seu pid. No hi ha res maligne.  */
int main(){
	pid_t pid = fork();
	
	if (pid < 0){
		perror("Procès fill no executat");
		exit(-1);
	}
	else if (pid == 0){
		//Comportament fill
		pid_t pid_net = fork();
		if (pid_net < 0){
			perror("Procès fill no executat");
			exit(-1);
		}
		else if (pid_net == 0){
			printf ("Soc el net: %d\n", getpid());
		}
		else{
			int status;
			waitpid(pid_net, &status, 0);
			int pid_fill = getpid();
			int pid_pare = getppid();
			
			printf("Soc el fill i el meu pid és: %d, i el pid del meu pare és: %d\n", pid_fill, pid_pare);
		}
		
	}
	else{
		//Comportament pare
		int pid_propi = getpid();
		int status;
		waitpid(pid, &status, 0);
		sleep(2);
		printf("Soc el pare i el meu pid és: %d\n", pid_propi);
		
	}
	return 0;
}
