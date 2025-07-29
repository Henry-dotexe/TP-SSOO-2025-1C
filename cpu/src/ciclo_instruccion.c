#include "../include/cpu.h"

// FETCH: pide la instrucción a MEMORIA usando el PC
t_list* fetch() {
    op_code cod_op;

    solicitar_instruccion_a_memoria();

    if (recv(fd_memoria, &cod_op, sizeof(op_code), MSG_WAITALL) != SOLICITUD_INSTRUCCION) {
        log_warning(logger, "Memoria no envio una INSTRUCCION: %d", LOG_LEVEL_WARNING);
    }

    t_list* lista_instruccion = recibir_paquete(fd_memoria);

    return lista_instruccion;
}

// DECODE: interpreta el contenido del paquete como una instrucción
t_instruccion* decode(t_list* lista_instruccion) {
    char* tipo_instruccion = (char*) list_get(lista_instruccion, 0);
    t_instruccion* instruccion = malloc(sizeof(t_instruccion));

    instruccion->arg1 = list_get(lista_instruccion, 1);
    instruccion->arg2 = list_get(lista_instruccion, 2);
    instruccion->requiere_traduccion = false;

    if (strcmp(tipo_instruccion, "NOOP") == 0) {
        instruccion->tipo = NOOP;
        //arg1 -> NULL
        //arg2 -> NULL

    } else if (strcmp(tipo_instruccion, "WRITE") == 0) {
        instruccion->tipo = WRITE;
        //arg1 -> direccion_logica
        //arg2 -> datos
        instruccion->requiere_traduccion = true;

    } else if (strcmp(tipo_instruccion, "READ") == 0) {
        instruccion->tipo = READ;
        //arg1 -> direccion_logica
        //arg2 -> tamanio
        instruccion->requiere_traduccion = true;

    } else if (strcmp(tipo_instruccion, "GOTO") == 0) {
        instruccion->tipo = GOTO;
        //arg1 -> valor
        //arg2 -> NULL

    } else if (strcmp(tipo_instruccion, "IO") == 0) {
        instruccion->tipo = SYSCALL_IO;
        //arg1 -> dispositivo
        //arg2 -> tiempo

    } else if (strcmp(tipo_instruccion, "INIT_PROC") == 0) {
        instruccion->tipo = SYSCALL_INIT_PROC;
        //arg1 -> archivo_instrucciones
        //arg2 -> tamanio

    } else if (strcmp(tipo_instruccion, "DUMP_MEMORY") == 0) {
        instruccion->tipo = SYSCALL_DUMP_MEMORY;
        //arg1 -> NULL
        //arg2 -> NULL

    } else if (strcmp(tipo_instruccion, "EXIT") == 0) {
        instruccion->tipo = SYSCALL_EXIT;
        //arg1 -> NULL
        //arg2 -> NULL

    } else {
        instruccion->tipo = INSTRUCCION_INVALIDA;
    }

    return instruccion;
}

