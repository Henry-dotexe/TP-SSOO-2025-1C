#include "../include/cpu.h"
#include "../include/mmu.h"
#include "../include/declaraciones.h"
#include "../include/cache.h"
#include "../include/tlb.h"

int main(int argc, char* argv[]) {

    /*
    TODO: 
    -   rehacer mmu y tlb.
    -   recibir cant_niveles y tam_pagina de memoria
    -   terminar de configurar recepción de instrucciones de parte de memoria.
    -   hacer que la lectura de instrucciones sea más agnóstica del contenido:
            (no esperar que reciba un int y un char después de cierta instrucción, sino esperar que reciba x cantidad
            de argumentos tras una instrucción, y confiar que van a estar bien tipados. esto nos va a dejar separar
            Decode y Execute correctamente en 2 funciones distintas.)
    -   armar el cache de páginas.
    -   terminar los logs.

    - chequear tratamiento de recepcion de paquetes de memoria en el ciclo de instruccion (utilizar las funciones de init.c)
    */
    
    //----------------------------------- INICIO ----------------------------------------//
    int identificador = atoi(argv[1]);
    cargar_configuracion("../cpu.config");

    char* path_log; 
    char* descripcion_log;
    sprintf(path_log, "../log_cpu_%d.log", identificador); // concatena texto y numeros
    sprintf(descripcion_log, "Modulo CPU %d", identificador); // concatena texto y numeros
    logger = iniciar_logger(path_log, descripcion_log, valores_cpu.log_level);

    t_tlb_entrada*   tabla_tlb   = tabla_tlb_inicializar();
    t_cache_entrada* tabla_cache = tabla_cache_inicializar();

    //----------------------------------- CONEXIONES -----------------------------------//
    // CPU como cliente
    fd_memoria = crear_conexion(valores_cpu.ip_memoria, valores_cpu.puerto_memoria, logger, "MEMORIA");
    handshake(fd_memoria, identificador, logger);

    fd_kernel_dispatch = crear_conexion(valores_cpu.ip_kernel, valores_cpu.puerto_kernel_dispatch, logger, "KERNEL");
    handshake(fd_kernel_dispatch, identificador, logger);
    
    //send(fd_kernel_dispatch, &identificador, sizeof(int), 0); // Envio el id de la CPU al kernel

    fd_kernel_interrupt = crear_conexion(valores_cpu.ip_kernel, valores_cpu.puerto_kernel_interrupt, logger, "KERNEL");
    handshake(fd_kernel_interrupt, identificador, logger);
    
    /* PID Y PC ESTAN DEFINIDAS GLOBALMENTE */

    int cantidad_niveles; //placeholder
    int tamanio_pagina; //placeholder
    int entradas_por_tabla; //placeholder
    recv(fd_memoria, &tamanio_pagina, sizeof(int), MSG_WAITALL);
    recv(fd_memoria, &cantidad_niveles, sizeof(int), MSG_WAITALL);
    recv(fd_memoria, &entradas_por_tabla, sizeof(int), MSG_WAITALL);

    // CICLO DE INSTRUCCION - INICIO
    while(1) {
        // CHECK INTERRUPT - INICIO
        if (check_interrupt()) {
            log_info(logger, "## Llega interrupción al puerto Interrupt");
            enviar_contexto_a_kernel(PID, PC);
            continue;
        }
	    // CHECK INTERRUPT - FIN

        recv(fd_kernel_dispatch, &PID, sizeof(int32_t), MSG_WAITALL);
        recv(fd_kernel_dispatch, &PC, sizeof(int32_t), MSG_WAITALL);

        // FETCH - INICIO 
        log_info(logger, "## PID: %d - FETCH - PC: %d", PID, PC);
        t_list* lista_instruccion = fetch();
        // FETCH - FIN 
        

        // DECODE - INICIO 
        t_instruccion* instruccion = decode(lista_instruccion);
        // DECODE - FIN 

        // EXECUTE - INICIO 
        if (instruccion->requiere_traduccion) {
            log_debug(logger, "[EXECUTE] Requiere traducción de dirección lógica a física");
            
            if (instruccion->tipo == WRITE) {
                log_info(logger, "## PID: %d - Ejecutando: WRITE - %d, %s", PID, instruccion->arg1, instruccion->arg2);
            } else {
                log_info(logger, "## PID: %d - Ejecutando: READ - %d, %d", PID, instruccion->arg1, instruccion->arg2);
            }
            execute_ReadOrWrite(instruccion, tamanio_pagina, cantidad_niveles, entradas_por_tabla, tabla_cache, tabla_tlb);
        }
        execute(instruccion);
        // EXECUTE - FIN

        list_destroy_and_destroy_elements(lista_instruccion, free);
    }
    // CICLO DE INSTRUCCION - FIN


    /* Fin de programa */
    int conexiones[] = {fd_memoria,fd_kernel_dispatch,fd_kernel_interrupt, -1}; //-1 es valor de corte
	terminar_programa(conexiones, logger, config);

    return 0;
} 
/// ---------------------------------------------------------------------------------------------------------------- ///
/// ------------------------------------------------ FIN DEL MAIN -------------------------------------------------- ///
/// ---------------------------------------------------------------------------------------------------------------- ///

