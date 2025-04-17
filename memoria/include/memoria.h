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

typedef struct //FIXME Corregir // archivo de configuracion de memoria
{
    char *puerto_escucha;
    char *ip_filesystem;
    char *puerto_filesystem;
    int tam_memoria;
    char *path_instrucciones;
    int retardo_respuesta;
    char *esquema;
    char *algoritmo_busqueda;
    char *particiones;
    char *log_level;

} t_config_memoria;

void cargar_configuracion(char* path);
int server_escuchar(char* server_name);

t_log* logger;
t_config* config;
t_config_memoria valores_memoria;

int fd_cpu;
int fd_kernel;
int fd_memoria;


#endif 

