#ifndef CPU_H_
#define CPU_H_

#include "../../utils/include/init.h"
#include "../../utils/include/cliente.h"
//#include "recepcion.h"
//#include "declaraciones.h""
void cargar_configuracion(char* path);

// CICLO DE INSTRUCCION - INICIO
t_paquete* fetch(int PC);
char* deserializar_a_string(t_buffer* buffer);

t_instruccion* decode(t_paquete* paquete);

void execute_WriteOrRead(t_instruccion* instruccion, int* PC, int direccion_fisica);
void execute(t_instruccion* instruccion, int* PC);
void syscall(t_instruccion* instruccion);

bool check_interrupt();
void enviar_contexto_a_kernel(int PID, int PC);

void destruir_instruccion(t_instruccion* i);
// CICLO DE INSTRUCCION - FIN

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

typedef struct 
{
    int pagina;
    int marco;
} t_tlb;

// CICLO DE INSTRUCCION - INICIO
typedef struct { // Representación de una instrucción interpretada
    tipo_instruccion tipo;
    char* arg1;
    char* arg2;
    bool requiere_traduccion;
} t_instruccion;

typedef struct { // Representación del buffer de un paquete
    uint32_t size;
    void* stream;
} t_buffer;

typedef struct { // Representación del paquete recibido de MEMORIA
    uint8_t codigo_operacion;
    t_buffer* buffer;
} t_paquete;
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