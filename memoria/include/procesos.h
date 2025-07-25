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
    int         pid;
    int         tamanio;
    const char* nombre_archivo;
    t_list*     instrucciones;
    t_metricas  metricas;
    t_list*     marcos_ocupados;
}t_proceso;

typedef struct
{
    const char* operador;
    const char* arg1;
    const char* arg2;
}
t_instruccion;

/*------------------- FUNCIONES GENERALES ---------------------*/
t_proceso*  inicializar_proceso(int pid, int tamanio, const char* nombre_archivo); //TODO: sería una buena idea hacer una lista de procesos? para buscarlos por conexión a CPU. 
FILE*       abrir_archivo(const char* nombre_archivo);
void        procesar_archivo(const char* nombre_archivo, t_list* lista_instrucciones);
void        asignar_memoria (t_proceso* proceso);
void        asignar_marco(t_proceso* proceso, t_list* tabla, int marco);
void        suspender_proceso(t_proceso* proceso);
void        liberar_memoria(t_proceso* proceso, t_list* tabla);

/*------------------- FUNCIONES AUXILIARES ---------------------*/

int  cambiar_memoria_disponible(int cantidad);
bool comparar_pids(const void* a, const void* b); // Para ordenar la lista de procesos por PID

/*------------------- FUNCIONES SWAP ---------------------*/
int escribir_swap(t_proceso* proceso);
int escribir_marco_swap(const void *puntero_memoria);

/*------------------ FUNCIONES A DESARROLLAR ----------------*/ //TODO: Desarrollar

int     acceso_tabla_paginas(t_proceso* proceso, t_list* tabla, int* direccion_logica);
char*   lectura_memoria(t_proceso* proceso, void* direccion_fisica, int tamanio);
char*   escritura_memoria(t_proceso* proceso, void* direccion_fisica, void* pagina_actualizada, int tamanio);
char*   leer_pagina_completa(t_proceso* proceso, void* direccion_fisica);
char*   actualizar_pagina_completa(t_proceso* proceso, void* direccion_fisica, void* pagina_actualizada);
void    des_suspender_proceso(t_proceso* proceso);
void    finalizar_proceso(t_proceso* proceso);

void    memory_dump();
void    manejar_swap();


// VARIABLES GLOBALES


#endif // PROCESOS_H_