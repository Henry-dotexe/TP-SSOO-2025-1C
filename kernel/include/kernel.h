#ifndef KERNEL_H_
#define KERNEL_H_

#include "../../utils/include/init.h"
#include "../../utils/include/cliente.h"
#include "../../utils/include/server.h"
#include <stdbool.h>
#include <commons/collections/queue.h>
#include <commons/collections/list.h>
#include <commons/temporal.h>
#include "planificadores.h"
#include "declaraciones.h"

typedef struct cpu_conexion_t cpu_conexion_t; //Declaracion temprana para poder definir t_PCB
typedef struct{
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
    float estimacion_inicial;
} t_config_kernel;

typedef enum {
    NEW,
    READY,
    EXEC,
    BLOCKED,
    SUSPENDED_BLOCKED,
    SUSPENDED_READY,
    EXIT
} t_estado_proceso;
typedef struct t_PCB{
    int pid; //Process ID
    int program_counter;
    t_estado_proceso estado; //Estado del proceso
    int ME[7]; //Metricas de estado: 0-NEW, 1-READY, 2-EXEC, 3-BLOCKED, 4-EXIT, 5-SUSPENDED_BLOCKED, 6-SUSPENDED_READY
    t_temporal* MT[7];// Metricas de tiempo por estado. Estados: del proceso: 0-NEW, 1-READY, 2-EXEC, 3-BLOCKED, 4-EXIT, 5-SUSPENDED_BLOCKED, 6-SUSPENDED_READY
    int size_proceso; // Size del proceso en bytes. Se usa para algoritmo PMCP y conexiones con memoria
    char* nombre_archivo;
    cpu_conexion_t* cpu_asignada; //Referencia a la CPU que esta ejecutando el proceso.
    t_temporal* timer_ultima_rafaga; //Timer de ultima ejecucion. Se usa para estimar la duracion de la proxima rafaga de CPU
    float estimacion_rafaga; //Estimacion de la duracion de la proxima rafaga de CPU. Se usa para algoritmo SJF
}t_PCB;

//Estructuras para administracion de dispositivos IO y CPU
typedef enum {
    CPU_LIBRE,
    CPU_OCUPADA,
    IO_LIBRE,
    IO_OCUPADA
} t_estado_dispositivo;
typedef struct cpu_conexion_t{
    int id_cpu;
    int socket_dispatch;
    int socket_interrupt;
    bool registrada; //Indica si la CPU ya se registro correctamente en el kernel
    t_estado_dispositivo estado; //Estado de la CPU
    t_PCB* proceso_ejecutando; //Proceso ejecutando en la CPU
    pthread_t hilo_atencion; //Referencia al hilo que atiende el la recepcion de la instancia CPU (Dispatch)
} cpu_conexion_t;

typedef struct {
    char* nombre; // Ej: "DISCO"
    int socket;
    t_estado_dispositivo estado;
    int pid_ejecutando; //PID del proceso que esta usando el IO. Si es -1 es porque no hay ningun proceso usando el IO
    t_queue* cola_io; //Cola de peticiones de IO. Contiene los procesos que estan esperando por el IO junto al tiempo solicitado
    pthread_t hilo_atencion; //Referencia al hilo que atiende el la recepcion de la instancia IO
} io_conexion_t;

typedef struct{
    int pid; //PCB del proceso que solicito IO
    int tiempo_io; //en milisegundos
}t_peticion_io;


/*------------------------ GENERAL ------------------------*/
void cargar_configuracion(char* path);
void destruir_listas(); //Destruye todas las listas y libera memoria al final de la ejecucion
void crear_hilos_escucha_cpu(); //Crea los hilos de escucha de CPU por dispatch e interrupt
void crear_hilo_escucha_io(); //Crea el hilo de escucha para dispositivos IO
void inicializar_estructuras(); //Inicializa las estructuras globales del kernel
void inicializar_semaforos(); //Para cuando se incluyan semaforos

//*------------------------ MANEJO IO ------------------------*/
void* aceptar_io(void* _); //Funcion para hilo que escucha el socket de IO
io_conexion_t* crear_io(); //Busca un IO en la lista de IO activas. Si no existe, la crea. Retorna el IO encontrado o creado.
void crear_hilo_atencion_io(io_conexion_t* io); //Recibe IO creada y crea hilo para atenderla
void atender_io(void* arg); //Contiene la logica para atender a un dispositivo IO y manejar su cola de bloqueados
io_conexion_t* existe_dispositivo_IO(char* nombre_dispositivo); //Busca un IO por nombre en la lista de IO activas. Si existe lo retorna, si no existe retorna NULL
void eliminar_dispositivo_io(io_conexion_t* io); //Elimina un dispositivo IO de la lista de IO activas y libera memoria
void destruir_io(void* elemento); //Destruye un dispositivo IO y libera memoria

