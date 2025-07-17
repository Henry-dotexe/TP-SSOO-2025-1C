#ifndef MEMORIA_H_
#define MEMORIA_H_

#include "declaraciones.h"
#include <stdlib.h>     
#include <stdio.h>  
#include <stdint.h>
#include <string.h>
#include <pthread.h>
#include <commons/bitarray.h>
#include <commons/config.h>
#include <commons/collections/list.h>
#include <commons/log.h>
#include <commons/temporal.h>
#include "../../utils/include/init.h"
#include "../../utils/include/server.h"

//ESTRUCTURAS
typedef struct
{
    char* puerto_escucha;
    char* puerto_escucha_cpu; 
    int   tam_memoria;
    int   tam_pagina;
    int   entradas_por_tabla;
    int   cantidad_niveles;
    int   retardo_memoria;
    char* path_swapfile;
    int   retardo_swap;
    char* log_level;
    char* dump_path;

} t_config_memoria;

typedef struct
{
    void **entrada;
    int cantidad_entradas;
    int nivel;
} tabla_paginas; // hay que incorporar un bit de uso y/o modificado a cada pagina?

typedef struct
{
    int nivel;
    int marco;
    int pid;
} entrada_final;

typedef struct
{
    int accesos_a_tabla;
    int instrucciones_solicitadas;
    int bajadas_a_swap;
    int subidas_a_memoria;
    int lecturas_de_memoria;
    int escrituras_de_memoria;
} t_metricas;

typedef struct
{
    int pid;
    int tamanio;
    const char* nombre_archivo;
    t_list* instrucciones;
    t_metricas metricas;
    t_list* marcos_ocupados;
}t_proceso;

typedef struct
{
    const char* operador;
    const char* arg1;
    const char* arg2;
}
t_instruccion;

typedef struct {
    int id_cpu;
    int socket;
    bool activo;
    pthread_t hilo;
    pthread_mutex_t mutex;
} cpu_conexion_t;


//FUNCIONES 

    // INICIALIZACION

void cargar_configuracion(char* path);
t_bitarray* inicializar_bitmap();
tabla_paginas* crear_tabla_paginacion(int nivel);
entrada_final* crear_entrada_final();
FILE *inicializar_swapfile();

// CONEXIONES   

void* aceptar_cpu(void* _);
void enviar_configuracion_mmu(int fd_cpu);
void crear_hilo_escucha_cpu();
cpu_conexion_t* buscar_o_crear_cpu(int id_cpu); //Busca una CPU en la lista de CPU activas. Si no existe, la crea. Retorna la CPU encontrada o creada.
bool buscar_cpu_por_id(void* elemento);
void* manejar_conexion_cpu(void* arg);          //TODO: faltan desarrollar todas las aux
    //subfunciones de manejar_conexion_cpu():
int manejar_solicitud_instruccion(cpu_conexion_t* cpu);
int manejar_acceso_tabla_paginas(cpu_conexion_t* cpu);
int manejar_lectura_memoria(cpu_conexion_t* cpu);           
int manejar_escritura_memoria(cpu_conexion_t* cpu);
int manejar_memory_dump(cpu_conexion_t* cpu);
int manejar_operacion_swap(cpu_conexion_t* cpu);

// LECTURA DE UN PROCESO

FILE* abrir_archivo(const char* nombre_archivo);
void procesar_archivo(const char* nombre_archivo, t_list* lista_instrucciones);
void asignar_memoria (t_proceso* proceso, t_bitarray* marcos, tabla_paginas* tabla);
void asignar_marco(t_proceso* proceso, tabla_paginas* tabla, int marco);
void suspender_proceso(t_proceso* proceso);
void liberar_memoria(t_proceso* proceso, tabla_paginas* tabla);
int cambiar_memoria_disponible(int cantidad);

//  MANEJO SWAP
int escribir_swap(t_proceso* proceso);
int escribir_marco_swap(const char* path_swapfile, const void *puntero_memoria, size_t tamanio_escritura);


int acceso_tabla_paginas(t_proceso* proceso, tabla_paginas* tabla, int* direccion_logica);
char* lectura_memoria(t_proceso* proceso, int direccion_fisica);
char* escritura_memoria(t_proceso* proceso, int direccion_fisica, char* escritura);

// TODO: FUNCIONES A DESARROLLAR
void des_suspender_proceso(t_proceso* proceso);

void finalizar_proceso(t_proceso* proceso);

 void leer_pagina_completa();

 void actualizar_pagina_completa();

 void memory_dump();

 void manejar_swap();

// FINALIZACIONES
void destruir_listas();


//VARIABLES GLOBALES

t_log* logger;
t_config* config;
t_config_memoria valores_memoria;


t_list* lista_cpu_activas = NULL;

int         fd_cpu;
int         fd_kernel;
int         fd_memoria;
int         fd_server_cpu;
int         fd_client_cpu;
static int  id_cpu_a_buscar;

extern char*            memoria_usuario;
extern int              memoria_disponible;
extern char*            base;
extern tabla_paginas*   tabla;


#endif 

