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




//FUNCIONES 

    // INICIALIZACION

void cargar_configuracion(char* path);
t_bitarray* inicializar_bitmap();
tabla_paginas* crear_tabla_paginacion(int nivel);
entrada_final* crear_entrada_final();
FILE *abrir_swapfile();



// FINALIZACIONES
void destruir_listas();


//VARIABLES GLOBALES

t_log* logger;
t_config* config;
t_config_memoria valores_memoria;

#endif 

