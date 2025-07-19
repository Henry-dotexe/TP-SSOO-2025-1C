#include "../include/cpu.h"
#include "../include/declaraciones.h"
#include "../include/cache.h"
#include "../include/tlb.h"

    /*
    TODO: 
    - Revisar las comunicaciones con los otros extremos (modulos)
    - Revisar los argumentos de las instrucciones que sean char* que memoria los envie con '\0' al final
    */

int main(int argc, char* argv[]) {
    /*----------------------------------- INICIO ----------------------------------------*/
    int identificador = atoi(argv[1]);
    cargar_configuracion("../cpu.config");

    char* path_log; 
    char* descripcion_log;
    sprintf(path_log, "../log_cpu_%d.log", identificador); // concatena texto y numeros
    sprintf(descripcion_log, "Modulo CPU %d", identificador); // concatena texto y numeros
    logger = iniciar_logger(path_log, descripcion_log, valores_cpu.log_level);

    t_tlb_entrada*   tabla_tlb   = tabla_tlb_inicializar();
    t_cache_entrada* tabla_cache = tabla_cache_inicializar();

    /*----------------------------------- CONEXIONES -----------------------------------*/
    // CPU como cliente
    fd_memoria = crear_conexion(valores_cpu.ip_memoria, valores_cpu.puerto_memoria, logger, "MEMORIA");
    handshake(fd_memoria, identificador, logger);

    fd_kernel_dispatch = crear_conexion(valores_cpu.ip_kernel, valores_cpu.puerto_kernel_dispatch, logger, "KERNEL");
    handshake(fd_kernel_dispatch, identificador, logger);

    fd_kernel_interrupt = crear_conexion(valores_cpu.ip_kernel, valores_cpu.puerto_kernel_interrupt, logger, "KERNEL");
    handshake(fd_kernel_interrupt, identificador, logger);
    
    /* PID Y PC ESTAN DEFINIDAS GLOBALMENTE */

    int cantidad_niveles; //placeholder
    int tamanio_pagina; //placeholder
    int entradas_por_tabla; //placeholder
    recv(fd_memoria, &tamanio_pagina, sizeof(int), MSG_WAITALL);
    recv(fd_memoria, &cantidad_niveles, sizeof(int), MSG_WAITALL);
    recv(fd_memoria, &entradas_por_tabla, sizeof(int), MSG_WAITALL);

    /* CICLO DE INSTRUCCION - INICIO */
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
    /* CICLO DE INSTRUCCION - FIN */

    /* Fin de programa */
    tabla_cache_destroy(tabla_cache, cantidad_niveles, entradas_por_tabla, tamanio_pagina);
    tabla_tlb_destroy(tabla_tlb);

    int conexiones[] = {fd_memoria, fd_kernel_dispatch, fd_kernel_interrupt, -1}; //-1 es valor de corte
	terminar_programa(conexiones, logger, config);

    return 0;
} 
/// ---------------------------------------------------------------------------------------------------------------- ///
/// ------------------------------------------------ FIN DEL MAIN -------------------------------------------------- ///
/// ---------------------------------------------------------------------------------------------------------------- ///


/* ----- Cargar configuracion ------ */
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

/* CICLO DE INSTRUCCION - INICIO */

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

char* obtener_contenido_a_escribir(char* contenido_viejo , char* contenido_nuevo, int desplazamiento) {
    char contenido_a_escribir[65];
    strncpy(contenido_a_escribir, contenido_viejo, sizeof(contenido_a_escribir));
    int i = 0;

    for (desplazamiento; desplazamiento < 64; desplazamiento++) {
        if (i < strlen(contenido_nuevo)) {
            contenido_a_escribir[desplazamiento] = contenido_nuevo[i];
            i++;
        } else {
            contenido_a_escribir[desplazamiento] = '\0';
        }
    }
    contenido_a_escribir[64] = '\0';

    return contenido_a_escribir;
}