/*------------------------ MANEJO CPU ------------------------*/
void* aceptar_dispatch(void* _); //Funcion para hilo que escucha el socket de dispatch
void* aceptar_interrupt(void* _); //Funcion para hilo que escucha el socket de interrupt
cpu_conexion_t* buscar_o_crear_cpu(int id_cpu); //Busca una CPU en la lista de CPU activas. Si no existe, la crea. Retorna la CPU encontrada o creada.
void registrar_cpu(cpu_conexion_t* cpu); //Marca la CPU como registrada si tiene los dos sockets y la agrega a la lista de CPU activas
void crear_hilo_atencion_cpu(cpu_conexion_t* cpu); //Recibe CPU creada y crea hilo para atenderla
void atender_CPU(void* arg); //Contiene la logica para ejecutar syscalls mediante lo recibido del CPU.
char* nombre_operacion(op_code operacion); //Retorna el nombre de la operacion segun la syscall recibida
//Busca una CPU libre para hacer el dispatch. Retorna NULL si no hay ninguna.
cpu_conexion_t* buscar_cpu_libre(); 
bool hay_cpu_libre(); //Retorna true si hay al menos una CPU libre
//Marca la CPU como libre.
void liberar_cpu(cpu_conexion_t* cpu);


/*------------------------ MANEJO MEMORIA ------------------------*/
void solicitar_memory_dump(t_PCB* pcb); //Solicita un dump de proceso a memoria
void avisar_suspension_a_memoria(t_PCB* pcb, bool suspendido); //Envía aviso a memoria para iniciar o finalizar suspension de un proceso. suspendido true indica suspension, false indica desuspension

//------------------------ VARIABLES GLOBALES ------------------------//

//Generales
extern t_log* logger;
extern t_config* config;
extern t_config_kernel valores_kernel;

//Variables operativas
extern t_list* lista_cpu_activas; //Lista de instancias de CPU activas
extern t_list* lista_io_activas; //Lista de instancias de IO activas
extern t_list* lista_PCB; //Lista de procesos activos. Aqui van todos los procesos cuando se inicializan y sirve como registro global de procesos.
extern t_list* lista_procesos_ejecutando; //Lista de procesos que estan en ejecucion.
extern t_list* cola_NEW; //Cola de NEW para PCBs
extern t_list* cola_READY; //Cola de READY para PCBs. Implementado como lista para poder manipular procesos de la cola usando funciones de listas.
extern t_list* cola_EXIT; //Cola de EXIT para PCBs. Usada por hilo terminar_proceso.
extern t_list* cola_BLOCKED; //Cola de procesos bloqueados. Sin orden especifico. Se maneja con bloquear_hilo() y desbloquear_hilo().
extern t_list* cola_SUSPENDED_BLOCKED;
extern t_list* cola_SUSPENDED_READY;
extern int nro_procesos; //Contador de procesos creados. Se incrementa al crear un nuevo PCB y nunca decrementa para evitar ids repetidos.
extern bool respuesta_memoria_disponible; //Variable que indica si la respuesta de memoria fue positiva o negativa al solicitar creacion de un proceso. Se usa para saber si se puede inicializar el proceso en READY o no.

//Sockets
extern int fd_client_cpu_dispatch;
extern int fd_client_cpu_interrupt;
extern int fd_server_cpu_dispatch;
extern int fd_server_cpu_interrupt;
extern int fd_memoria;
extern int fd_client_io;
extern int fd_server_io;

//Semaforos binarios y mutex
extern sem_t sem_proceso_en_NEW; //semaforo para indicar que hay un proceso en NEW
extern sem_t sem_proceso_en_READY; //Semaforo para indicar que hay un proceso en READY
extern sem_t sem_proceso_terminado; //Semaforo para indicar terminacion de un proceso en kernel. Indica que hay procesos en cola EXIT
extern sem_t sem_memoria_liberada; //Semaforo para indicar que se libero memoria luego de finalizar un proceso
extern sem_t sem_proceso_finalizado_en_memoria; //Semaforo para indicar que se finalizo un proceso en memoria. Permite que se elimine el PCB asociado.
extern sem_t sem_cpu_libre; //Semaforo para indicar que hay una CPU libre para hacer dispatch

extern pthread_mutex_t mutex_proceso_terminado;
extern pthread_mutex_t mutex_cola_NEW;
extern pthread_mutex_t mutex_cola_READY;
extern pthread_mutex_t mutex_cola_BLOCKED;
extern pthread_mutex_t mutex_cola_SUSPENDED_BLOCKED;
extern pthread_mutex_t mutex_cola_SUSPENDED_READY;
extern pthread_mutex_t mutex_lista_PCB;
extern pthread_mutex_t mutex_lista_cpu_activas; //Mutex para proteger el acceso a la lista de CPU activas
extern pthread_mutex_t mutex_lista_io_activas; //Mutex para proteger el acceso a la


#endif /* KERNEL_H_ */