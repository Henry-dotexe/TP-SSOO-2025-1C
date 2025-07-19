#ifndef PROCESOS_H_
#define PROCESOS_H_

#include "memoria.h"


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

/*------------------- FUNCIONES GENERALES ---------------------*/
FILE* abrir_archivo(const char* nombre_archivo);
void procesar_archivo(const char* nombre_archivo, t_list* lista_instrucciones);
void asignar_memoria (t_proceso* proceso, t_bitarray* marcos, tabla_paginas* tabla);
void asignar_marco(t_proceso* proceso, tabla_paginas* tabla, int marco);
void suspender_proceso(t_proceso* proceso);
<<<<<<< Updated upstream
void liberar_memoria(t_proceso* proceso, tabla_paginas* tabla, t_bitarray* marcos);
// AUXILIARES
=======
void liberar_memoria(t_proceso* proceso, tabla_paginas* tabla);

/*------------------- FUNCIONES AUXILIARES ---------------------*/

>>>>>>> Stashed changes
int cambiar_memoria_disponible(int cantidad);
bool es_el_marco_evaluado(int marco);

/*------------------- FUNCIONES SWAP ---------------------*/
int escribir_swap(t_proceso* proceso);
int escribir_marco_swap(const char* path_swapfile, const void *puntero_memoria, size_t tamanio_escritura);

// TODO: FUNCIONES A DESARROLLAR

int acceso_tabla_paginas(t_proceso* proceso, tabla_paginas* tabla, int* direccion_logica);
char* lectura_memoria(t_proceso* proceso, int direccion_fisica);
char* escritura_memoria(t_proceso* proceso, int direccion_fisica, char* escritura);
void des_suspender_proceso(t_proceso* proceso);
void finalizar_proceso(t_proceso* proceso);
void leer_pagina_completa();
void actualizar_pagina_completa();
void memory_dump();
void manejar_swap();

// VARIABLES GLOBALES

extern char*            memoria_usuario;
extern int              memoria_disponible;
extern char*            base;
extern tabla_paginas*   tabla;


#endif // PROCESOS_H_