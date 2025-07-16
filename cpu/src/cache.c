#include "../include/cache.h"

t_cache_entrada* inicializar_tabla_cache() {
    if (!cache_habilitada()) return NULL;

    t_cache_entrada* tabla_cache = malloc(sizeof(t_cache_entrada) * valores_cpu.entradas_cache);
    if (tabla_cache == NULL) {
        perror("Error al reservar memoria para CACHE DE PAGINAS \n");
        exit(EXIT_FAILURE);
    }

    for (int i = 0; i < valores_cpu.entradas_cache; i++) {
        tabla_cache[i].pagina = -1;
        memset(tabla_cache[i].contenido, '\0', sizeof(tabla_cache[i].contenido));
        tabla_cache[i].bit_uso = false;
        tabla_cache[i].bit_mod = false;
        tabla_cache[i].bit_ptr = false;
    }

    return tabla_cache;
}

void tabla_cache_destroy(t_cache_entrada* tabla_cache) {
    if (tabla_cache != NULL) {
        free(tabla_cache);
    }
}

/*
t_cache_entrada* cache_entrada_create(int pagina, char* contenido, bool bit_uso, bool bit_mod, bool bit_ptr) {
    t_cache_entrada* cache_entrada = malloc(sizeof(t_cache_entrada));
    if (cache_entrada == NULL) {
        perror("Error al reservar memoria para cache_entrada \n");
        exit(EXIT_FAILURE);
    }
    cache_entrada->pagina  = pagina;
    strncpy(cache_entrada->contenido, contenido, sizeof(cache_entrada->contenido) - 1);
    cache_entrada->contenido[63] = '\0'; // TODO: verificar si el contenido de una instruccion necesita el '\0'
    cache_entrada->bit_uso = bit_uso;
    cache_entrada->bit_mod = bit_mod;
    cache_entrada->bit_ptr = bit_ptr;

    return cache_entrada;
}
*/

bool cache_habilitada() {
    return valores_cpu.entradas_cache > 0;
}

bool cache_entrada_hit(t_cache_entrada* tabla_cache, int numero_pagina) {
    return cache_entrada_econtrar_por_numero_pagina(tabla_cache, numero_pagina) != NULL;
}

t_cache_entrada* cache_entrada_econtrar_por_numero_pagina(t_cache_entrada* tabla_cache, int numero_pagina) {
    t_cache_entrada* cache_entrada = NULL;
    for (int i = 0; i < valores_cpu.entradas_cache; i++ ) {
        if( tabla_cache[i].pagina == numero_pagina ) {
            cache_entrada = &tabla_cache[i];
            break;
        }
    }
    return cache_entrada;
}

