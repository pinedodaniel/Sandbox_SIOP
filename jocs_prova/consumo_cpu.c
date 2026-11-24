#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>
#include <stdlib.h>
#include <time.h>

/*  */
int main(){
	printf("El meu pid és: %d\n", getpid());
	
	time_t inicio = time(NULL);
	
	//Això serveix per a que el compilador no elimini la operació es vegi 
	//forçada a fer-la
	volatile unsigned long contador = 0;

	while (difftime(time(NULL), inicio) < 10){
		for (int i = 0; i < 1000000; i++) {
			contador++;
		}
	}
	
	printf("He tardat %.2f segons\n", difftime(time(NULL), inicio));
	
	return 0;
}
