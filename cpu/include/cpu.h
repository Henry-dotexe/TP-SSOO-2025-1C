#ifndef CPU_H_
#define CPU_H_

#include "../../utils/include/init.h"
#include "../../utils/include/cliente.h"
//#include "recepcion.h"
#include "declaraciones.h"

void cargar_configuracion(char* path);

// CICLO DE INSTRUCCION - INICIO
t_list* fetch();

t_instruccion* decode(t_list* paquete_instruccion);

void execute_WriteOrRead(t_instruccion* instruccion, int* PC, int direccion_fisica);

void execute(t_instruccion* instruccion);

bool check_interrupt();
// CICLO DE INSTRUCCION - FIN

void syscall(t_instruccion* instruccion);

int calcular_numero_pagina(t_instruccion* instruccion, int tamanio_pagina);

void enviar_contexto_a_kernel(int PID, int PC);

/* 
BORRAR DESDE ACA

// MMU - INICIO
void recibir_config_memoria(int fd_memoria);
int traducir_direccion_logica(int direccion_logica, int fd_memoria);

entrada_tlb* tlb;
int entradas_tlb;
char* algoritmo_tlb;
entrada_cache* cache;
int entradas_cache;
char* algoritmo_cache;
// MMU - FIN

BORRAR HASTA ACA
*/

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


#endif 