#include "../include/mmu.h"
#include "../include/cpu.h"
#include <math.h>
#include <stdlib.h>

static t_mmu* mmu_inicial = NULL;

void inicializar_mmu(void) {
    mmu_inicial = malloc(sizeof(t_mmu));
    
    // Inicializar valores desde la configuración
    
    // Inicializar TLB
    mmu_inicial->tlb = malloc(sizeof(t_tlb));
    // TODO inicializar valores
    
}

void terminar_mmu(void) { // Funcion inicial
    if (mmu_inicial != NULL) {
        free(mmu_inicial->tlb);
        free(mmu_inicial);
        mmu_inicial = NULL;
    }
}

int mmu(int direccion_logica) {
    // Calcular número de página
    int nro_pagina = floor(direccion_logica / mmu_inicial->tamanio_pagina);
    
    // Calcular desplazamiento
    int desplazamiento = direccion_logica % mmu_inicial->tamanio_pagina;
    
    // TODO: Implementar búsqueda en TLB
    buscar_en_tlb();
    
    // TODO: Implementar traducción multinivel
}

static int buscar_en_tlb(int pagina, int pid){
    //TODO
}