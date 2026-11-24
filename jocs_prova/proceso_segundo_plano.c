#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>
#include <stdlib.h>
#include <fcntl.h>

/*  */
int main(){
	pid_t pid = fork();
	
	if (pid < 0){
		perror("Procès fill no executat");
		exit(-1);
	}
	else if (pid == 0){
		//Comportament fill
		int pid_fill = getpid();
		int pid_pare = getppid();
		
		FILE *fitxer =  fopen("macarrones_con_queso.txt", "w");
		if (fitxer == NULL){
			perror("Error al obrir el fitxer");
			return 1;
		}
		fprintf(fitxer, "%s", "Recepta per a macarrons amb formatge: \n");
		
		fclose(fitxer);
		
	}
	else{
		//Comportament pare
		int pid_propi = getpid();
		
		sleep(2);
		printf("Soc el pare i el meu pid és: %d\ncat m	", pid_propi);
		
	}
	return 0;
}
