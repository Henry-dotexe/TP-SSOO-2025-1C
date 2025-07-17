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

// TODO: revisar como hacer para que la seleccion de la entrada mas antigua funcione,
// contando los milisegundos que corren durante la funcion
int tlb_entrada_reemplazo_algoritmo(t_tlb_entrada* tabla_tlb) {
    int64_t max = -1;

    for (int i = 0; i < valores_cpu.entradas_tlb; i++) {
        int64_t tiempo = temporal_gettime(tabla_tlb[i].condicion_reemplazo);
        if (max < tiempo) {
            max = tiempo;
        }
    }
    return -1;
}