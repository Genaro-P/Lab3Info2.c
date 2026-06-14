//Laboratorio 3 de informatica 2
//creado por:
//Perez Genaro
//Giuliano Alonso
//
//Url del repositorio de GitHub: https://github.com/Genaro-P/Lab3Info2.c
//
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <string.h>
#include <semaphore.h>      /* sem_open(), sem_destroy(), sem_wait().. */
#include <sys/mman.h>
#include <sys/wait.h>       /* key_t, sem_t, pid_t      */

#define NHIJOS 2

double *saldo; //definimos saldo como variable global para que no sea necesario pasarlo como puntero
			  //y la variable es un puntero para que sea mas simple asignarla con mmap

sem_t * sem;  //definimos la variable del semaforo como global para que sea accesible a las funciones de los hijos

void credito(const char* cred, int p1[])
{
    printf("Soy el hijo 1.\n");
    printf("Este es mi PID: %d\n", getpid());
    close(p1[0]);
    FILE* ptr = fopen(cred, "r");
    if(ptr == NULL)
    {
        printf("No se abrio un archivo correctamente, papa va a recibir 0 bytes del pipe y cerrara todo.\n");
        close(p1[1]);
        exit(EXIT_FAILURE);
    }
    double valor;
    while(fscanf(ptr, "%lf", &valor) == 1){
        sem_wait(sem);
        //printf("%lf \n", valor); //depuracion
        *saldo += valor;
        sem_post(sem);
        write(p1[1], &valor, sizeof(valor));
    }
    fclose(ptr);
    close(p1[1]);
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
        printf("No se abrio un archivo correctamente, papa va a recibir 0 bytes del pipe y cerrara todo.\n");
        close(p2[1]);
        exit(EXIT_FAILURE);
    }
    double valor;
    while(fscanf(ptr, "%lf", &valor) == 1){
        sem_wait(sem);
        //printf("%lf \n", valor); //depuracion
        *saldo -= valor;
        sem_post(sem);
        write(p2[1], &valor, sizeof(valor));
    }
    fclose(ptr);
    close(p2[1]);
    return;
}

void main()

{
    /*Arreglo con los pids de cada hijo*/
    pid_t pidHijo[NHIJOS];
    const char* cred = "credito.txt";
    const char* deb = "debito.txt";
    // Define un área de memoria compartida, en la que se encuentra el semáforo protegida contra lectura/escritura y solo visible por el proceso y sus hijos o hilos
	sem = mmap(NULL, sizeof(*sem), PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
	// mmap no devuelve NULL cuando falla, devuelve la constante MAP_FAILED
    if (sem == MAP_FAILED) {
        printf("Error en mmap para el semaforo\n");
        exit(EXIT_FAILURE);
    }
	// Intenta inicializar el semáforo:
	// sem: puntero al espacio de memoria reservada con mmap
	// 1: (pshared) 1=procesos; 0=hilos
	// 1: valor inicial
	if (sem_init(sem, 1, 1) == -1) {
        printf("Error en sem_init \n");
        munmap(sem, sizeof(*sem));	// Se libera la memoria reservada por mmap()
        exit(EXIT_FAILURE);
    }
    
    saldo = mmap(NULL, sizeof (*saldo), PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    //en mmap el primer parametro en NULL le indica al sistema que elija la direccion de memoria (podriamos crear a saldo como un double y poner &saldo en ese parametro)
    //el segundo parametro indica el tamaño del area de memoria compartida
	//los flags MAP_SHARED y MAP_ANONYMOUS son para que la variable sea compartida pero solo pueda ser vista por procesos hijos o hilos ademas del proceso padre
	if (saldo == MAP_FAILED){
		munmap(saldo, sizeof(*saldo));
		printf("Error en mmap para variable saldo \n");
		exit(EXIT_FAILURE);
	}
	*saldo=0;
	//creacion de los pipes para el hijo 1 y el hijo 2
    int p1[2];
    int p2[2];
    
    if (pipe(p1) == -1){
		perror("error al crear el pipe del hijo 1\n");
		exit(1);
	}
    if (pipe(p2) == -1){
		perror("error al crear el pipe del hijo 2\n");
		exit(2);
	}
	
    for(int i=0; i < NHIJOS; i++)
    {
        pidHijo[i] = fork();
        if(pidHijo[i] == -1)
        {
            printf("el hijo %d no se genero correctamente\n", i);
            exit(EXIT_FAILURE);
        }
        if(pidHijo[i] == 0)
        {
			sleep(1+i); //el tiempo de espera es distinto en cada hijo para que no se mezclen las salidas de printf()
            if(i) //este if indica que el primer hijo creado con fork hace el debito y el otro haga el credito, inicialmente la condicion es falsa (por eso hijo 1 esta dentro del else)
            {
                /*Codigo leido por el hijo 2, encargado de agregar el debito*/
                debito(deb, p2);
                exit(EXIT_SUCCESS);
            } else {
                /*Codigo leido por el hijo 1, encargado de agregar el credito*/
                credito(cred, p1);
                exit(EXIT_SUCCESS);
            }
			break;
        }
    }

    if((pidHijo[0] > 0) && (pidHijo[1]>0))
    {
        /*Codigo leido solo por el padre*/
        double valor=0;  //variable a leer desde los pipes
        int estado=1;   //variable que le indicara al padre cuando se cierren los pipes de sus hijos
        close(p1[1]);
        close(p2[1]);
        printf("Soy el PADRE\n");
        printf("Este es mi PID: %d\n", getpid());
        
        while(estado){
			estado = read(p1[0], &valor, sizeof(valor));
			if(valor != 0) printf("credito: %lf\n", valor);
			valor=0;
			estado = read(p2[0], &valor, sizeof(valor)) || estado; //solo cambia a 0 si los 2 pipes estan cerrados para evitar terminar las lecturas antes
			if(valor != 0) printf("debito: %lf\n", valor);
			valor=0;
		}
        printf("\n saldo final: %lf \n", *saldo);
    }
    return;
}