/// ----- Cargar configuracion ------ ///
void cargar_configuracion(char* path) { 
    config = config_create(path); //Leo el archivo de configuracion

    if (config == NULL) {
        perror("Archivo de configuracion de cpu no encontrado \n"); 
        exit(EXIT_FAILURE);
    }

    valores_cpu.ip_memoria              = config_get_string_value(config,"IP_MEMORIA");
    valores_cpu.puerto_memoria          = config_get_string_value(config,"PUERTO_MEMORIA");
    valores_cpu.ip_kernel               = config_get_string_value(config,"IP_KERNEL");
    valores_cpu.puerto_kernel_dispatch  = config_get_string_value(config,"PUERTO_KERNEL_DISPATCH");
    valores_cpu.puerto_kernel_interrupt = config_get_string_value(config,"PUERTO_KERNEL_INTERRUPT");
    valores_cpu.entradas_tlb            = config_get_int_value(config,"ENTRADAS_TLB");
    valores_cpu.reemplazo_tlb           = config_get_string_value(config,"REEMPLAZO_TLB");
    valores_cpu.entradas_cache          = config_get_int_value(config,"ENTRADAS_CACHE");
    valores_cpu.reemplazo_cache         = config_get_string_value(config,"REEMPLAZO_CACHE");
    valores_cpu.retardo_cache           = config_get_int_value(config,"RETARDO_CACHE");
    valores_cpu.log_level               = config_get_string_value(config,"LOG_LEVEL");
}

// CICLO DE INSTRUCCION - INICIO

// FETCH: pide la instrucción a MEMORIA usando el PC
t_list* fetch() {
    op_code cod_op;

    send(fd_memoria, &PC, sizeof(int32_t), 0);

    if (recv(fd_memoria, &cod_op, sizeof(op_code), MSG_WAITALL) != 4) {
        log_warning(logger, "Memoria no envio una INSTRUCCION", LOG_LEVEL_WARNING);
        return;
    }

    t_list* lista_instruccion = recibir_paquete(fd_memoria);

    return lista_instruccion;
}

