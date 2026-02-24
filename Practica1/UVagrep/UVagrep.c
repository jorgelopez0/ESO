#include <stdio.h>
#include <string.h>
#include <stdlib.h>

int main(int argc, char *argv[]) {
    char *buffer = NULL;
    char linea[256];
    char *b = argv[1];
    FILE *fp;
    size_t tam = 0;

    if (argc < 2) {
        printf("UVagrep: searchterm [file ...]\n");
        exit(1);
    }

    if (argc == 2){   // Entrada estándar
	while(fgets(linea,sizeof(linea),stdin)){
		if(strstr(linea, b)){
		    printf("%s",linea);
		}
	}
	exit(0);  // Punto de salida
    }

    // argc == 3, 4, ...
    for (int i = 2; i < argc; i++) {
	fp = fopen(argv[i], "r");
        if (fp == NULL) {
            printf("UVagrep: cannot open file\n");
	    exit(1);
        }


        // Leer archivo linea por linea
	buffer=NULL;
	tam=0;
        while (getline(&buffer,&tam, fp)!= -1) {
            if (strstr(buffer, b)) {// ver si el substring esta en la linea
                printf("%s", buffer);
            }
	    free(buffer);
	    tam = 0;
	    buffer = NULL;
	}
        fclose(fp);
    }  // Siguiente fichero
    return(0);
}
