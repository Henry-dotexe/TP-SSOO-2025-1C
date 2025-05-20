#ifndef CPU_H_
#define CPU_H_

#include "../../utils/include/init.h"
#include "../../utils/include/cliente.h"
//#include "recepcion.h"
//#include "declaraciones.h""
void cargar_configuracion(char* path);
void ciclo_decode_y_execute(char* buffer_instruccion);
instruccion_t parse_instruccion(char* instruccion);

typedef struct  // archivo de configuracion del cpu
 {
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

typedef enum {
    NOOP,
    WRITE,
    READ,
    GOTO,
    IO,
    INIT_PROC,
    DUMP_MEMORY,
    EXIT,
    DESCONOCIDA
} instruccion_t;

t_log* logger;
t_config* config;
t_config_cpu valores_cpu;
int32_t PC; 
int32_t PID;

int fd_kernel_dispatch;
int fd_kernel_interrupt;
int fd_memoria;


#endif 