#include <stdio.h>
#include <unistd.h>

int main(){
	FILE *fitxer = fopen("normal.c", "r");
	
	if (fitxer == NULL){
		perror("Error en obrir el fitxer original");
		return 1;
	}
	FILE *copia_normal = fopen("copia_normal", "w");
	
	if (copia_normal == NULL) {
		perror("Error en crear la còpia");
		fclose(fitxer);
		return 1;
	}
	
	int c;
	while ((c = fgetc(fitxer)) != EOF){
		fputc(c, copia_normal);
	}
	
	fclose(fitxer);
	fclose(copia_normal);
	return 0;
}