// DECODE: interpreta el contenido del paquete como una instrucción
t_instruccion* decode(t_list* lista_instruccion) {
    char* comando = (char*) list_get(lista_instruccion, 0);
    t_instruccion* instruccion = malloc(sizeof(t_instruccion));

    instruccion->arg1 = list_get(lista_instruccion, 1);
    instruccion->arg2 = ist_get(lista_instruccion, 2);
    instruccion->requiere_traduccion = false;

    if (strcmp(comando, "NOOP") == 0) {
        instruccion->tipo = NOOP;
        //arg1 -> NULL
        //arg2 -> NULL

    } else if (strcmp(comando, "WRITE") == 0) {
        instruccion->tipo = WRITE;
        //arg1 -> direccion_logica
        //arg2 -> datos
        instruccion->requiere_traduccion = true;

    } else if (strcmp(comando, "READ") == 0) {
        instruccion->tipo = READ;
        //arg1 -> direccion_logica
        //arg2 -> tamanio
        instruccion->requiere_traduccion = true;

    } else if (strcmp(comando, "GOTO") == 0) {
        instruccion->tipo = GOTO;
        //arg1 -> valor
        //arg2 -> NULL

    } else if (strcmp(comando, "IO") == 0) {
        instruccion->tipo = IO;
        //arg1 -> dispositivo
        //arg2 -> tiempo

    } else if (strcmp(comando, "INIT_PROC") == 0) {
        instruccion->tipo = INIT_PROC;
        //arg1 -> archivo_instrucciones
        //arg2 -> tamanio

    } else if (strcmp(comando, "DUMP_MEMORY") == 0) {
        instruccion->tipo = DUMP_MEMORY;
        //arg1 -> NULL
        //arg2 -> NULL

    } else if (strcmp(comando, "EXIT") == 0) {
        instruccion->tipo = EXIT;
        //arg1 -> NULL
        //arg2 -> NULL

    } else {
        instruccion->tipo = INSTRUCCION_INVALIDA;
    }

    return instruccion;
}

// EXECUTE: realiza la acción correspondiente a la instrucción
/*
void execute_WriteOrRead(t_instruccion* instruccion, int* PC, int direccion_fisica) {
    switch (instruccion->tipo) {
        // TODO: REALIZAR INSTRUCCION
        case WRITE: // int direccion_logica // char* datos
            log_info(logger, "## PID: %d - Ejecutando: WRITE - %d, %s", PID, instruccion->arg2, instruccion->arg1);
            (*PC)++;
            break;      //    arg1                arg2  
        // TODO: REALIZAR INSTRUCCION
        case READ: // int direccion_logica // int tamanio
            log_info(logger, "## PID: %d - Ejecutando: READ - %d, %d", PID, instruccion->arg2, instruccion->arg1);
            (*PC)++;
            break;
        default:
            log_warning(logger, "[EXECUTE] Instrucción inválida");
            (*PC)++;
            break;
    }
}
*/

void execute(t_instruccion* instruccion) {
    switch (instruccion->tipo) {
        case NOOP:
            log_info(logger,  "## PID: %d - Ejecutando: NOOP", PID);
            // sleep(1);
            PC++;
            break;

        case GOTO:
            log_info(logger, "## PID: %d - Ejecutando: GOTO - %d", PID, instruccion->arg1);
            PC = *(int32_t*) instruccion->arg1;
            break;

        case IO: 
            log_info(logger, "## PID: %d - Ejecutando: IO - %s, %d", PID, instruccion->arg1, instruccion->arg2);
            syscall(instruccion);
            PC++;
            break;

        case INIT_PROC: 
            log_info(logger, "## PID: %d - Ejecutando: INIT_PROC - %s, %d", PID, instruccion->arg1, instruccion->arg2);
            syscall(instruccion);
            PC++;
            break;

        case DUMP_MEMORY:
            log_info(logger, "## PID: %d - Ejecutando: DUMP_MEMORY", PID);
            syscall(instruccion);
            PC++;
            break;

        case EXIT: 
            log_info(logger, "## PID: %d - Ejecutando: EXIT", PID);
            syscall(instruccion);
            PC++;
            break;

        default:
            log_warning(logger, "[EXECUTE] Instrucción inválida");
            PC++;
            break;
    }
}

syscall(t_instruccion* instruccion) {
    t_paquete* p_syscall = crear_paquete(instruccion->tipo);
    
    agregar_a_paquete(p_syscall, PID, sizeof(int32_t));
    agregar_a_paquete(p_syscall, instruccion->arg1, sizeof(instruccion->arg1));
    agregar_a_paquete(p_syscall, instruccion->arg2, sizeof(instruccion->arg2));

    serializar_paquete(p_syscall, sizeof(p_syscall));
    enviar_paquete(p_syscall, fd_kernel_dispatch);

    eliminar_paquete(p_syscall);
}

// CHECK_INTERRUPT: atiende fd_interrupt de Kernel:
    // Verifica si hay interrupción pendiente
