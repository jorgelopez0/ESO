#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>

#define MAX_ARGS 64

void redirecciona(char **args, char *fs){
	FILE *file = fopen(fs, "w");
	if (file == NULL){
		fprintf(stderr, "An error has occurred\n");
	}
	//fileno devuelve el descriptor del archivo
	int fout = fileno(file);
	if(fout == -1){
		fprintf(stderr, "An error has occurred");
		fclose(file);
	}
	//Redirige stdout y stderr
	dup2(fout,1);
	dup2(fout,2);

	fclose(file);
}

char *eliminar_espacios(char *str){
	while(*str == ' ' || *str == '\t'){
		str++;//Avanzar hasta el primer caracter que no sea un espacio
	}
	return str;
}

int main(int argc, char *argv[]){
	FILE* fd = NULL;
	size_t tam = 0;
	char *buffer = NULL, *entrada;
	char *token;
	int i, error_redireccion = 0;
	char *args[MAX_ARGS];
	char error_message[30] = "An error has occurred\n";
	char *fs;

	//Modo interactivo o batch
	if (argc ==  1){ //Modo interactivo
		fd = stdin;
	} else if (argc == 2){ //Modo batch
		fd = fopen(argv[1],"r");
		if (fd == NULL){
			fprintf(stderr,"%s", error_message);
			exit(1);
		}
	} else {
		fprintf(stderr,"%s", error_message);
		exit(1);
	}
	do {  //Bucle principal
		if (argc == 1){
			printf("UVash> "); //Prompt modo interactivo
		}
	
		//Leer linea de entrada
		if (getline(&buffer, &tam, fd) == -1) {
			exit(0);
		}
		
		//Eliminar salto de linea
		buffer[strcspn(buffer,"\n")] = '\0';
		
		//Eliminar espacios si es necesario
		entrada = eliminar_espacios(buffer);

		//Si la entrada esta vacia se reinicia el bucle
		if(entrada[0] == '\0'){
			continue;
		}

		//Dividir linea en tokens
		i = 0;
		token = strtok(entrada," ");	
		while (token != NULL && i < MAX_ARGS - 1){
			args[i++] = token;
			token = strtok(NULL, " ");
		}
		args[i] = NULL; //Terminar lista de argumentos con NULL

		//Comprobar si es un comando interno
		if (strcmp(args[0], "cd") == 0){
			if(args[1] == NULL || args[2] != NULL){ //0 o >1 argumentos es un error
				fprintf(stderr,"%s", error_message);
			}else{
				if(chdir(args[1]) != 0){
					fprintf(stderr,"%s", error_message);
				}
			}
		} else if (strcmp(args[0], "exit") == 0){
			if(args[1] != NULL){
				fprintf(stderr,"%s", error_message);
			}else{
				exit(0);
			}
		}else if (i > 0){
			//Verificar si hay redireccion
			fs = NULL;
                 	for(int j = 0; args[j] != NULL; j++){
                        	if (strcmp(args[j], ">") == 0){
					fs = args[j+1];
					if(j==0||args[j-1]==NULL||fs==NULL||args[j+2]!=NULL){
						fprintf(stderr,"%s",error_message);
						error_redireccion = 1; //Marcar error de redireccion
						break;
                         		}
					args[j] = NULL; //Eliminar ">" de los argumentos
					break;
                 		}	
			}

			//Si hay un error de redireccion no ejecutar el comando
			if (error_redireccion){
				continue; //Volver al inicio del bucle
			}

			//Ejecutar comandos externos
			pid_t pid = fork();
			if(pid < 0){
				fprintf(stderr,"%s",error_message);
			}else if (pid == 0){
				if (fs != NULL){
					redirecciona(args, fs);	
				}
				//Proceso hijo: ejecutar el comando
				execvp(args[0], args);
				fprintf(stderr,"%s", error_message);
				exit(1);
			} else if (pid > 0){
				//Proceso padre: esperar a que el hijo  termine
				wait(NULL);
			}
		}

	} while (argc == 1 ||  !feof(fd)); //Continuar modo interactivo o final del fichero

	//Liberar memoria y cerrar el fichero
	free(buffer);
     	if (argc == 2){
		fclose(fd);
	}	
       
	return 0;
}
