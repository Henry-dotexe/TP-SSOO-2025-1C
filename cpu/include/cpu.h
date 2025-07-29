#ifndef CPU_H_
#define CPU_H_

#include "../../utils/include/init.h"
#include "../../utils/include/cliente.h"
#include "cache.h"
#include "tlb.h"
#include "conexiones.h"
#include "ciclo_instruccion.h"

typedef struct { // Archivo de configuracion del cpu
    char* ip_memoria;
    char* puerto_memoria;
    char* ip_kernel;
    char* puerto_kernel_dispatch;
    char* puerto_kernel_interrupt;
    int   entradas_tlb;
    char* reemplazo_tlb;
    int   entradas_cache;
    char* reemplazo_cache;
    int   retardo_cache;
    char* log_level;
} t_config_cpu;

// CICLO DE INSTRUCCION - INICIO
typedef struct { // Representación de una instrucción interpretada
    op_code tipo;
    void* arg1;
    void* arg2;
    bool requiere_traduccion;
} t_instruccion;
// CICLO DE INSTRUCCION - FIN

t_log* logger;
t_config* config;
t_config_cpu valores_cpu;
int PC; 
int PID;

int fd_kernel_dispatch;
int fd_kernel_interrupt;
int fd_memoria;

void cargar_configuracion(char* path);

void destruir_listas(t_list* lista_instruccion, t_list* proceso_kernel);

int calcular_numero_pagina(t_instruccion* instruccion, int tamanio_pagina);

int calcular_desplazamiento(t_instruccion* instruccion, int tamanio_pagina);

int obtener_marco(t_tlb_entrada* tabla_tlb, int numero_pagina, int cantidad_niveles, int entradas_por_tabla);

char* obtener_contenido_a_escribir(char* contenido_viejo , char* contenido_nuevo, int desplazamiento);

char* obtener_contenido_a_leer(char* contenido, int tamanio, int desplazamiento);

int mmu(int marco, int tamanio_pagina, int desplazamiento);

#endif 