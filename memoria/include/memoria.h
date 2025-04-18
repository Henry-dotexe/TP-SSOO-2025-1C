#ifndef MEMORIA_H_
#define MEMORIA_H_

//#include "recepcion.h"
#include <stdint.h>
#include <string.h>
#include <pthread.h>
#include <commons/log.h>
#include <commons/config.h>
#include <commons/temporal.h>
#include "../../utils/include/init.h"
#include "../../utils/include/server.h"

typedef struct
{
    char *puerto_escucha;
    int tam_memoria;
    int tam_pagina;
    int entradas_por_tabla;
    int cantidad_niveles;
    int retardo_memoria;
    char* path_swapfile;
    int retardo_swap;
    char *log_level;
    char* dump_path;

} t_config_memoria;

void cargar_configuracion(char* path);
//int server_escuchar(char* server_name); //Funcion para recepcion

t_log* logger;
t_config* config;
t_config_memoria valores_memoria;

int fd_cpu;
int fd_kernel;
int fd_memoria;


#endif 

