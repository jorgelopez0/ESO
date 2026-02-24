#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>

#define MAX_ARGS 100
#define ERROR_MESSAGE "An error has occurred\n"

void redirecciona(char **args, char *fs) {
    FILE *file = fopen(fs, "w");
    if (file == NULL) {
        fprintf(stderr, "%s", ERROR_MESSAGE);
        return;
    }
    int fout = fileno(file);
    if (fout == -1) {
        fprintf(stderr, "%s", ERROR_MESSAGE);
        fclose(file);
        return;
    }
    dup2(fout, 1);  // Redirigir stdout
    dup2(fout, 2);  // Redirigir stderr
    fclose(file);
}

char *eliminar_espacios(char *str) {
    while (*str == ' ' || *str == '\t') {
        str++;  // Avanzar hasta el primer caracter que no sea un espacio
    }
    return str;
}

void ejecutar_comando_simple(char *entrada) {
    char *args[MAX_ARGS];
    char *token;
    char *fs;
    int i = 0;

    // Dividir línea en tokens
    token = strtok(entrada, " ");
    while (token != NULL && i < MAX_ARGS - 1) {
        args[i++] = token;
        token = strtok(NULL, " ");
    }
    args[i] = NULL;  // Terminar lista de argumentos con NULL

    // Comprobar si es un comando interno
    if (strcmp(args[0], "cd") == 0) {
        if (args[1] == NULL || args[2] != NULL) {  // 0 o >1 argumentos es un error
            fprintf(stderr, "%s", ERROR_MESSAGE);
        } else {
            if (chdir(args[1]) != 0) {
                fprintf(stderr, "%s", ERROR_MESSAGE);
            }
        }
    } else if (strcmp(args[0], "exit") == 0) {
        if (args[1] != NULL) {
            fprintf(stderr, "%s", ERROR_MESSAGE);
        } else {
            exit(0);
        }
    } else if (i > 0) {
        // Verificar si hay redirección
        fs = NULL;
        for (int j = 0; args[j] != NULL; j++) {
            if (strcmp(args[j], ">") == 0) {
                fs = args[j + 1];
                if (j == 0 || args[j - 1] == NULL || fs == NULL || args[j + 2] != NULL) {
                    fprintf(stderr, "%s", ERROR_MESSAGE);
                    return;
                }
                args[j] = NULL;  // Eliminar ">" de los argumentos
            }
        }

        // Ejecutar comandos externos
        pid_t pid = fork();
        if (pid < 0) {
            fprintf(stderr, "%s", ERROR_MESSAGE);
        } else if (pid == 0) {
            if (fs != NULL) {
                redirecciona(args, fs);
            }
            // Proceso hijo: ejecutar el comando
            execvp(args[0], args);
            fprintf(stderr, "%s", ERROR_MESSAGE);
            exit(1);
        } else if (pid > 0) {
            // Proceso padre: esperar a que el hijo termine
            wait(NULL);
        }
    }
}

void ejecutar_tuberias(char *entrada) {
    char *comandos[MAX_ARGS];
    int num_comandos = 0;

    // Dividir la entrada en comandos separados por '|'
    char *token = strtok(entrada, "|");
    while (token != NULL && num_comandos < MAX_ARGS - 1) {
        comandos[num_comandos++] = eliminar_espacios(token);  // Eliminar espacios en blanco
        token = strtok(NULL, "|");
    }
    comandos[num_comandos] = NULL;  // Terminar la lista de comandos con NULL

    // Crear un pipe para cada tubería
    int pipes[num_comandos - 1][2];
    for (int i = 0; i < num_comandos - 1; i++) {
        if (pipe(pipes[i]) == -1) {
            fprintf(stderr, "%s", ERROR_MESSAGE);
            return;
        }
    }

    // Ejecutar cada comando en un proceso hijo
    for (int i = 0; i < num_comandos; i++) {
        pid_t pid = fork();
        if (pid < 0) {
            fprintf(stderr, "%s", ERROR_MESSAGE);
            return;
        } else if (pid == 0) {  // Proceso hijo
            // Redirigir la entrada del comando (excepto el primer comando)
            if (i > 0) {
                dup2(pipes[i - 1][0], 0);  // Conectar la salida del pipe anterior a stdin
                close(pipes[i - 1][1]);    // Cerrar el extremo de escritura del pipe anterior
            }

            // Redirigir la salida del comando (excepto el último comando)
            if (i < num_comandos - 1) {
                dup2(pipes[i][1], 1);  // Conectar la salida del comando al pipe actual
                close(pipes[i][0]);    // Cerrar el extremo de lectura del pipe actual
            }

            // Ejecutar el comando
            ejecutar_comando_simple(comandos[i]);
            exit(0);  // Terminar el proceso hijo después de ejecutar el comando
        }
    }

    // Cerrar todos los pipes en el proceso padre
    for (int i = 0; i < num_comandos - 1; i++) {
        close(pipes[i][0]);
        close(pipes[i][1]);
    }

    // Esperar a que todos los procesos hijos terminen
    for (int i = 0; i < num_comandos; i++) {
        wait(NULL);
    }
}

