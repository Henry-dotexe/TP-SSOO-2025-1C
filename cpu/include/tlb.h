/*
#ifndef TLB_H_
#define TLB_H_

#include "cpu.h"
#include <commons/temporal.h>
#include <stdbool.h>

typedef struct {
    int pagina;
    int marco;
    t_temporal* condicion_reemplazo;
} t_tlb_entrada;

t_tlb_entrada* inicializar_tabla_tlb();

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
*/