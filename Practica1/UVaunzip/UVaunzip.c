#include <stdio.h>
#include <stdlib.h>

int main (int argc, char *argv[]){
        FILE *fp;

        if (argc == 0){ // No hay fichero en la entrada
                printf("UVaunzip: file1 [file2...]"\n);
                exit(1);
        }

        // argc == 1, 2, ...
        for(int i = 1; i < argc; i++){
                fp = fopen (argv[i], "r");
                if (fp == NULL){
                        printf("UVaunzip : file1 [file2...]"\n);
                        exit(1);
                }
        }
}

