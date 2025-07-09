#ifndef MEMORIA_H_
#define MEMORIA_H_

//#include "recepcion.h"
#include <stdlib.h>     //MISMO QUE ABAJO
#include <stdio.h>  //TODO: Ver si esto tiene que mantenerse cuando cambiemos filepath
#include <stdint.h>
#include <string.h>
#include <pthread.h>
#include <commons/bitarray.h>
#include <commons/config.h>
#include <commons/log.h>
#include <commons/temporal.h>
#include "../../utils/include/init.h"
#include "../../utils/include/server.h"

typedef struct
{
    char* puerto_escucha;
    char* puerto_escucha_cpu; 
    int   tam_memoria;
    int   tam_pagina;
    int   entradas_por_tabla;
    int   cantidad_niveles;
    int   retardo_memoria;
    char* path_swapfile;
    int   retardo_swap;
    char* log_level;
    char* dump_path;

} t_config_memoria;

typedef struct
{
    void **entradas;
    int cantidad_entradas;
    int nivel;
} tabla_paginas; // hay que incorporar un bit de uso y/o modificado a cada pagina?

typedef struct
{
    int accesos_a_tabla;
    int instrucciones_solicitadas;
    int bajadas_a_swap;
    int subidas_a_memoria;
    int lecturas_de_memoria;
    int escrituras_de_memoria;
} metricas;
//Estructuras para administracion de CPUs
/*
typedef enum {
    CPU_LIBRE,
    CPU_OCUPADA
} estado_cpu_t;

typedef struct {
    int          id_cpu;
    int          socket;
    estado_cpu_t estado;        //Estado de la CPU
    bool         registrada;    //Indica si la CPU ya se registro correctamente en el kernel
    pthread_t    hilo_atencion; //Referencia al hilo que atiende el la recepcion de la instancia CPU (Dispatch)
} cpu_conexion_t;
*/

typedef struct {
    int id_cpu;
    int socket;
    bool activo;
    pthread_t hilo;
    pthread_mutex_t mutex;
} cpu_conexion_t;

void cargar_configuracion(char* path);
//int server_escuchar(char* server_name); //Funcion para recepcion
void crear_hilo_escucha_cpu();
void *aceptar_cpu(void* _);
cpu_conexion_t* buscar_o_crear_cpu(int id_cpu); //Busca una CPU en la lista de CPU activas. Si no existe, la crea. Retorna la CPU encontrada o creada.

t_log* logger;
t_config* config;
t_config_memoria valores_memoria;

t_list* lista_cpu_activas = NULL;

//int fd_cpu;
int fd_kernel;
int fd_memoria;
int fd_server_cpu;
int fd_client_cpu;

#endif 

