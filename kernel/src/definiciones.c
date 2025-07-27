#include "../include/kernel.h"

t_log* logger = NULL;
t_config* config = NULL;
t_config_kernel valores_kernel;
t_list* lista_cpu_activas = NULL;
t_list* lista_io_activas = NULL;
t_list* lista_PCB = NULL;
t_list* lista_procesos_ejecutando = NULL; 
t_list* cola_NEW = NULL; 
t_list* cola_READY = NULL; 
t_list* cola_EXIT = NULL; 
t_list* cola_BLOCKED = NULL; 
t_list* cola_SUSPENDED_BLOCKED = NULL;
t_list* cola_SUSPENDED_READY = NULL;
int nro_procesos = 0;
bool respuesta_memoria_disponible = true;
int fd_server_cpu_dispatch = -1;
int fd_server_cpu_interrupt = -1;
int fd_client_cpu_dispatch = -1;
int fd_client_cpu_interrupt = -1;
int fd_memoria = -1;
int fd_client_io = -1;
int fd_server_io = -1;

//Semaforos binarios
sem_t sem_proceso_en_NEW; 
sem_t sem_proceso_en_READY; 
sem_t sem_proceso_terminado; 
sem_t sem_memoria_liberada; 
sem_t sem_proceso_finalizado_en_memoria; 
sem_t sem_cpu_libre;

//Semaforos mutex

pthread_mutex_t mutex_proceso_terminado = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_lista_PCB = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_cola_NEW = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_cola_READY = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_cola_BLOCKED = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_cola_SUSPENDED_BLOCKED = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_cola_SUSPENDED_READY = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_lista_cpu_activas = PTHREAD_MUTEX_INITIALIZER; //Mutex para proteger el acceso a la lista de CPU activas
pthread_mutex_t mutex_lista_io_activas = PTHREAD_MUTEX_INITIALIZER; //Mutex para proteger el acceso a la lista de IO activas