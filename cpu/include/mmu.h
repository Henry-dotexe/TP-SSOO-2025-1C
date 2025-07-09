#ifndef MMU_H_
#define MMU_H_

#include <stdint.h>
#include <stdbool.h>
#include <time.h>
#include <commons/log.h>

// Estructuras para entrada a la TLB
typedef struct {
    int pagina;
    int marco;
    int pid;
    bool valido;
    time_t ultimo_acceso;
} t_entrada_tlb;

/*
typedef struct {
    int pagina;
    char* datos;
    bool valido;
    bool modificado;
    time_t ultimo_acceso;
} t_entrada_cache;
*/
// Estructura para la TLB
typedef struct {
    t_entrada_tlb* entradas;
    int cantidad_entradas;
    char* algoritmo_reemplazo;
} t_tlb;

// Estructura para la MMU
typedef struct {
    int tamanio_pagina;
    int cantidad_niveles;
    int entradas_por_tabla;
    t_tlb* tlb;
} t_mmu;

typedef struct {
    int nivel_actual;
    t_tpm* entradas;
    int entrada_nivel;
} t_tpm;


int traducir_mmu(int direccion_logica); // Realiza el cambio de direccion logca a direccion fisica
void inicializar_mmu(void); // inicializa la mmu no recibe ningun parametro
void terminar_mmu(void); // termina de utilizar la mmu
int buscar_en_tlb(int pagina, int pid);
void reemplazar_en_tlb(int pagina, int marco, int pid);


#endif