/*
#ifndef CACHE_H_
#define CACHE_H_

#include "cpu.h"
#include <stdbool.h>

typedef struct {
    int pagina;
    char contenido[65]; // TODO: verificar si el tamaño de pagina puede variar
    bool bit_uso;
    bool bit_mod;
    bool bit_ptr;           // para iterar
} t_cache_entrada;

t_cache_entrada* tabla_cache_inicializar();

void tabla_cache_destroy(t_cache_entrada* tabla_cache, int cantidad_niveles, int entradas_por_tabla, int tamanio_pagina);

//t_cache_entrada* cache_entrada_create(int pagina, char* contenido, bool bit_uso, bool bit_mod, bool bit_ptr);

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

#endif
*/