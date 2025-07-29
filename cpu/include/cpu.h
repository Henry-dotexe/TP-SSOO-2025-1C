#ifndef CPU_H_
#define CPU_H_

#include "../../utils/include/init.h"
#include "../../utils/include/cliente.h"
#include <commons/temporal.h>
#include <stdbool.h>
#include <math.h>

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

// Representación de una instrucción interpretada
typedef struct t_instruccion { 
    op_code tipo;
    void* arg1;
    void* arg2;
    bool requiere_traduccion;
} t_instruccion;

typedef struct t_cache_entrada {
    int pagina;
    char contenido[65]; // TODO: verificar si el tamaño de pagina puede variar
    bool bit_uso;
    bool bit_mod;
    bool bit_ptr;           // para iterar
} t_cache_entrada;

typedef struct t_tlb_entrada {
    int pagina;
    int marco;
    t_temporal* condicion_reemplazo;
} t_tlb_entrada;

extern t_log* logger;
extern t_config* config;
extern t_config_cpu valores_cpu;
extern int PC; 
extern int PID;

extern int fd_kernel_dispatch;
extern int fd_kernel_interrupt;
extern int fd_memoria;


/* -------- CPU.H -------- */
void cargar_configuracion(char* path);

void destruir_listas(t_list* lista_instruccion, t_list* proceso_kernel);

int calcular_numero_pagina(t_instruccion* instruccion, int tamanio_pagina);

int calcular_desplazamiento(t_instruccion* instruccion, int tamanio_pagina);

int obtener_marco(t_tlb_entrada* tabla_tlb, int numero_pagina, int cantidad_niveles, int entradas_por_tabla);

char* obtener_contenido_a_escribir(char* contenido_viejo , char* contenido_nuevo, int desplazamiento);

char* obtener_contenido_a_leer(char* contenido, int tamanio, int desplazamiento);

int mmu(int marco, int tamanio_pagina, int desplazamiento);


/* -------- CACHE.H -------- */
t_cache_entrada* tabla_cache_inicializar();

void tabla_cache_destroy(t_cache_entrada* tabla_cache, t_tlb_entrada* tabla_tlb, int cantidad_niveles, int entradas_por_tabla, int tamanio_pagina);

/* t_cache_entrada* cache_entrada_create(int pagina, char* contenido, bool bit_uso, bool bit_mod, bool bit_ptr); */

bool cache_habilitada();

bool cache_entrada_hit(t_cache_entrada* tabla_cache, int numero_pagina);

t_cache_entrada* cache_entrada_econtrar_por_numero_pagina(t_cache_entrada* tabla_cache, int numero_pagina);

int cache_entrada_pos_a_reemplazar(t_cache_entrada* tabla_cache);

bool tabla_cache_llena(t_cache_entrada* tabla_cache);

int cache_entrada_reemplazo_algoritmo(t_cache_entrada* tabla_cache);

int cache_entrada_reemplazo_desocupada(t_cache_entrada* tabla_cache);

void cache_entrada_reemplazar(t_cache_entrada* tabla_cache, int pagina, char* contenido, op_code tipo , int pos);

void actualizar_cache_entrada_en_memoria(t_cache_entrada* cache_entrada, int direccion_fisica);

/// Movimiento de punteros para algoritmos CLOCK y CLOCK-M
int cache_entrada_apuntada(t_cache_entrada* tabla_cache);

int puntero_siguiente(int pos_apuntada);
int puntero_anterior(int pos_apuntada);

int paso_uno(t_cache_entrada* tabla_cache);
int paso_dos(t_cache_entrada* tabla_cache);


/* -------- CICLO_INSTRUCCION.H -------- */
t_list* fetch();

t_instruccion* decode(t_list* lista_instruccion);

void execute_ReadOrWrite(t_instruccion* instruccion, int tamanio_pagina, int cantidad_niveles, int entradas_por_tabla, t_cache_entrada* tabla_cache, t_tlb_entrada* tabla_tlb);

void execute(t_instruccion* instruccion);

bool check_interrupt();


/* -------- CONEXIONES.H -------- */

void solicitar_instruccion_a_memoria();

int consultar_marco_a_memoria(int nro_pagina, int cantidad_niveles, int entradas_por_tabla);

//void enviar_contexto_a_kernel();

void enviar_syscall_kernel(t_instruccion* instruccion);

t_list* recibir_proceso_kernel();

t_list* recibir_configuracion_mmu();


/* -------- TLB.H -------- */
t_tlb_entrada* tabla_tlb_inicializar();

void tabla_tlb_destroy(t_tlb_entrada* tabla_tlb);

bool tabla_tlb_llena(t_tlb_entrada* tabla_tlb);

bool tlb_habilitada();

bool tlb_entrada_hit(t_tlb_entrada* tabla_tlb, int numero_pagina);

t_tlb_entrada* tlb_entrada_econtrar_por_numero_pagina(t_tlb_entrada* tabla_tlb, int numero_pagina);

int tlb_entrada_pos_a_reemplazar(t_tlb_entrada* tabla_tlb);

int tlb_entrada_reemplazo_desocupada(t_tlb_entrada* tabla_tlb);

int tlb_entrada_reemplazo_algoritmo(t_tlb_entrada* tabla_tlb);

void tlb_entrada_reemplazar(t_tlb_entrada* tabla_tlb, int pagina, int marco, int pos);

#endif 