bool check_interrupt() {
    int hay_interrupcion = 0;
    recv(fd_kernel_interrupt, &hay_interrupcion, sizeof(int), MSG_DONTWAIT);
    return hay_interrupcion;
}
    // Enviar contexto al kernel por interrupción
void enviar_contexto_a_kernel(int PID, int PC) {
    send(fd_kernel_dispatch, &PID, sizeof(int), 0);
    send(fd_kernel_dispatch, &PC, sizeof(int), 0);
}
// CICLO DE INSTRUCCION - FIN

/* 
BORRAR DESDE ACA

// Funciones MMU
int consultar_tlb(int nro_pagina) {
    for (int i = 0; i < entradas_tlb; i++) {
        if (tlb[i].pagina == pagina) {
            if (strcmp(algoritmo_tlb, "LRU") == 0)
                tlb[i].ultima_entrada = get_timestamp();
            return tlb[i].marco;
        }
    }
    return -1;
}

consultar_tablas_paginacion(int fd_memoria, int nro_pagina) {
    int marco;

    for (int nivel = 1; nivel <= cantidad_niveles; nivel++) {
        int entrada_nivel = (nro_pagina / (int)pow(entradas_por_tabla, cantidad_niveles - nivel)) % entradas_por_tabla;
        send(fd_memoria, &entrada_nivel, sizeof(int), 0);
    }
    recv(fd_memoria, &marco, sizeof(int), MSG_WAITALL);

    return marco;
}

void agregar_a_tlb(int nro_pagina, int marco) {
    for (int i = 0; i < entradas_tlb; i++) {
        if (tlb[i].pagina == -1) {
            tlb[i].pagina = pagina;
            tlb[i].marco = marco;
            tlb[i].ultima_entrada = get_timestamp();
            return;
    }
}

int traducir_direccion_logica(int direccion_logica, int tamanio_pagina ,int fd_memoria) {
    int nro_pagina = direccion_logica / tamanio_pagina;
    int desplazamiento = direccion_logica % tamanio_pagina;

    int marco = consultar_tlb(nro_pagina);

    if (marco != -1) {
        log_info(logger, "[TLB HIT] Página %d → Marco %d", nro_pagina, marco);
    } else {
        log_info(logger, "[TLB MISS] Página %d", nro_pagina);
        marco = consultar_tablas_paginacion(fd_memoria, nro_pagina);
        agregar_a_tlb(nro_pagina, marco);
    }

    return marco * tamanio_pagina + desplazamiento;
}

BORAR HASTA ACA
*/

/*
int recorrer_mmu(int direccion_logica) {
    int numero_pagina   = floor(direccion_logica / tamanio_pagina);
    int desplazamiento  = direccion_logica % tamanio_pagina;
    int direccion_fisica = 0;

    for(int x = 0; x < cantidad_niveles; x++) {
        int entrada_nivel_X = floor(numero_pagina / cantidad_entradas ^ (cantidad_niveles - x)) % cantidad_entradas;
        mmu[x]= entrada_nivel_X;
        desplazamiento = desplazamiento % cantidad entradas;
    }

    return direccion_fisica;
}
*/



int find_entrada(int numero_pagina, t_cache_entrada* tabla_cache) {
    int pos = -1;

    for(int i = 0; i < valores_cpu.entradas_cache; i++) {
        t_cache_entrada entrada_cache = tabla_cache[i];
        if(entrada_cache.pagina == numero_pagina) {
            pos = i;
            log_info(logger, "PID: %d - Cache Hit - Pagina: %d", PID, numero_pagina);
        }
    }
    return pos;
}

t_cache_entrada* get_entrada(int numero_pagina, t_cache_entrada* tabla_cache) {
    int pos = find_entrada(numero_pagina, tabla_cache);
    return &tabla_cache[pos];
}

int entrada_desocupada(t_cache_entrada* tabla_cache) {
    int pos = -1;
    for( int i = 0; i < valores_cpu.entradas_cache; i++ ) {
        t_cache_entrada entrada_cache = tabla_cache[i];
        if( !entrada_cache.ocupada ) {
            pos = i;
        }
    }
    return pos;
}

