#ifndef CPU_H_
#define CPU_H_

#include "../../utils/include/init.h"
#include "../../utils/include/cliente.h"
//#include "recepcion.h"
//#include "declaraciones.h""
void cargar_configuracion(char* path);

typedef struct  // archivo de configuracion del cpu
 {
    char*  ip_memoria;
    char* puerto_memoria;
    char* puerto_escucha_dispatch;
    char* puerto_escucha_interrupt;
    char* log_level;

} t_config_cpu;

t_log* logger;
t_config* config;
t_config_cpu valores_cpu;

int fd_kernel_dispatchCliente;
int fd_kernel_interruptCliente;
int fd_memoria;

#endif 