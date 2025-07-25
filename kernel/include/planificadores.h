#ifndef PLANIFICADORES_H_
#define PLANIFICADORES_H_

#include "kernel.h"

/*--------------- Funciones principales de los planificadores sus hilos ------------------*/

//Funcion principal del planificador corto plazo. Inicia el algoritmo de planificacion segun archivo config.
void planificador_corto_plazo(); 
//Obtiene nuevos procesos de cola NEW y pasa los inicializa a READY
void iniciar_procesos(); 
//Finaliza los procesos consumiendo la cola EXIT
void terminar_procesos(); 
//Crea los hilos de iniciar_procesos y terminar_procesos
void crear_hilos_planificador_largo_plazo(); 
//Crea el hilo de planificador corto plazo
void crear_hilo_planificador_corto_plazo();


//------------------------ PLANIFICADOR LARGO PLAZO ------------------------//

//Crea un PCB segun datos recibidos mediante syscall
t_PCB* crear_pcb(char* path, int size_proceso);
//Encola un PCB en cola_NEW y avisa al planificador
void encolar_proceso_en_NEW(t_PCB* pcb);
//Crea PCB en NEW y lo encola
void crear_proceso_en_NEW(char* path, int size_proceso);
//Consulta si hay espacio en memoria para crear un proceso. Retorna -1 si no hay espacio o 1 si se pudo crear el proceso
int solicitar_creacion_proceso_a_memoria(t_PCB* pcb); 

//Obtiene el PCB a partir del PID
t_PCB* buscar_PCB(int pid);
//Compara dos PCBs por size de proceso para ordenar la cola NEW
bool comparar_pcb_por_size(void* pcb1, void* pcb2);
//Inicializa procesos (NEW->READY) mediante comunicacion con memoria
void inicializar_proceso(t_PCB* pcb); 
//Bloquea el proceso en la cola BLOCKED
void bloquear_proceso(t_PCB* pcb, char* dispositivo_io);
//Desbloquea el proceso BLOCKED y encola en READY. Si el proceso estaba en SUSPENDED_BLOCKED, lo mueve a SUSPENDED_READY
void desbloquear_proceso(int pid); 

/* Finalizacion de procesos */
void eliminar_proceso(int pid); //Elimina el proceso de lista_PCB
void encolar_proceso_terminado(t_PCB* pcb); //Encola el proceso en la cola EXIT
void avisar_finalizacion_proceso(int pid);

/*Algoritmos planificadores*/
t_PCB* planificar_fifo_largo();
t_PCB* planificar_pmcp_largo(); //Pendiente desarrollar

//------------------------ PLANIFICADOR MEDIANO PLAZO ------------------------//
//Encola el proceso en SUSPENDED_READY
void encolar_proceso_en_SUSPENDED_READY(t_PCB* pcb); 
//Encola el proceso en SUSPENDED_BLOCKED
void encolar_proceso_en_SUSPENDED_BLOCKED(t_PCB* pcb); 
//Funcion para el hilo de suspension. Inicia el timer de bloqueo para suspender un proceso
void esperar_timer_suspended(void* _pcb); 
//------------------------ PLANIFICADOR CORTO PLAZO ------------------------//

void planificar_fifo_corto(); 
void planificar_sjf(); //Pendiente desarrollar
void planificar_sjf_con_desalojo(); //Pendiente desarrolla
//Dispatch para procesos planificados o que vuelven al CPU inmediatamente. Si CPU recibida es NULL, se busca una CPU libre cualquiera.
void dispatch(t_PCB* proceso_a_ejecutar, cpu_conexion_t* cpu_recibida); //Dispatch del proceso a la CPU. Si se recibe una CPU, se busca o crea la CPU y se hace el dispatch a esa CPU
void desalojar_proceso_en_ejecucion(cpu_conexion_t* cpu); //Desaloja el proceso en ejecucion y lo devuelve a la cola de READY.
void encolar_proceso_en_READY(t_PCB* pcb); //Encola un proceso en READY
//Manejo de CPU
const char* nombre_estado_proceso(t_PCB* pcb); //Devuelve el nombre del estado del proceso
//Busca una CPU libre para hacer el dispatch. Retorna NULL si no hay ninguna.
cpu_conexion_t* buscar_cpu_libre(); 

//------------------------ VARIABLES GLOBALES ------------------------//

extern t_PCB* proceso_ejecutando; //Proceso actualmente en ejecucion en CPU

#endif /* PLANIFICADORES_H_ */