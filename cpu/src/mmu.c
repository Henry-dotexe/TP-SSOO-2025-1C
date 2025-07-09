#include "../include/mmu.h"
#include "../include/cpu.h"
#include <math.h>
#include <stdlib.h>

/* TODO: reconstruir la MMU desde cero. No vamos a usar malloc y armar la mmu acá, eso está en memoria.
la MMU va armarse como un array de tamaño CANTIDAD_DE_NIVELES + 1 de la forma
    
    [entrada_nivel_1 | entrada_nivel_2 | … | entrada_nivel_X | desplazamiento]

en donde (con una función) vamos a señalizar los valores de entrada de cada nivel y el offset con las funciones

    nro_página = floor(dirección_lógica / tamaño_página)
    entrada_nivel_X = floor(nro_página  / cant_entradas_tabla ^ (N - X)) % cant_entradas_tabla
    desplazamiento = dirección_lógica % tamaño_página

esto es con lo que traducimos a direción física y le preguntamos a memoria lo que necesitamos (creo).

también vamos a inicializar la TLB como un array de 2 casillas [pagina | marco] y la cantidad de posiciones
indicadas por config. Esto incluye luego agregar busquedas, tlbhit, tlbmiss, ir agregando valores de la mmu a la tlb 
y vaciar el array con cada cambio de proceso.
*/

static t_mmu* mmu_inicial = NULL;

void inicializar_mmu(void) {
    mmu_inicial = malloc(sizeof(t_mmu));
    recv(fd_memoria, &tamanio_pagina,    sizeof(int), MSG_WAITALL); // recibe tamanio de pagina de memoria -> valores_memoria.tam_pagina
    recv(fd_memoria, &entradas_por_tabla, sizeof(int), MSG_WAITALL); // recibe entradas por tabla de memoria -> valores_memoria.entradas_por_tabla
    recv(fd_memoria, &cantidad_niveles,  sizeof(int), MSG_WAITALL); // recibe cantidad_niveles de memoria -> valores_memoria.cantidad_niveles

    mmu_inicial->cantidad_niveles = cantidad_niveles;
    mmu_inicial->entradas_por_tabla = entradas_por_tabla;
    mmu_inicial->tamanio_pagina = tamanio_pagina;
    
    // Inicializar valores desde la configuracion
    
    // Inicializar TLB
    mmu_inicial->tlb = malloc(sizeof(t_tlb));
    mmu_inicial->tlb->algoritmo_reemplazo = strdup(valores_cpu.reemplazo_tlb); //strdup se usa xq es un char puntero y si se libera memoria queda indefinido si no se hace una copia
    mmu_inicial->tlb->cantidad_entradas = valores_cpu.entradas_tlb;
    mmu_inicial->tlb->entradas = malloc(sizeof(t_entrada_tlb) * mmu_inicial->tlb->cantidad_entradas); // reserva para el array de entradas
    

    // TODO inicializar valores
    
}

void terminar_mmu(void) {
    if (mmu_inicial != NULL) {
        if (mmu_inicial->tlb) {
            free(mmu_inicial->tlb->entradas);
            free(mmu_inicial->tlb->algoritmo_reemplazo);
            free(mmu_inicial->tlb);
        }
        free(mmu_inicial);
        mmu_inicial = NULL;
    }
}

void liberar_tabla(t_tpm tabla, int cantidad_entradas) {
    if (tabla.entradas && tabla.nivel_actual > 1) {
        for (int i = 0; i < cantidad_entradas; i++) {
            liberar_tabla(tabla.entradas[i], cantidad_entradas);
        }
        free(tabla.entradas);
    }
}



int traducir_mmu(char* tok_direccion_logica) {
    int direccion_logica = atoi(tok_direccion_logica);

    // Calcular numero de pagina
    int nro_pagina = floor(direccion_logica / mmu_inicial->tamanio_pagina);
    
    // Calcular desplazamiento
    int desplazamiento = direccion_logica % mmu_inicial->tamanio_pagina;
    
    // TODO: Implementar busqueda en TLB
    int marco = buscar_en_tlb(nro_pagina, PID);
    
    if (marco == -1) {
    // TODO: Insertar la busqueda en el MMU y su adicion a el TLB
    reemplazar_en_tlb(nro_pagina, marco, PID);
    }
    // TODO: Implementar traduccion multinivel

}

