#include "../include/cpu.h"

    /*
    TODO: 
    - Revisar las comunicaciones con los otros extremos (modulos)
    - Revisar los argumentos de las instrucciones que sean char* que memoria los envie con '\0' al final
    - Revisar de liberar lineas en cpu.c moviendo funciones a nuevo archivos
    - Mandar PID a memoria en las comunicaciones
    */

t_config_cpu valores_cpu; 
t_config* config = NULL;
t_log* logger = NULL;
int fd_memoria = -1;
int fd_kernel_dispatch = -1;
int fd_kernel_interrupt = -1;
int PID = -1;

int main(int argc, char* argv[]) {
    /*----------------------------------- INICIO ----------------------------------------*/
    int identificador = atoi(argv[1]);
    cargar_configuracion("../cpu.config");

    char path_log[17]; 
    char descripcion_log[13];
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

    t_list* configuracion_mmu = recibir_configuracion_mmu();
    int tamanio_pagina = *(int*)list_get(configuracion_mmu, 0);
    int cantidad_niveles = *(int*)list_get(configuracion_mmu, 1);
    // TODO: chequear que memoria envie los datos que necesitamos para la config de mmu
    int entradas_por_tabla = *(int*)list_get(configuracion_mmu, 2);

    /* CICLO DE INSTRUCCION - INICIO */
    while(1) {
        // CHECK INTERRUPT - INICIO
        if (check_interrupt()) {
            log_info(logger, "## Llega interrupción al puerto Interrupt");
            send(fd_kernel_interrupt, &PC, sizeof(PC), 0);
            //enviar_contexto_a_kernel();
            break;
        }
	    // CHECK INTERRUPT - FIN

        t_list* proceso_kernel = recibir_proceso_kernel();
        PID = *(int*)list_get(proceso_kernel, 0);
        PC  = *(int*)list_get(proceso_kernel, 1); 

        //recv(fd_kernel_dispatch, &PID, sizeof(PID), MSG_WAITALL);
        //recv(fd_kernel_dispatch, &PC, sizeof(PC), MSG_WAITALL);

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
                log_info(logger, "## PID: %d - Ejecutando: WRITE - %d, %s", PID, *(int*)instruccion->arg1, (char*)instruccion->arg2);
            } else {
                log_info(logger, "## PID: %d - Ejecutando: READ - %d, %d", PID, *(int*)instruccion->arg1, *(int*)instruccion->arg2);
            }
            execute_ReadOrWrite(instruccion, tamanio_pagina, cantidad_niveles, entradas_por_tabla, tabla_cache, tabla_tlb);
        }
        execute(instruccion);
        // EXECUTE - FIN
        
        destruir_listas(lista_instruccion, proceso_kernel);
    }
    /* CICLO DE INSTRUCCION - FIN */

    /* Fin de programa */
    tabla_cache_destroy(tabla_cache, tabla_tlb, cantidad_niveles, entradas_por_tabla, tamanio_pagina);
    tabla_tlb_destroy(tabla_tlb);

    list_destroy_and_destroy_elements(configuracion_mmu, free);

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

// TODO: hay que liberarlas? Son listas que se crean por recibir paquetes
void destruir_listas(t_list* lista_instruccion, t_list* proceso_kernel) {
    //FIXME Completar liberacion de listas segun avance desarrollo.
    list_destroy_and_destroy_elements(lista_instruccion, free);
    list_destroy_and_destroy_elements(proceso_kernel, free);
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

// Funciones para obtener/calcular direccion fisica
// TODO: Revisar como consultar direcciones fisicas para actualizar las cache entradas (modificadas) en memoria
int obtener_marco(t_tlb_entrada* tabla_tlb, int numero_pagina, int cantidad_niveles, int entradas_por_tabla) {
    int marco;

    if (tlb_entrada_hit(tabla_tlb, numero_pagina)) {
        log_info(logger, "PID: %d - TLB HIT - Pagina: %d", PID, numero_pagina);
        t_tlb_entrada* tlb_entrada = tlb_entrada_econtrar_por_numero_pagina(tabla_tlb, numero_pagina);
        if (strcmp(valores_cpu.reemplazo_tlb,"LRU") == 0) {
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

char* obtener_contenido_a_escribir(char* contenido_viejo , char* contenido_nuevo, int desplazamiento) {
    static char contenido_a_escribir[65];
    strncpy(contenido_a_escribir, contenido_viejo, sizeof(contenido_a_escribir));
    int i = 0;

    while (desplazamiento < 64) {
        if (i < strlen(contenido_nuevo)) {
            contenido_a_escribir[desplazamiento] = contenido_nuevo[i];
            i++;
        } else {
            contenido_a_escribir[desplazamiento] = '\0';
        }
        desplazamiento++;
    }
    contenido_a_escribir[64] = '\0';

    return contenido_a_escribir;
}

char* obtener_contenido_a_leer(char* contenido, int tamanio, int desplazamiento) {
    static char contenido_a_leer[65];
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
