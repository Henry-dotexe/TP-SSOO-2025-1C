#ifndef MEMORIA_H_
#define MEMORIA_H_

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
#include "declaraciones.h"
#include "conexiones.h"
#include "procesos.h"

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

typedef struct t_entrada {
    t_list* entrada_siguiente;
    int nivel;
    int marco;
} t_entrada;




//FUNCIONES 

    // INICIALIZACION

void cargar_configuracion(char* path);
t_bitarray* inicializar_bitmap(int cantidad_bits);
t_list* crear_tabla_paginacion(int nivel);
FILE *abrir_swapfile();



// FINALIZACIONES
void destruir_listas();


//VARIABLES GLOBALES        
//  TODO: hay que ponerles mutex a estas variables? tabla_paginacion, bitmap_marcos, bloques_swapfile, memoria_usuario

t_log* logger;
t_config* config;
t_config_memoria valores_memoria;

extern int cantidad_total_marcos;
extern int cantidad_total_bloques;
extern char* memoria_usuario;
extern t_bitarray* bitmap_marcos;
extern t_bitarray* bloques_swapfile;
extern int memoria_disponible;
extern t_list* tabla_paginacion;
extern t_list* lista_procesos;

/* ------------ Semaforos ---------------------*/
pthread_mutex_t mutex_lista_cpu_activas;


#endif 

