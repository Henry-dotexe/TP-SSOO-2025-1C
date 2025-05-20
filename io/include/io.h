#ifndef IO_H_
#define IO_H_

#include "../../utils/include/init.h"
#include "../../utils/include/cliente.h"
#include <pthread.h>


//Estructura para archivo config
typedef struct {
    char* ip_kernel;
    char* puerto_kernel;
    char* log_level;
    
} t_config_io;

typedef struct{
    int pid; //PCB del proceso que solicito IO
    int tiempo_io; //en milisegundos
}t_peticion_io;

void atender_peticiones_kernel();

extern t_log* logger;
extern t_config* config;
extern t_config_io valores_io;
extern int fd_kernel;


#endif