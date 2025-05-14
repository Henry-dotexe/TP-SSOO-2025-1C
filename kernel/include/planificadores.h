#ifndef PLANIFICADORES_H_
#define PLANIFICADORES_H_

#include "kernel.h"

/*Funciones principales para operar los planificadores y usar el resto de funciones*/

void planificador_corto_plazo(); 
void planificador_largo_plazo();
//void crear_hilo_planificador_largo_plazo();
//void crear_hilo_planificador_corto_plazo();

//------------------------ PLANIFICADOR LARGO PLAZO ------------------------//

/*Creacion y finalizacion de procesos*/
t_PCB* crear_pcb(char* path, int size_proceso);
void crear_proceso_en_NEW(char* path, int size_proceso);
void finalizar_proceso(t_PCB* pcb);
void liberar_tpb(t_PCB *pcb);

/*Funciones para obtener elementos de listas/colas*/
t_PCB* buscar_PCB(int pid);
//t_mutex* buscar_mutex(t_PCB* pcb, char* recurso);

/*Inicializar procesos (NEW->READY mediante comunicacion con memoria) */
void inicializar_proceso();

/*Bloqueo de hilos - Manejo cola Blocked u otras colas de bloqueado*/
void bloquear_proceso(t_PCB* pcb); //Pendiente desarrollar
void desbloquear_proceso(int pid); //Pendiente desarrollar

//------------------------ PLANIFICADOR CORTO PLAZO ------------------------//

void planificar_fifo(); //Pendiente desarrollar
void planificar_sjf(); //Pendiente desarrollar
void planificar_sjf_con_desalojo(); //Pendiente desarrollar
void dispatch_proceso();
void dispatch(); //Dispatch sin semaforo para proceso que vuelven al cpu instantaneamente
void desalojar_proceso_en_ejecucion();

//Manejo de CPU
void agregar_cpu(int id_cpu, int socket_dispatch, int socket_interrupt);
cpu_conexion_t* buscar_cpu_libre();

//------------------------ VARIABLES ------------------------//

//Variables globales para el kernel

extern t_PCB* proceso_a_ejecutar; //Proceso proximo a ejecutar
extern t_PCB* proceso_ejecutando; //Proceso actualmente en ejecucion en CPU
extern t_list* lista_cpu_activas; //Lista global de instancias de CPU activas
extern t_list* lista_PCB; //Lista de procesos activos. Aqui van los procesos cuando se inicializan.
extern t_queue* cola_NEW; //Cola de NEW para PCBs
extern t_list* cola_READY; //Cola de READY para PCBs
extern t_list* lista_BLOCKED; //Lista de procesos bloqueados. Sin orden especifico. Se maneja con bloquear_hilo() y desbloquear_hilo().
//extern t_list* cola_SUSPENDED_BLOCKED;
//extern t_list* cola_SUSPENDED_READY;

#endif /* PLANIFICADORES_H_ */