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
void syscall(t_instruccion* instruccion);

bool check_interrupt();
void enviar_contexto_a_kernel(int PID, int PC);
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

typedef struct {
    int pagina;
    int marco;
} t_tlb;

typedef struct {
    int pagina;                    // Número de página lógica
    char contenido[64];            // TODO: revisar consigna de memoria, si puede o no variar el tamaño de pagina
    bool modificada;               // Bit de modificado (dirty)
    bool bit_uso;                  // Para CLOCK/CLOCK-M
    // bool bit_modificado;        // Para CLOCK-M (puede ser igual a 'modificada')
    // int pid;                       // (Opcional) Si la caché es global y hay varios procesos
    bool ocupada;                  // Para saber si la entrada está en uso
    int marco;                     // para traducir direccion TODO: revisar si es correcto
} t_entrada_cache;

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