#include "../include/kernel.h"

t_log* logger = NULL;
t_config* config = NULL;
t_config_kernel valores_kernel;
t_list* lista_cpu_activas = NULL;
int fd_client_cpu_dispatch = -1;
int fd_client_cpu_interrupt = -1;
int fd_server_cpu_dispatch = -1;
int fd_server_cpu_interrupt = -1;
int fd_memoria = -1;
int fd_client_io = -1;
int fd_server_io = -1;
int nro_procesos = 0;
bool respuesta_memoria_disponible;