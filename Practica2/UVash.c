#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>

#define MAX_ARGS 100
#define ERROR_MESSAGE "An error has occurred\n"
#define MAXG 5

int num_comandos_historial = 0;
char *comandos[MAXG];

void agregar_al_historial(char *comando) {
    if (num_comandos_historial < MAXG) {
        comandos[num_comandos_historial++] = strdup(comando);
    }
}

void redirecciona(char **args, char *fs){
	FILE *file = fopen(fs, "w");
	if (file == NULL){
		fprintf(stderr,"%s", ERROR_MESSAGE);
	}
	//fileno devuelve el descriptor del archivo
	int fout = fileno(file);
	if(fout == -1){
		fprintf(stderr,"%s", ERROR_MESSAGE);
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

void ejecutar_comando_simple(char *entrada){
        char *args[MAX_ARGS];
        char *token;
        char *fs;
        int i = 0;
        //Dividir linea en tokens
                 token = strtok(entrada," ");
                 while (token != NULL && i < MAX_ARGS - 1){
                         args[i++] = token;
                         token = strtok(NULL, " ");
                 }
                 args[i] = NULL; //Terminar lista de argumentos con NULL
		for(int k = 0; args[k] != NULL; k++){
		 agregar_al_historial(args[k]);
		}

        //Comprobar si es un comando interno y built-ins adicionales ejercicio II
                 if (strcmp(args[0], "cd") == 0){
                         if(args[1] == NULL || args[2] != NULL){ //0 o >1 argumentos es un error
                                fprintf(stderr,"%s", ERROR_MESSAGE);
                         }else{
                                 if(chdir(args[1]) != 0){
                                        fprintf(stderr,"%s", ERROR_MESSAGE);
                                 }
                         }
                 } else if (strcmp(args[0], "exit") == 0){
                         if(args[1] != NULL){
                                fprintf(stderr,"%s", ERROR_MESSAGE);
                         }else{
                                 exit(0);
                         }
		//Comando LG Ejercicio II
		 } else if (strcmp(args[0], "LG") == 0){
			for (int i = 0; i < num_comandos_historial; i++) {
        			printf("%d: %s\n", i , comandos[i]);
    			}
		//Comando RUNG 
		} else if (strcmp(args[0], "RUNG") == 0){
			//int puntero = args[1];
			//ejecutar_comando_simple(comandos[puntero]);
                 }else if (i > 0){
                         //Verificar si hay redireccion
                         fs = NULL;
                         for(int j = 0; args[j] != NULL; j++){
                                 if (strcmp(args[j], ">") == 0){
                                         fs = args[j+1];
                                         if(j==0||args[j-1]==NULL||fs==NULL||args[j+2]!=NULL){
                                                fprintf(stderr,"%s", ERROR_MESSAGE);
                                                return;
                                         }
                                         args[j] = NULL; //Eliminar ">" de los argumentos
                                 }
                         }

                         //Ejecutar comandos externos
                         pid_t pid = fork();
                         if(pid < 0){
                                fprintf(stderr,"%s", ERROR_MESSAGE);
                         }else if (pid == 0){
                                 if (fs != NULL){
                                         redirecciona(args, fs);
                                 }

                                 //Proceso hijo: ejecutar el comando
                                 execvp(args[0], args);
                                fprintf(stderr,"%s", ERROR_MESSAGE);
                                 exit(1);
                         } else if (pid > 0){
                                 //Proceso padre: esperar a que el hijo  termine
                                 wait(NULL);
                         }
                 }
}


void ejecutar_comandos_paralelos(char *entrada){
	char *comandos[MAX_ARGS];
	int num_comandos = 0;
	
	//Separo los comandos por '&'
	char *token = strtok(entrada, "&");
	while (token != NULL){
		
		//Elimino espacios en blanco dentro del token
		 while (*token == ' ' || *token == '\t' || *token == '\n') token++;

		  if (*token == '\0') { // Si encontramos "& &" sin comando entre ellos, error
        		fprintf(stderr, "%s", ERROR_MESSAGE);
		        exit(0);
	        }

		comandos[num_comandos++] = token;
		token = strtok(NULL, "&");
	}

	pid_t pids[num_comandos];

	// Creo un proceso para cada comando
	for (int i = 0; i < num_comandos; i++) {

        	pids[i] = fork();

	        if (pids[i] == 0) { // Proceso hijo
	        	ejecutar_comando_simple(comandos[i]); 
  			exit(0);  // Para que no siga ejecutandose el proceso hijo
	        } else if (pids[i] < 0) {
        		fprintf(stderr, "%s", ERROR_MESSAGE);
		        exit(1);
	        }
	}

	// NO espero a que cada proceso termine aquí, dejo que los procesos
	// en paralelo terminen por sí mismos sin bloquear al proceso principal.

	// Espero a que todos los procesos terminen al final del proceso principal
	for (int i = 0; i < num_comandos; i++) {
        	waitpid(pids[i], NULL, 0);
	}
}



int main(int argc, char *argv[]){
	size_t tam = 0;
	char *buffer = NULL, *entrada;

	FILE *fd = stdin; //Por defecto leerá entrada por teclado
	
	//En caso de ser mas de dos argumentos será un error
	if (argc > 2){
		fprintf(stderr,"%s", ERROR_MESSAGE);
		exit(1);
	//En caso de ser exactamente dos argumentos, se lee el archivo de entrada
	} else if (argc == 2){ //Modo batch
		fd = fopen(argv[1],"r");
		if (fd == NULL){
			fprintf(stderr,"%s", ERROR_MESSAGE);
		exit(1);
			exit(1);
		}
	}

	do {  //Bucle principal
		if (argc == 1){
			printf("UVash> "); //Prompt modo interactivo
		}
	
		//Leer linea de entrada
		if (getline(&buffer, &tam, fd) == -1) {
			exit(0);
		}
		
		buffer[strcspn(buffer,"\n")] = '\0'; //Eliminar salto de linea
		
		entrada = eliminar_espacios(buffer); //Eliminar espacios si es necesario

		if(entrada[0] == '\0'){	//Si la entrada esta vacia se reinicia el bucle
			continue;
		}
			
		//Ejecutar comandos
		if (*entrada == '&'){ //Si la linea solo tiene '&', provoca error
			fprintf(stderr, "%s", ERROR_MESSAGE);	
		} else if(strchr(entrada,'&') != NULL){
			ejecutar_comandos_paralelos(entrada);
		}else {
			ejecutar_comando_simple(entrada);
		}
		       	
	} while (argc == 1 ||  !feof(fd)); //Continuar modo interactivo o final del fichero
	
	//Liberar memoria y cerrar el fichero
	free(buffer);
     	if (argc == 2){
		fclose(fd);
	}	
       
	return 0;
}
