#ifndef CACHE_H_
#define CACHE_H_

#include "cpu.h"

typedef struct {
    int pagina;
    char contenido[64];
    bool bit_uso;
    bool bit_mod;
    bool bit_ptr;           // para iterar
} t_cache_entrada;


t_cache_entrada* inicializar_tabla_cache();

void tabla_cache_destroy(t_cache_entrada* tabla_cache);

/* t_cache_entrada* cache_entrada_create(int pagina, char* contenido, bool bit_uso, bool bit_mod, bool bit_ptr); */

bool cache_habilitada();

bool cache_entrada_hit(t_cache_entrada* tabla_cache, int numero_pagina);

t_cache_entrada* cache_entrada_econtrar_por_numero_pagina(t_cache_entrada* tabla_cache, int numero_pagina);

#endif