char* obtener_contenido_a_leer(char* contenido, int tamanio, int desplazamiento) {
    char contenido_a_leer[65];
    for (int i = 0; i < 64; i++) {
        if (i < tamanio) {
            contenido_a_leer[i] = contenido[desplazamiento + i];
        } else {
            contenido_a_leer[i] = '\0';
        }
    }
    contenido_a_leer[64] = '\0';
    return contenido_a_leer;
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
        desplazamiento = mmu(marco, tamanio_pagina, desplazamiento);

        /* Se le consulta a Memoria el contenido que apunta la direccion_fisica */
        send(fd_memoria, &direccion_fisica, sizeof(int), 0);
        recv(fd_memoria, &contenido, tamanio_pagina, MSG_WAITALL);
        
        if (cache_habilitada()) { // Maneja el CACHE MISS
            int pos = cache_entrada_pos_a_reemplazar(tabla_cache);
            
            if( tabla_cache[pos].bit_mod ) {
                actualizar_cache_entrada_en_memoria(&tabla_cache[pos], direccion_fisica);
                log_info("PID: %d - Memory Update - Página: %d - Frame: %d", PID, numero_pagina, marco);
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
                send(fd_memoria, &direccion_fisica, sizeof(int), 0);
                send(fd_memoria, &instruccion->arg2, tamanio_pagina, 0);

                log_info("PID: %d - Acción: WRITE - Dirección Física: %d - Valor: %s", PID, direccion_fisica, (char*) instruccion->arg2);
            }
        }
        
        /* leer contenido de memoria */
        if (instruccion->tipo == READ) {
            char* contenido_a_leer = obtener_contenido_a_leer(contenido, *(int*) instruccion->arg2, desplazamiento);

            log_info("PID: %d - Acción: READ - Dirección Física: %d - Valor: %s", PID, direccion_fisica, contenido_a_leer);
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

// CHECK_INTERRUPT: atiende fd_interrupt de Kernel:
    // Verifica si hay interrupción pendiente
bool check_interrupt() {
    int hay_interrupcion = -1;
    recv(fd_kernel_interrupt, &hay_interrupcion, sizeof(int), MSG_DONTWAIT);
    return hay_interrupcion != -1;
}
    // Enviar contexto al kernel por interrupción
void enviar_contexto_a_kernel(int PID, int PC) {
    send(fd_kernel_dispatch, &PID, sizeof(int32_t), 0);
    send(fd_kernel_dispatch, &PC, sizeof(int32_t), 0);
}
/* CICLO DE INSTRUCCION - FIN */

// SYSCALL: envía la instrucción al Kernel para su procesamiento
void syscall(t_instruccion* instruccion) {
    t_paquete* p_syscall = crear_paquete(instruccion->tipo);
    
    agregar_a_paquete(p_syscall, PID, sizeof(int32_t));
    if (instruccion->tipo == IO || instruccion->tipo == DUMP_MEMORY) {
        agregar_a_paquete(p_syscall, PC, sizeof(int32_t));
    }
    agregar_a_paquete(p_syscall, instruccion->arg1, sizeof(instruccion->arg1));
    agregar_a_paquete(p_syscall, instruccion->arg2, sizeof(instruccion->arg2));

    serializar_paquete(p_syscall, sizeof(p_syscall));
    enviar_paquete(p_syscall, fd_kernel_dispatch);

    eliminar_paquete(p_syscall);
}

// CALCULAR_NUMERO_PAGINA: calcula el número de página a partir de la dirección lógica
int calcular_numero_pagina(t_instruccion* instruccion, int tamanio_pagina) {
    int direccion_logica = *(int*) instruccion->arg1;
    return floor(direccion_logica / tamanio_pagina);
}

// CALCULAR_DESPLAZAMIENTO: calcula el desplazamiento dentro de la página
int calcular_desplazamiento(t_instruccion* instruccion, int tamanio_pagina) {
    int direccion_logica = *(int*) instruccion->arg1;
    return direccion_logica % tamanio_pagina;
}

// CONSULTAR_MARCO_A_MEMORIA: consulta el marco correspondiente a la página en Memoria
int consultar_marco_a_memoria(int nro_pagina, int cantidad_niveles, int entradas_por_tabla) {
    int marco;

    for (int nivel = 1; nivel <= cantidad_niveles; nivel++) {
        int entrada_nivel = floor(nro_pagina / pow(entradas_por_tabla, cantidad_niveles - nivel)) % entradas_por_tabla;
        send(fd_memoria, &entrada_nivel, sizeof(int), 0);
    }
    recv(fd_memoria, &marco, sizeof(int), MSG_WAITALL);

    return marco;
}

// Funciones para obtener/calcular direccion fisica
// TODO: Revisar como consultar direcciones fisicas para actualizar las cache entradas (modificadas) en memoria
int obtener_marco(t_tlb_entrada* tabla_tlb, int numero_pagina, int cantidad_niveles, int entradas_por_tabla) {
    int marco;

    if (tlb_entrada_hit(tabla_tlb, numero_pagina)) {
        log_info(logger, "PID: %d - TLB HIT - Pagina: %d", PID, numero_pagina);
        t_tlb_entrada* tlb_entrada = tlb_entrada_econtrar_por_numero_pagina(tabla_tlb, numero_pagina);
        if (valores_cpu.reemplazo_tlb == "LRU") {
            temporal_destroy(tlb_entrada->condicion_reemplazo);
            tlb_entrada->condicion_reemplazo = temporal_create();
        }
        /* traducir direccion logica a fisica usando el marco de la TLB */
        marco = tlb_entrada->marco;
    } else {
        /* Si llegó acá hay que obtener el marco consultandolo a Memoria */
        marco = consultar_marco_a_memoria(numero_pagina, cantidad_niveles, entradas_por_tabla);
        log_info(logger, "PID: %d - OBTENER MARCO - Página: %d - Marco: %d", PID, numero_pagina, marco);

        if (tlb_habilitada()) { // Si llegó acá hubo TLB MISS
            log_info(logger, "PID: %d - TLB MISS - Pagina: %d", PID, numero_pagina);
            int pos = tlb_entrada_pos_a_reemplazar(tabla_tlb);
            tlb_entrada_reemplazar(tabla_tlb, numero_pagina, marco, pos);
        }
    }

    return marco;
}

int mmu(int marco, int tamanio_pagina, int desplazamiento) {
    return marco * tamanio_pagina + desplazamiento; 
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
