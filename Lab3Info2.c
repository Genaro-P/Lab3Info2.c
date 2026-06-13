#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <string.h>

#define NHIJOS 2

void credito(const char* cred, int p1[])
{
    printf("Soy el hijo 1.\n");
    printf("Este es mi PID: %d\n", getpid());
    close(p1[0]);
    FILE* ptr = fopen(cred, "r");
    if(ptr == NULL)
    {
        printf("No se abrio un archivo correctamente, papa va a recibir 0 bytes del pipe y cerrara todo.");
        close(p1[1]);
        exit(EXIT_FAILURE);
    }
    char c;
    double valor;
    do
    {
        fscanf(ptr, "%lf", &valor);
        printf("%lf \n", valor);
        c = getc(ptr);
    }while(c != EOF);
    return;
}

void debito(const char* deb, int p2[])
{
    printf("Soy el hijo 2.\n");
    printf("Este es mi PID: %d\n", getpid());
    close(p2[0]);
    FILE* ptr = fopen(deb, "r");
    if(ptr == NULL)
    {
        printf("No se abrio un archivo correctamente, papa va a recibir 0 bytes del pipe y cerrara todo.");
        close(p2[1]);
        exit(EXIT_FAILURE);
    }
    char c;
    double valor;
    do
    {
        fscanf(ptr, "%lf", &valor);
        printf("%lf \n", valor);
        c = getc(ptr);
    }while(c != EOF);
    return;
}

void main()

{
    /*Arreglo con los pids de cada hijo*/
    pid_t pidHijo[NHIJOS];
    const char* cred = "credito.txt";
    const char* deb = "debito.txt";
    /*Tuve que hacer 3 pipes, 2 de ellos para comunicar los valores agregados y restados, y el otro es para decirle a cada hijo cual proceso debe hacer*/
    /*No tengo formar de filtrar lo que hace cada hijo correctamente, ya que los dos vienen del mismo padre*/
    /*Si me manejo con if() nada mas no hay como evitar que el hijo 2 lea el codigo del hijo 1, asique usamos un pipe*/
    int pipeH[2];
    pipe(pipeH);
    int p1[2];
    pipe(p1);
    int p2[2];
    pipe(p2);
    for(int i=0; i < NHIJOS; i++)
    {
        pidHijo[i] = fork();
        sleep(1);
        if((pidHijo[0] == -1)||(pidHijo[1] == -1))
        {
            printf("Uno de los hijos no se genero correctamente");
            exit(EXIT_FAILURE);
        }
        if(pidHijo[i] == 0)
        {
            close(pipeH[1]);
            char idHijo[10];
            read(pipeH[0], idHijo, sizeof(idHijo));
            if(strcmp(idHijo, "credito") == 0)
            {
                /*Codigo leido por el hijo 1, encargado de agregar el credito*/
                credito(cred, p1);
            }
            if(strcmp(idHijo, "debito") == 0)
            {
                /*Codigo leido por el hijo 2, encargado de agregar el debito*/
                debito(deb, p2);
            }
            break;
        }
    }

    if((pidHijo[0] > 0) && (pidHijo[1]>0))
    {
        /*Codigo leido solo por el padre*/
        close(pipeH[0]);
        close(p1[1]);
        close(p2[1]);
        /*Con "iden", el papa le dice a cada hijo que deben hacer*/
        /*Para mandar estos mensajes me maneje usando sleep() para que el papa no haga nada extra hasta que un hijo lea y haga lo suyo, capaz que
        *tambien haya que usar un mutex aca*/
        char* iden = "credito";
        write(pipeH[1], iden, strlen(iden)+1);
        sleep(1);
        iden = "debito";
        write(pipeH[1], iden, strlen(iden)+1);
        sleep(1);

        printf("Soy el PADRE\n");
        printf("Este es mi PID: %d\n", getpid());
        sleep(2);
    }

    return;
}

