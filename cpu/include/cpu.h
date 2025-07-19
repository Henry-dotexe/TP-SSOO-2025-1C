#ifndef CPU_H_
#define CPU_H_

#include "../../utils/include/init.h"
#include "../../utils/include/cliente.h"
#include "declaraciones.h"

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
    tipo_instruccion tipo;
    void* arg1;
    void* arg2;
    bool requiere_traduccion;
} t_instruccion;
// CICLO DE INSTRUCCION - FIN

t_log* logger;
t_config* config;
t_config_cpu valores_cpu;
int32_t PC; 
int32_t PID;

int fd_kernel_dispatch;
int fd_kernel_interrupt;
int fd_memoria;

void cargar_configuracion(char* path);

t_list* fetch();

t_instruccion* decode(t_list* paquete_instruccion);

void execute_ReadOrWrite(t_instruccion* instruccion, int tamanio_pagina, int cantidad_niveles, int entradas_por_tabla, t_cache_entrada* tabla_cache, t_tlb_entrada* tabla_tlb);

void execute(t_instruccion* instruccion);

bool check_interrupt();

void enviar_contexto_a_kernel(int PID, int PC);

void syscall(t_instruccion* instruccion);

int calcular_numero_pagina(t_instruccion* instruccion, int tamanio_pagina);

int calcular_desplazamiento(t_instruccion* instruccion, int tamanio_pagina);

int consultar_marco_a_memoria(int nro_pagina, int cantidad_niveles, int entradas_por_tabla);

int obtener_marco(t_tlb_entrada* tabla_tlb, int numero_pagina, int cantidad_niveles, int entradas_por_tabla);

int mmu(int marco, int tamanio_pagina, int desplazamiento);

#endif 