void ejecutar_comandos_paralelos(char *entrada) {
    char *comandos[MAX_ARGS];
    int num_comandos = 0;

    // Separar los comandos por '&'
    char *token = strtok(entrada, "&");
    while (token != NULL) {
        // Eliminar espacios en blanco dentro del token
        while (*token == ' ' || *token == '\t' || *token == '\n') token++;

        if (*token == '\0') {  // Si encontramos "& &" sin comando entre ellos, error
            fprintf(stderr, "%s", ERROR_MESSAGE);
            exit(0);
        }

        comandos[num_comandos++] = token;
        token = strtok(NULL, "&");
    }

    pid_t pids[num_comandos];

    // Crear un proceso para cada comando
    for (int i = 0; i < num_comandos; i++) {
        pids[i] = fork();

        if (pids[i] == 0) {  // Proceso hijo
            ejecutar_comando_simple(comandos[i]);
            exit(0);  // Para que no siga ejecutándose el proceso hijo
        } else if (pids[i] < 0) {
            fprintf(stderr, "%s", ERROR_MESSAGE);
            exit(1);
        }
    }

    // Esperar a que todos los procesos terminen al final del proceso principal
    for (int i = 0; i < num_comandos; i++) {
        waitpid(pids[i], NULL, 0);
    }
}

int main(int argc, char *argv[]) {
    size_t tam = 0;
    char *buffer = NULL, *entrada;

    FILE *fd = stdin;  // Por defecto leerá entrada por teclado

    // En caso de ser más de dos argumentos será un error
    if (argc > 2) {
        fprintf(stderr, "%s", ERROR_MESSAGE);
        exit(1);
    } else if (argc == 2) {  // Modo batch
        fd = fopen(argv[1], "r");
        if (fd == NULL) {
            fprintf(stderr, "%s", ERROR_MESSAGE);
            exit(1);
        }
    }

    do {  // Bucle principal
        if (argc == 1) {
            printf("UVash> ");  // Prompt modo interactivo
        }

        // Leer línea de entrada
        if (getline(&buffer, &tam, fd) == -1) {
            exit(0);
        }

        buffer[strcspn(buffer, "\n")] = '\0';  // Eliminar salto de línea

        entrada = eliminar_espacios(buffer);  // Eliminar espacios si es necesario

        if (entrada[0] == '\0') {  // Si la entrada está vacía se reinicia el bucle
            continue;
        }

        // Ejecutar comandos
        if (*entrada == '&') {  // Si la línea solo tiene '&', provoca error
            fprintf(stderr, "%s", ERROR_MESSAGE);
        } else if (strchr(entrada, '|') != NULL) {
            ejecutar_tuberias(entrada);  // Manejar tuberías
        } else if (strchr(entrada, '&') != NULL) {
            ejecutar_comandos_paralelos(entrada);
        } else {
            ejecutar_comando_simple(entrada);
        }

    } while (argc == 1 || !feof(fd));  // Continuar modo interactivo o final del fichero

    // Liberar memoria y cerrar el fichero
    free(buffer);
    if (argc == 2) {
        fclose(fd);
    }

    return 0;
}
