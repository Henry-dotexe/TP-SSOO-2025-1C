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

typedef struct t_PCB{
    int pid; //Process ID
    int program_counter;
    int metricas_estado[7];
    float metricas_tiempo_por_estado[7];
    //Revisar si seran necesarios los siguientes:
    //t_list *lista_mutex;
    //char* nombre_archivo;
    //int tamanio_archivo;
}t_PCB;

typedef enum {
    CPU_LIBRE,
    CPU_OCUPADA
} estado_cpu_t;
typedef struct {
    int id_cpu;
    int socket_dispatch;
    int socket_interrupt;
    estado_cpu_t estado;
    pthread_t hilo_atencion;
} cpu_conexion_t;

//General
void cargar_configuracion(char* path);
void destruir_listas(); //Destruye todas las listas y libera memoria al final de la ejecucion

//Recepcion
static void atender_CPU(void* arg); //Contiene la logica para ejecutar syscalls mediante lo recibido del CPU.
void escuchar_peticiones_de_CPU(); //En proceso //Crea un hilo de atender_CPU
//void inicializar_semaforos(); //Para cuando se incluyan semaforos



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