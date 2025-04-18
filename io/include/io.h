#ifndef IO_H_
#define IO_H_

#include "../../utils/include/init.h"
#include "../../utils/include/cliente.h"

//Estructura para archivo config
typedef struct {
    char* ip_kernel;
    char* puerto_kernel;
    char* log_level;
    
} t_config_io;

t_log* logger;
t_config* config;
t_config_io valores_io;

int fd_kernel;


#endif