#ifndef CONEXIONES_H_
#define CONEXIONES_H_

#include "memoria.h"

typedef struct {
    int id_cpu;
    int socket;
    pthread_t hilo;
} cpu_conexion_t;

// FUNCIONES
void enviar_configuracion_mmu(int fd_cpu);

/*------------------ Funciones de servidor multihilo ---------------------*/
void crear_hilo_escucha_cpu(); // Crea un hilo para escuchar conexiones de CPU
void crear_hilo_escucha_kernel();  // Crea un hilo para escuchar conexiones del Kernel
void* aceptar_cpu(void* _);    // Acepta conexiones de CPU
void aceptar_kernel();   // Acepta conexiones del Kernel

/*------------------ Funciones para peticiones de CPU ---------------------*/
cpu_conexion_t* buscar_o_crear_cpu(int id_cpu); //Busca una CPU en la lista de CPU activas. Si no existe, la crea. Retorna la CPU encontrada o creada.
bool buscar_cpu_por_id(void* elemento);
void* manejar_conexion_cpu(void* arg); //TODO: faltan desarrollar todas las aux
int manejar_solicitud_instruccion(cpu_conexion_t* cpu);
int manejar_acceso_tabla_paginas(cpu_conexion_t* cpu);
int manejar_lectura_memoria(cpu_conexion_t* cpu);           
int manejar_escritura_memoria(cpu_conexion_t* cpu);


/*------------------ Funciones para peticiones de Kernel ---------------------*/
//void peticion_creacion_proceso();
//void peticion_finalizacion_proceso(); 
int manejar_memory_dump(cpu_conexion_t* cpu);
int manejar_operacion_swap(cpu_conexion_t* cpu);

// VARIABLES GLOBALES
t_list* lista_cpu_activas = NULL; // Lista de CPUs activas
int fd_cpu;                      // Socket de la CPU
int fd_kernel;                   // Socket del Kernel
int fd_memoria;                  // Socket de la Memoria
int fd_server_cpu;               // Socket del servidor de CPU
int fd_client_cpu;               // Socket del cliente de CPU
static int id_cpu_a_buscar;      // ID de CPU a buscar en la lista

#endif // CONEXIONES_H_