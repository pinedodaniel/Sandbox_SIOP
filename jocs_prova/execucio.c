#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>
#include <stdlib.h>

int main(){
	pid_t pid = fork();
	int status;
	
	if (pid < 0){
		perror("Procès fill no executat");
		exit(-1);
	}
	else if (pid == 0){
		//Fill
		pid_t pid_nieto = fork();
		if (pid_nieto < 0){
			perror("Procès fill no executat");
			exit(-1);
		}
		else if (pid_nieto == 0){
			execlp("gcc", "gcc", "execucio_prog2.c", "-o", "execucio_prog2", (char *)NULL);
			perror("Error en execlp");
			return 1;
			
		}
		else{
			waitpid(pid_nieto, &status, 0);
			
			if (WIFEXITED(status) && WEXITSTATUS(status) == 0){
				execlp("./execucio_prog2", "execucio_prog2", (char *)NULL);
				perror("Error en execlp");
				return 1;
			}
			else{
				printf("Error de compilació\n");
				return 1;
			}
		}
		
		
		
	}
	else{
		printf ("Ara dormire una estoneta\n");
		waitpid(pid, &status, 0);
		sleep(1);
		
		printf("El meu pid és: %d\n", getpid());
		
		
	}
	
	return 0;
}
