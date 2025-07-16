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
            temporal.destroy(tabla_tlb[i].condicion_reemplazo);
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
