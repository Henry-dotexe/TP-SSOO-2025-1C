#ifndef MMU_H_
#define MMU_H_

#include <stdint.h>
#include <stdbool.h>
#include <time.h>
#include <commons/log.h>

// Estructuras para MMU
typedef struct {
    int pagina;
    int marco;
    int pid;
    bool valido;
    time_t ultimo_acceso;
} t_entrada_tlb;

typedef struct {
    int pagina;
    char* datos;
    bool valido;
    bool modificado;
    time_t ultimo_acceso;
} t_entrada_cache;


#endif