bool cache_llena(t_cache_entrada* tabla_cache) { return entrada_desocupada(tabla_cache) > 0; }

int entrada_apuntada(t_cache_entrada* tabla_cache) {
    int pos = 0;
    while(!tabla_cache[pos].ptr) {
        pos++;
    }
    return pos;
}

int paso_uno(t_cache_entrada* tabla_cache) {
    int pos_retorno = -1;

    int pos_apuntada = entrada_apuntada(tabla_cache);
    int registro_vuelta = pos_apuntada;

    bool vuelta_completa = false;
    bool victima_encontrada = false;
    
    while( !(vuelta_completa || victima_encontrada) ) {
        if( !tabla_cache[pos_apuntada].bit_uso && !tabla_cache[pos_apuntada].modificada) {
            pos_retorno = pos_apuntada;
            victima_encontrada = true;
        }

        tabla_cache[pos_apuntada].ptr = false;
        tabla_cache[puntero_siguiente(pos_apuntada)].ptr = true;
        pos_apuntada = entrada_apuntada(tabla_cache);
        
        if( registro_vuelta == pos_apuntada ) {
            vuelta_completa = true;
        }
    }
    return pos_retorno;
}

int paso_dos(t_cache_entrada* tabla_cache) {
    int pos_retorno = -1;

    int pos_apuntada = entrada_apuntada(tabla_cache);
    int registro_vuelta = pos_apuntada;

    bool vuelta_completa = false;
    bool victima_encontrada = false;
    
    while( !(vuelta_completa || victima_encontrada) ) {
        if( !tabla_cache[pos_apuntada].bit_uso && tabla_cache[pos_apuntada].modificada) {
            pos_retorno = pos_apuntada;
            victima_encontrada = true;
        } else {
            tabla_cache[pos_apuntada].bit_uso = false;
        }

        tabla_cache[pos_apuntada].ptr = false;
        tabla_cache[puntero_siguiente(pos_apuntada)].ptr = true;
        pos_apuntada = entrada_apuntada(tabla_cache);
        
        if( registro_vuelta == pos_apuntada ) {
            vuelta_completa = true;
        }
    }
    return pos_retorno;
}

