#include <stdio.h>
#include <unistd.h>
/* Programa normal, no crea cap procès, es un programa normal per a que la
sandbox no detecti res */

int main(){
	printf("Aquest programa funciona...\n");
	sleep(3);
	return 0;
}
