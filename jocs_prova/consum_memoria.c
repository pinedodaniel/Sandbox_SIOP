#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>

int main(){
	size_t mida = 64ULL*1024*1024;
	char *memoria;
	
	while (1){
		//Malloc es una funcio que reserva dinamicament una quantitat de memòria
		memoria = malloc(mida);
		
		if (memoria == NULL){
			perror("Error al reservar a la memòria");
			exit(-1);
		}
		memset(memoria, 1, mida);
	}
	
	//Omplir a cada espai resrevat de mida bytes
	free(memoria);
}
