#include "../include/tlb.h"

t_tlb_entrada* inicializar_tabla_tlb() {
    if (!cache_habilitada()) return NULL;
    
    t_tlb_entrada* tabla_tlb = malloc(sizeof(t_tlb_entrada) * valores_cpu.entradas_tlb);
    if (tabla_tlb == NULL) {
        perror("Error al reservar memoria para la TLB \n");
        exit(EXIT_FAILURE);
    }
    
    for (int i = 0; i < valores_cpu.entradas_tlb; i++) {
        tabla_tlb[i].pagina = -1;
        tabla_tlb[i].marco  = -1;
        tabla_tlb[i].condicion_reemplazo = NULL;
    }
    
    return tabla_tlb;
}

void tabla_tlb_destroy(t_tlb_entrada* tabla_tlb) {
    for (int i = 0; i < valores_cpu.entradas_tlb; i++) {
        if (tabla_tlb[i].condicion_reemplazo != NULL) {
            temporaldestroy(tabla_tlb[i].condicion_reemplazo);
        }
    }
    if (tabla_tlb != NULL) {
        free(tabla_tlb);
    }
}

bool tlb_entrada_hit(t_tlb_entrada* tabla_tlb, int numero_pagina) {
    return tlb_entrada_econtrar_por_numero_pagina(tabla_tlb, numero_pagina) != NULL;
}

t_tlb_entrada* tlb_entrada_econtrar_por_numero_pagina(t_tlb_entrada* tabla_tlb, int numero_pagina) {
    t_tlb_entrada* tlb_entrada = NULL;
    for (int i = 0; i < valores_cpu.entradas_tlb; i++ ) {
        if( tabla_tlb[i].pagina == numero_pagina ) {
            tlb_entrada = &tabla_tlb[i];
            break;
        }
    }
    return tlb_entrada;
}

bool tlb_habilitada() { 
    return valores_cpu.entradas_tlb > 0; 
}

bool tabla_tlb_llena(t_tlb_entrada* tabla_tlb) {    
    for (int i = 0; i < valores_cpu.entradas_tlb; i++) {
        if (tabla_tlb[i].pagina == -1) {
            return false;
        }
    }
    return true;
}

int tlb_entrada_pos_a_reemplazar(t_tlb_entrada* tabla_tlb) {
    int pos = -1;

    if( tabla_tlb_llena(tabla_tlb) ) {
        pos = tlb_entrada_reemplazo_algoritmo(tabla_tlb);
    } else {
        pos = tlb_entrada_reemplazo_desocupada(tabla_tlb);
    }
    return pos;       
}

int tlb_entrada_reemplazo_desocupada(t_tlb_entrada* tabla_tlb) {
    for (int i = 0; i < valores_cpu.entradas_tlb; i++) {
        if (tabla_tlb[i].pagina == -1) {
            return i;
        }
    }
    return -1; // No debería llegar aquí si se llama a esta función correctamente
}

// TODO: revisar si el tiempo de ejecución genera envejecimiento ficticio (tiempo de ejecicion insignificante)
int tlb_entrada_reemplazo_algoritmo(t_tlb_entrada* tabla_tlb) {
    int pos = -1;
    int64_t max = -1;
    for (int i = 0; i < valores_cpu.entradas_tlb; i++) {
        int64_t tiempo = temporal_gettime(tabla_tlb[i].condicion_reemplazo);
        if (max < tiempo) {
            pos = i;
            max = tiempo;
        }
    }
    return pos;
}

// Si el tiempo de ejecicion es significante probar con esta funcion
/*
int tlb_entrada_reemplazo_algoritmo(t_tlb_entrada* tabla_tlb) {
    struct timespec tiempo_actual;
    clock_gettime(CLOCK_MONOTONIC_RAW, &tiempo_actual);  // ← este es el "now" fijo

    int pos = -1;
    int64_t max = -1;

    for (int i = 0; i < valores_cpu.entradas_tlb; i++) {
        t_temporal* temporal = tabla_tlb[i].condicion_reemplazo;

        int64_t tiempo;
        if (temporal->status == TEMPORAL_STATUS_STOPPED) {
            tiempo = temporal->elapsed_ms;
        } else {
            tiempo = (tiempo_actual.tv_sec - temporal->current.tv_sec) * 1000
                   + (tiempo_actual.tv_nsec - temporal->current.tv_nsec) / 1000000
                   + temporal->elapsed_ms;
        }

        if (tiempo > max) {
            max = tiempo;
            pos = i;
        }
    }

    return pos;
}
*/

void tlb_entrada_reemplazar(t_tlb_entrada* tabla_tlb, int pagina, int marco, int pos) {
    if (tabla_tlb[pos].condicion_reemplazo != NULL) {
        temporal_destroy(tabla_tlb[pos].condicion_reemplazo);
    }

    tabla_tlb[pos].pagina              = pagina;
    tabla_tlb[pos].marco               = marco;
    tabla_tlb[pos].condicion_reemplazo = temporal_create();
}