int entrada_a_reemplazar(t_cache_entrada* tabla_cache) {
    int pos_retorno;
    if( strcmp(valores_cpu.reemplazo_cache, "CLOCK") == 0 ) { // Algoritmo de reemplazo CLOCK
        int pos_apuntada = entrada_apuntada(tabla_cache);
        while( tabla_cache[pos_apuntada].bit_uso != 0 ) {
            tabla_cache[pos_apuntada].bit_uso = 0;
            tabla_cache[pos_apuntada].ptr = false;
            tabla_cache[puntero_siguiente(pos_apuntada)].ptr = true;
            pos_apuntada = entrada_apuntada(tabla_cache);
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

int find_entrada_a_reemplazar(t_cache_entrada* tabla_cache) {
    int pos = -1;
    if( cache_llena(tabla_cache) ) {
        pos = entrada_a_reemplazar(tabla_cache);
    } else {
        pos = entrada_desocupada(tabla_cache);
    }
    if( pos < 0 ) {
        log_warning(logger, "no encontro una victima de reemplazo", LOG_LEVEL_WARNING);
    }
    return pos;
}

void actualizar_entrada_en_memoria(int numero_pagina); //log_info(logger, "PID: %d - Memory Update - Página: %d - Frame: <FRAME_EN_MEMORIA_PRINCIPAL>", PID, numero_pagina);

void reemplazar_entrada(int pos, int numero_pagina, t_cache_entrada* tabla_cache) {
    if( tabla_cache[pos].modificada ) {
        actualizar_entrada_en_memoria(numero_pagina); // TODO
    }
    // TODO: algoritmos para obtener valores a reemplazar
    /*
    tabla_cache[pos].pagina = numero_pagina;
    tabla_cache[pos].contenido[0];
    tabla_cache[pos].modificada;
    tabla_cache[pos].bit_uso = true;
    tabla_cache[pos].ocupada = true;
    tabla_cache[pos].marco;
    tabla_cache[pos].ptr = false;
    tabla_cache[puntero_siguiente(pos)].ptr = true;
    */
    log_info(logger, "PID: %d - Cache Add - Pagina: %d", PID, numero_pagina);
}

/*
int execute_ReadOrWrite(t_instruccion* instruccion, int tamanio_pagina, int cantidad_niveles, t_cache_entrada* tabla_cache) {
    int direccion_logica = *(int*) instruccion->arg1;
    int numero_pagina  = floor(direccion_logica / tamanio_pagina);
    int desplazamiento = direccion_logica % tamanio_pagina;
    int direccion_fisica;

    if( cache_habilitada() ) {
        if( find_entrada(numero_pagina, tabla_cache) > 0 ) { // HIT Cache
            t_entrada_cache* entrada_cache = get_entrada(numero_pagina, tabla_cache);
            direccion_fisica = entrada_cache->marco * tamanio_pagina + desplazamiento;

            if ( instruccion->tipo == WRITE ) {
                strncpy(entrada_cache->contenido, instruccion->arg2, sizeof(entrada_cache->contenido));

                entrada_cache->modificada = true;
                entrada_cache->bit_uso = true;

                log_info(logger, "PID: %d - Acción: ESCRIBIR - Dirección Física: %d - Valor: %s", PID, direccion_fisica, instruccion->arg2);
            } else {
                char* lectura;
                int i = 0;
                while(i < instruccion->arg2) {
                    lectura[i] = entrada_cache->contenido[i];
                    i++;
                }
                lectura[i+1] = '\0';

                entrada_cache->bit_uso = true;

                log_info(logger, "PID: %d - Acción: LEER - Dirección Física: %d - Valor: %s", PID, direccion_fisica, lectura);
            }
        } else { // MISS Cache
            // TODO: el resto de Read y Write, funcionamiento de MMU
            log_info(logger, "PID: %d - Cache Miss - Pagina: %d", PID, numero_pagina);
            int pos = find_entrada_a_reemplazar(tabla_cache);
            reemplazar_entrada(pos, numero_pagina, tabla_cache);
        }
    } else {
        mmu();
    }
}
*/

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

int calcular_numero_pagina(t_instruccion* instruccion, int tamanio_pagina) {
    int direccion_logica = *(int*) instruccion->arg1;
    return floor(direccion_logica / tamanio_pagina);
}

int calcular_desplazamiento(t_instruccion* instruccion, int tamanio_pagina) {
    int direccion_logica = *(int*) instruccion->arg1;
    return direccion_logica % tamanio_pagina;
}

int execute_ReadOrWrite(t_instruccion* instruccion, int tamanio_pagina, int cantidad_niveles, int entradas_por_tabla, t_cache_entrada* tabla_cache, t_tlb_entrada* tabla_tlb) {
    int numero_pagina = calcular_numero_pagina(instruccion, tamanio_pagina);

    if (cache_entrada_hit(tabla_cache, numero_pagina)) {
        log_info(logger, "PID: %d - Cache Hit - Pagina: %d", PID, numero_pagina);
        t_cache_entrada* cache_entrada = cache_entrada_econtrar_por_numero_pagina(tabla_cache, numero_pagina);

        switch (instruccion->tipo) {
            case WRITE:
                char* contenido = (char*) instruccion->arg2;
                strncpy(cache_entrada->contenido, contenido, sizeof(cache_entrada->contenido) - 1);
                cache_entrada->contenido[63] = '\0'; // TODO: verificar si el contenido de una instruccion necesita el '\0'
                cache_entrada->bit_mod = true;
                cache_entrada->bit_uso = true;
                log_debug(logger, "PID: %d - Acción: ESCRIBIR - Valor: %s", PID, contenido);
            break;

            default: // case READ
                cache_entrada->bit_uso = true;
                log_debug(logger, "PID: %d - Acción: LEER - Valor: %s", PID, contenido);
            break;
        }
    } else {
        int desplazamiento = calcular_desplazamiento(instruccion, tamanio_pagina);
        int direccion_fisica;

        if (tlb_entrada_hit(tabla_tlb, numero_pagina)) {
            log_info(logger, "PID: %d - TLB HIT - Pagina: %d", PID, numero_pagina);
            t_tlb_entrada* tlb_entrada = tlb_entrada_econtrar_por_numero_pagina(tabla_tlb, numero_pagina);
            if (valores_cpu.reemplazo_tlb == "LRU") {
                temporal_destroy(tlb_entrada->condicion_reemplazo);
                tlb_entrada->condicion_reemplazo = temporal_create();
            }

            /* traducir direccion logica a fisica usando el marco de la tlb */
            direccion_fisica = tlb_entrada->marco * tamanio_pagina + desplazamiento;

        } else {
            /* Si llegó acá hay que obtener el marco consultandolo a Memoria */
            int marco = consultar_marco_a_memoria(numero_pagina, cantidad_niveles, entradas_por_tabla);
            direccion_fisica = marco * tamanio_pagina + desplazamiento;

            if (tlb_habilitada()) { // Si llegó acá hubo TLB MISS
                log_info(logger, "PID: %d - TLB MISS - Pagina: %d", PID, numero_pagina);
                int pos = tlb_entrada_pos_a_reemplazar(tabla_tlb);
                // t_tlb_entrada* tlb_entrada = crear
                // tlb_entrada_reemplazar(tabla_tlb, tlb_entrada, pos);
            }
        }

        if (cache_habilitada()) { // Si llegó acá hubo CACHE MISS
            log_info(logger, "PID: %d - Cache Miss - Pagina: %d", PID, numero_pagina);
            // int pos = cache_entrada_pos_a_reemplazar(tabla_cache);
            // t_cache_entrada* cache_entrada = crear
            // cache_entrada_reemplazar(tabla_cache, cache_entrada, pos);
        } else {
            /* actualizar_memoria */

        }
    }
}

int consultar_marco_a_memoria(int nro_pagina, int cantidad_niveles, int entradas_por_tabla) {
    int marco;

    for (int nivel = 1; nivel <= cantidad_niveles; nivel++) {
        int entrada_nivel = floor(nro_pagina / pow(entradas_por_tabla, cantidad_niveles - nivel)) % entradas_por_tabla;
        send(fd_memoria, &entrada_nivel, sizeof(int), 0);
    }
    recv(fd_memoria, &marco, sizeof(int), MSG_WAITALL);

    return marco;
}


/*
int traducir_direccion_logica(numero_pagina, desplazamiento, tamanio_pagina, cantidad_niveles){
    int direccion_fisica = 0;
    int marco = consultar_tlb(numero_pagina);

    if (marco != -1) {
        log_info(logger, "[TLB HIT] Página %d → Marco %d", numero_pagina, marco);
        direccion_fisica = marco * tamanio_pagina + desplazamiento;
    } else {
        log_info(logger, "[TLB MISS] Página %d", numero_pagina);
        marco = consultar_tablas_paginacion(fd_memoria, numero_pagina, cantidad_niveles);
        agregar_a_tlb(numero_pagina, marco);
        direccion_fisica = marco * tamanio_pagina + desplazamiento;
    }

    return direccion_fisica;
}

*/

int consultar_tlb(int nro_pagina) {
    for (int i = 0; i < valores_cpu.entradas_tlb; i++) {
        if (tlb[i].pagina == nro_pagina) {
            //if (strcmp(valores_cpu.reemplazo_tlb, "LRU") == 0) Realizar algoritmo de reemplazos
                // tlb[i].ultima_entrada = get_timestamp();
            return tlb[i].marco;
        }
    }
    return -1;
}

/*
Parametros por funcion 
NOOP: ninguno

WRITE:
    - int direccion_fisica
    - char* datos

READ:
    - int direccion_fisica
    - int tamanio

GOTO:
    - int valor

IO:
    - char* dispositivo
    - int   tiempo

INIT_PROC:
    - char* archivo_instrucciones
    - int tamanio

DUMP_MEMORY: ninguno

EXIT: ninguno
*/
