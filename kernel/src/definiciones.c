#include "../include/kernel.h"

t_log* logger = NULL;
t_config* config = NULL;
t_config_kernel valores_kernel;
t_list* lista_cpu_activas = NULL;
int fd_client_cpu_dispatch;
int fd_client_cpu_interrupt;
int fd_server_cpu_dispatch;
int fd_server_cpu_interrupt;
int fd_memoria;
int fd_client_io;
int fd_server_io;