static int buscar_en_tlb(int pagina, int pid)
{
    t_tlb* tlb = mmu_inicial->tlb;

    for (int i = 0; i < tlb->cantidad_entradas; i++)
    {
        t_entrada_tlb entrada = tlb->entradas[i];

        if (entrada.valido              && 
            entrada.pagina  == pagina   && 
            entrada.pid     == pid          )
        {
            log_info(logger, "PID: %d - TLB HIT - Pagina : %d", pid, pagina);
            return entrada.marco;
        }
    }

    log_info(logger, "PID: %d - TLB MISS - Pagina : %d", pid, pagina);
    return -1;
}

void reemplazar_en_tlb(int pagina, int marco, int pid) {
    t_tlb *tlb = mmu_inicial->tlb;
    int reemplazo = 0;


    for (int i = 0; i < tlb->cantidad_entradas; i++) { // si hay una entrada invalida traduce la direccion en esa
        if (!tlb->entradas[i].valido) {
            reemplazo = i;
            break;
        }
    }

    /*
    pagina / marco 1
    pagina / marco 2
    pagina / marco 3
    [ invalido ]
    pagina / marco 5
    pagina / marco 6
    */
    
    if (tlb->entradas[reemplazo].valido) { // si todas las entradas son validas reemplza la que hace mas tiempo no se usa
        if (strcmp(tlb->algoritmo_reemplazo, "LRU") == 0) {
            time_t min = tlb->entradas[0].ultimo_acceso;
            for (int i = 1; i < tlb->cantidad_entradas; i++) {
                if (tlb->entradas[i].ultimo_acceso < min) {
                    min = tlb->entradas[i].ultimo_acceso;
                    reemplazo = i;
                }
            }
        }
        else {
            if(strcmp(tlb->algoritmo_reemplazo, "FIFO") == 0) {
                for (int i = 0; i < tlb->cantidad_entradas - 1 ; i++) {
                    tlb->entradas[i].pagina        = tlb->entradas[i + 1].pagina;
                    tlb->entradas[i].marco         = tlb->entradas[i + 1].marco ;
                    tlb->entradas[i].pid           = tlb->entradas[i + 1].pid;
                    tlb->entradas[i].valido        = tlb->entradas[i + 1].valido;
                    tlb->entradas[i].ultimo_acceso = tlb->entradas[i + 1].ultimo_acceso;
                }
                reemplazo = tlb->cantidad_entradas - 1;
            }
        }
    }

    // 3. Reemplaza la entrada seleccionada con los nuevos datos
    tlb->entradas[reemplazo].pagina = pagina;
    tlb->entradas[reemplazo].marco = marco;
    tlb->entradas[reemplazo].pid = pid;
    tlb->entradas[reemplazo].valido = true;
    tlb->entradas[reemplazo].ultimo_acceso = time(NULL);
}

/*
t_tpm inicializar_tabla(int cantidad_entradas, int cantidad_niveles) {
    t_tpm tabla[mmu_inicial->cant_entradas_tabla];
    for (int i = 0; i < cantidad_entradas; i++) {
        tabla.entradas[i] = inicializar_tabla(cantidad_entradas, cantidad_niveles - 1);
    }
}
*/

t_tpm inicializar_tabla(int cantidad_entradas, int cantidad_niveles) {
    t_tpm tabla;
    tabla.nivel_actual = cantidad_niveles;
    tabla.entrada_nivel = -1;

    if (cantidad_niveles > 1) {
        tabla.entradas = malloc(sizeof(t_tpm) * cantidad_entradas);
        for (int i = 0; i < cantidad_entradas; i++) {
            tabla.entradas[i] = inicializar_tabla(cantidad_entradas, cantidad_niveles - 1);
            tabla.entradas[i].entrada_nivel = i;
        }
    } else {
        tabla.entradas = NULL; // En el último nivel ya no hay subtablas
    }

    return tabla;
}
