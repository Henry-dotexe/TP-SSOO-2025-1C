#ifndef KERNEL_H_
#define KERNEL_H_

#include "../../utils/include/init.h"
#include "../../utils/include/cliente.h"
#include "../../utils/include/server.h"
#include <stdbool.h>
#include <commons/collections/queue.h>
#include <commons/collections/list.h>
#include "planificadores.h"
#include "recepcion.h"

void cargar_configuracion(char* path);
//void ejecutar_hilo(int pid, int tid); //??
//void inicializar_semaforos();


typedef struct
{
    char* ip_memoria;
    char* puerto_memoria;
    char* puerto_escucha_dispatch;
    char* puerto_escucha_interrupt;
    char* puerto_escucha_io;
    char* algoritmo_corto_plazo;
    char* algoritmo_largo_plazo;
    float alfa;
    int tiempo_suspension;
    char* log_level;
    

} t_config_kernel;

extern t_log* logger;
extern t_config* config;
extern t_config_kernel valores_kernel;
extern int fd_client_cpu_dispatch;
extern int fd_client_cpu_interrupt;
extern int fd_server_cpu_dispatch;
extern int fd_server_cpu_interrupt;
extern int fd_memoria;
extern int fd_client_io;
extern int fd_server_io;

#endif /* KERNEL_H_ */