// EXECUTE: realiza la acción correspondiente a la instrucción
void execute_ReadOrWrite(t_instruccion* instruccion, int tamanio_pagina, int cantidad_niveles, int entradas_por_tabla, t_cache_entrada* tabla_cache, t_tlb_entrada* tabla_tlb) {
    int numero_pagina = calcular_numero_pagina(instruccion, tamanio_pagina);
    int desplazamiento = calcular_desplazamiento(instruccion, tamanio_pagina);
    
    if (cache_entrada_hit(tabla_cache, numero_pagina)) {
        log_info(logger, "PID: %d - Cache Hit - Pagina: %d", PID, numero_pagina);
        t_cache_entrada* cache_entrada = cache_entrada_econtrar_por_numero_pagina(tabla_cache, numero_pagina);

        switch (instruccion->tipo) {
            case WRITE: 
                char* contenido_a_escribir = obtener_contenido_a_escribir(cache_entrada->contenido, (char*) instruccion->arg2, desplazamiento);
                strncpy(cache_entrada->contenido, contenido_a_escribir, sizeof(cache_entrada->contenido));

                cache_entrada->bit_mod = true;
                cache_entrada->bit_uso = true;
                log_debug(logger, "PID: %d - Acción: WRITE - Valor: %s", PID, (char*) instruccion->arg2);
                log_debug(logger, "PID: %d - Se escribe: %s", PID, contenido_a_escribir);
            break;

            default: // case READ
                char* contenido_a_leer = obtener_contenido_a_leer(cache_entrada->contenido, *(int*) instruccion->arg2, desplazamiento);
                
                cache_entrada->bit_uso = true;
                log_debug(logger, "PID: %d - Acción: READ - Valor: %s", PID, contenido_a_leer);
            break;
        }
    } else {
        int direccion_fisica;
        int marco;
        char contenido[65];
        
        if (cache_habilitada()) { // Si llegó acá hubo CACHE MISS
            log_info(logger, "PID: %d - Cache Miss - Pagina: %d", PID, numero_pagina);
        }

        marco = obtener_marco(tabla_tlb, numero_pagina, cantidad_niveles, entradas_por_tabla);
        direccion_fisica = mmu(marco, tamanio_pagina, desplazamiento);

        /* Se le consulta a Memoria el contenido que apunta la direccion_fisica */
        send(fd_memoria, &direccion_fisica, sizeof(direccion_fisica), 0);
        recv(fd_memoria, &contenido, tamanio_pagina, MSG_WAITALL);
        
        if (cache_habilitada()) { // Maneja el CACHE MISS
            int pos = cache_entrada_pos_a_reemplazar(tabla_cache);
            
            if( tabla_cache[pos].bit_mod ) {
                actualizar_cache_entrada_en_memoria(&tabla_cache[pos], direccion_fisica);
                log_info(logger, "PID: %d - Memory Update - Página: %d - Frame: %d", PID, numero_pagina, marco);
            }

            /* Se modifica el contenido segun arg2 de instruccion, para escribirlo en cache */
            if (instruccion->tipo == WRITE) {
                char* contenido_a_escribir = obtener_contenido_a_escribir(contenido, (char*) instruccion->arg2, desplazamiento);
                strncpy(contenido, contenido_a_escribir, sizeof(contenido));

                log_debug(logger, "PID: %d - Acción: WRITE - Valor: %s", PID, (char*) instruccion->arg2);
                log_debug(logger, "PID: %d - Se escribe: %s", PID, contenido_a_escribir);
            }

            log_info(logger, "PID: %d - Cache Add - Pagina: %d", PID, numero_pagina);
            cache_entrada_reemplazar(tabla_cache, numero_pagina, contenido, instruccion->tipo, pos);
        } else {
            /* escribir en memoria */
            if (instruccion->tipo == WRITE) {
                send(fd_memoria, &direccion_fisica, sizeof(direccion_fisica), 0);
                send(fd_memoria, &instruccion->arg2, tamanio_pagina, 0);

                log_info(logger, "PID: %d - Acción: WRITE - Dirección Física: %d - Valor: %s", PID, direccion_fisica, (char*) instruccion->arg2);
            }
        }
        
        /* leer contenido de memoria */
        if (instruccion->tipo == READ) {
            char* contenido_a_leer = obtener_contenido_a_leer(contenido, *(int*) instruccion->arg2, desplazamiento);

            log_info(logger, "PID: %d - Acción: READ - Dirección Física: %d - Valor: %s", PID, direccion_fisica, contenido_a_leer);
        }
    }
}

void execute(t_instruccion* instruccion) {
    switch (instruccion->tipo) {
        case NOOP:
            log_info(logger,  "## PID: %d - Ejecutando: NOOP", PID);
            // sleep(1);
            PC++;
            break;

        case GOTO:
            log_info(logger, "## PID: %d - Ejecutando: GOTO - %d", PID, *(int*)instruccion->arg1);
            PC = *(int*) instruccion->arg1;
            break;

        case SYSCALL_IO: 
            log_info(logger, "## PID: %d - Ejecutando: IO - %s, %d", PID, (char*)instruccion->arg1, *(int*)instruccion->arg2);
            enviar_syscall_kernel(instruccion);
            PC++;
            break;

        case SYSCALL_INIT_PROC: 
            log_info(logger, "## PID: %d - Ejecutando: INIT_PROC - %s, %d", PID, (char*)instruccion->arg1, *(int*)instruccion->arg2);
            enviar_syscall_kernel(instruccion);
            PC++;
            break;

        case SYSCALL_DUMP_MEMORY:
            log_info(logger, "## PID: %d - Ejecutando: DUMP_MEMORY", PID);
            enviar_syscall_kernel(instruccion);
            PC++;
            break;

        case SYSCALL_EXIT: 
            log_info(logger, "## PID: %d - Ejecutando: EXIT", PID);
            enviar_syscall_kernel(instruccion);
            PC++;
            break;

        default:
            log_warning(logger, "[EXECUTE] Instrucción inválida");
            PC++;
            break;
    }
}

// CHECK_INTERRUPT: atiende fd_interrupt de Kernel:
bool check_interrupt() {
    int hay_interrupcion = -1;
    recv(fd_kernel_interrupt, &hay_interrupcion, sizeof(int), MSG_DONTWAIT);
    return hay_interrupcion != -1;
}
