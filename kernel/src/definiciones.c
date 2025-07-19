#include "../include/kernel.h"

t_log* logger = NULL;
t_config* config = NULL;
t_config_kernel valores_kernel;
t_list* lista_cpu_activas = NULL;
int fd_server_cpu_dispatch = -1;
int fd_server_cpu_interrupt = -1;
int fd_memoria = -1;
int fd_server_io = -1;
int nro_procesos = 0;

//Semaforos mutex

pthread_mutex_t mutex_proceso_ejecutando = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_proceso_a_ejecutar = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_proceso_terminado = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_lista_PCB = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_cola_NEW = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_cola_READY = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_cola_BLOCKED = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_cola_SUSPENDED_BLOCKED = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_cola_SUSPENDED_READY = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_lista_cpu_activas = PTHREAD_MUTEX_INITIALIZER; //Mutex para proteger el acceso a la lista de CPU activas
pthread_mutex_t mutex_lista_io_activas = PTHREAD_MUTEX_INITIALIZER; //Mutex para proteger el acceso a la lista de IO activas