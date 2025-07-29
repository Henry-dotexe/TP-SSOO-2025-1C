#include "../include/cpu.h"

t_cache_entrada* tabla_cache_inicializar() {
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


void tabla_cache_destroy(t_cache_entrada* tabla_cache, t_tlb_entrada* tabla_tlb, int cantidad_niveles, int entradas_por_tabla, int tamanio_pagina) {
    if (tabla_cache != NULL) {
        for (int i = 0; i < valores_cpu.entradas_cache; i++) {
            if (tabla_cache[i].bit_mod) {
                int marco = obtener_marco(tabla_tlb, tabla_cache[i].pagina, cantidad_niveles, entradas_por_tabla);
                int direccion_fisica = mmu(marco, tamanio_pagina, 0);
                actualizar_cache_entrada_en_memoria(&tabla_cache[i], direccion_fisica);
                log_info(logger, "PID: %d - Memory Update - Página: %d - Frame: %d", PID, tabla_cache[i].pagina, marco);
            }
        }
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
    cache_entrada->contenido[64] = '\0'; // TODO: verificar si el contenido de una instruccion necesita el '\0'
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

int cache_entrada_pos_a_reemplazar(t_cache_entrada* tabla_cache) {
    int pos = -1;

    if( tabla_cache_llena(tabla_cache) ) {
        pos = cache_entrada_reemplazo_algoritmo(tabla_cache);
    } else {
        pos = cache_entrada_reemplazo_desocupada(tabla_cache);
    }
    return pos;   
}

bool tabla_cache_llena(t_cache_entrada* tabla_cache) {
    for (int i = 0; i < valores_cpu.entradas_cache; i++) {
        if (tabla_cache[i].pagina == -1) {
            return false; 
        }
    }
    return true; 
}

int cache_entrada_reemplazo_algoritmo(t_cache_entrada* tabla_cache) {
    int pos_retorno;
    if( strcmp(valores_cpu.reemplazo_cache, "CLOCK") == 0 ) { // Algoritmo de reemplazo CLOCK
        int pos_apuntada = cache_entrada_apuntada(tabla_cache);
        while( tabla_cache[pos_apuntada].bit_uso != 0 ) {
            tabla_cache[pos_apuntada].bit_uso = 0;
            tabla_cache[pos_apuntada].bit_ptr = false;
            tabla_cache[puntero_siguiente(pos_apuntada)].bit_ptr = true;
            pos_apuntada = cache_entrada_apuntada(tabla_cache);
        }
        pos_retorno = pos_apuntada;

    } else { // Algoritmo de reemplazo CLOCK-M
        int pos = paso_uno(tabla_cache); 
        if( pos < 0 ) {
            pos = paso_dos(tabla_cache);
            if( pos < 0 ) {
                pos = paso_uno(tabla_cache);
            }
        }
        pos_retorno = pos;
    }
    return pos_retorno;
}


int cache_entrada_reemplazo_desocupada(t_cache_entrada* tabla_cache) {
    for (int i = 0; i < valores_cpu.entradas_cache; i++) {
        if (tabla_cache[i].pagina == -1) {
            return i;
        }
    }
    return -1; // No hay entradas desocupadas
}

void cache_entrada_reemplazar(t_cache_entrada* tabla_cache, int pagina, char* contenido, op_code tipo , int pos) {

    tabla_cache[pos].pagina = pagina;
    strncpy(tabla_cache[pos].contenido, contenido, sizeof(tabla_cache[pos].contenido) - 1);
    tabla_cache[pos].contenido[64] = '\0';
    tabla_cache[pos].bit_uso = true;
    tabla_cache[pos].bit_mod = false;
    if (tipo == WRITE) {
        tabla_cache[pos].bit_mod = true;
    }
    tabla_cache[pos].bit_ptr = false; 
}

void actualizar_cache_entrada_en_memoria(t_cache_entrada* cache_entrada, int direccion_fisica) {
    send(fd_memoria, &direccion_fisica, sizeof(int), 0);
    send(fd_memoria, &cache_entrada->contenido, sizeof(cache_entrada->contenido), 0);
}

/// Movimiento de punteros para algoritmos CLOCK y CLOCK-M
int cache_entrada_apuntada(t_cache_entrada* tabla_cache) {
    int pos = 0;
    while(!tabla_cache[pos].bit_ptr) {
        pos++;
    }
    return pos;
}

int puntero_siguiente(int posicion) {
    int max = valores_cpu.entradas_cache;
    if (posicion < max) {
        return posicion + 1;
    }
    else {
        return 0;
    }
}

int puntero_anterior(int posicion) {
    int max = valores_cpu.entradas_cache;
    if (posicion == 0) {
        return max;
    }
    else {
        return posicion -1;
    }
}

// Calculo pos a reemplazar con Clock - M

int paso_uno(t_cache_entrada* tabla_cache) {
    int pos_retorno = -1;

    int pos_apuntada = cache_entrada_apuntada(tabla_cache);
    int registro_vuelta = pos_apuntada;

    bool vuelta_completa = false;
    bool victima_encontrada = false;
    
    while( !(vuelta_completa || victima_encontrada) ) {
        if( !tabla_cache[pos_apuntada].bit_uso && !tabla_cache[pos_apuntada].bit_mod) {
            pos_retorno = pos_apuntada;
            victima_encontrada = true;
        }

        tabla_cache[pos_apuntada].bit_ptr = false;
        tabla_cache[puntero_siguiente(pos_apuntada)].bit_ptr = true;
        pos_apuntada = cache_entrada_apuntada(tabla_cache);
        
        if( registro_vuelta == pos_apuntada ) {
            vuelta_completa = true;
        }
    }
    return pos_retorno;
}

int paso_dos(t_cache_entrada* tabla_cache) {
    int pos_retorno = -1;

    int pos_apuntada = cache_entrada_apuntada(tabla_cache);
    int registro_vuelta = pos_apuntada;

    bool vuelta_completa = false;
    bool victima_encontrada = false;
    
    while( !(vuelta_completa || victima_encontrada) ) {
        if( !tabla_cache[pos_apuntada].bit_uso && tabla_cache[pos_apuntada].bit_mod) {
            pos_retorno = pos_apuntada;
            victima_encontrada = true;
        } else {
            tabla_cache[pos_apuntada].bit_uso = false;
        }

        tabla_cache[pos_apuntada].bit_ptr = false;
        tabla_cache[puntero_siguiente(pos_apuntada)].bit_ptr = true;
        pos_apuntada = cache_entrada_apuntada(tabla_cache);
        
        if( registro_vuelta == pos_apuntada ) {
            vuelta_completa = true;
        }
    }
    return pos_retorno;
}