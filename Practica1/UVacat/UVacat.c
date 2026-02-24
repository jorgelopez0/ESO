#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[]){
	//Estructura for lee y muestra todos los ficheros en los argumentos
	for(int i = 1; i < argc; i++){
		//Fichero para leer, modo "r" (lectura)
		FILE *fp = fopen(argv[i],"r");
		char buffer[256];

		//Posibles errores de fopen()
		if (fp == NULL){
			printf("UVacat: no puedo abrir fichero\n");
			exit(1);
		}
	
		//Lo siguiente es leer el fichero y mostrar el contenido por salida estandar
		while(fgets(buffer, sizeof(buffer), fp)){
			printf("%s",buffer);
		}		
	
		fclose(fp);
	}	
}
