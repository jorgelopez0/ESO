#include <stdio.h>
#include <stdlib.h>

int main (int argc, char *argv[]){
	FILE *fp;
	char act,pre;
	int cont;

	if (argc < 2) {
		printf("UVazip: file1 [file2...]\n");
		exit(1);
	}

	// Escribir en la salida estandar
	for(int i = 1; i < argc; i++){
		fp = fopen (argv[i], "r");
		if (fp == NULL){
			printf("UVazip : cannot open file\n");
			exit(1);
		}

		//
		pre = '\0'; cont = 1;
		while((act = fgetc(fp)) != EOF){
			if(act == pre){
				cont++;
			}else{
				fwrite(&cont, sizeof(int), 1, stdout);
				fwrite(&pre, sizeof(char), 1, stdout);
				pre = act;
				cont = 1;
			}
		}
			
       		fclose(fp);
	}
	//Escribir el ultimo caracter
	if (cont > 0){
		fwrite(&cont,sizeof(int),1, stdout);
		fwrite(&pre,sizeof(int),1, stdout);
	}
	return 0;
}

