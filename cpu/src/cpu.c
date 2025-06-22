#include "../include/cpu.h"
#include "../include/mmu.h"
#include "../include/declaraciones.h"
#include "../include/execute_instructions.h"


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

    t_tlb tlb[valores_cpu.entradas_tlb];

    //----------------------------------- CONEXIONES -----------------------------------//
    // CPU como cliente
    fd_memoria = crear_conexion(valores_cpu.ip_memoria, valores_cpu.puerto_memoria, logger, "MEMORIA");
    handshake(fd_memoria, identificador, logger);

    fd_kernel_dispatch = crear_conexion(valores_cpu.ip_kernel, valores_cpu.puerto_kernel_dispatch, logger, "KERNEL");
    handshake(fd_kernel_dispatch, identificador, logger);
    
    //send(fd_kernel_dispatch, &identificador, sizeof(int), 0); // Envio el id de la CPU al kernel

    fd_kernel_interrupt = crear_conexion(valores_cpu.ip_kernel, valores_cpu.puerto_kernel_interrupt, logger, "KERNEL");
    handshake(fd_kernel_interrupt, identificador, logger);
    
    // PID Y PC ESTAN DEFINIDAS GLOBALMENTE

    int cantidad_niveles = 2; //placeholder
    int tamanio_paginas = 1024; //placeholder
    int mmu[cantidad_niveles + 1];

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
        t_paquete* paquete = fetch(PC);
        // FETCH - FIN 
        

        // DECODE - INICIO 
        t_instruccion* instruccion = decode(paquete);
        // DECODE - FIN 

        // EXECUTE - INICIO 
        if (instruccion->requiere_traduccion) {
            log_debug(logger, "[EXECUTE] Requiere traducción de dirección lógica a física");
            
            //--- MMU ---//
            int direccion_fisica = traducir_mmu(instruccion->arg1);

            execute_WriteOrRead(instruccion, &PC, direccion_fisica);
        } else {
            execute(instruccion, &PC);
        }
        // EXECUTE - FIN

        eliminar_paquete(paquete);
        destruir_instruccion(instruccion); 
    }
    // CICLO DE INSTRUCCION - FIN


    /* Fin de programa */
    int conexiones[] = {fd_memoria,fd_kernel_dispatch,fd_kernel_interrupt, -1}; //-1 es valor de corte
	terminar_programa(conexiones, logger, config);

    return 0;
}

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

// Funciones para CICLO DE INSTRUCCION:
    // Función auxiliar: deserializa buffer a string
char* deserializar_a_string(t_buffer* buffer) {
    char* str = malloc(buffer->size + 1);
    memcpy(str, buffer->stream, buffer->size);
    str[buffer->size] = '\0';
    return str;
}
    // Destruir instruccion
void destruir_instruccion(t_instruccion* i) {
    if (!i) return;
    free(i->arg1);
    free(i->arg2);
    free(i);
}

// CICLO DE INSTRUCCION - INICIO

// FETCH: pide la instrucción a MEMORIA usando el PC
t_paquete* fetch(int PC) {
    t_paquete* paquete = malloc(sizeof(t_paquete));
    paquete->buffer = malloc(sizeof(t_buffer));

    send(fd_memoria, &PC, sizeof(int32_t), 0);

    recv(fd_memoria, &(paquete->codigo_operacion), sizeof(uint8_t), MSG_WAITALL); 
    recv(fd_memoria, &(paquete->buffer->size), sizeof(uint32_t), MSG_WAITALL);
    paquete->buffer->stream = malloc(paquete->buffer->size);
    recv(fd_memoria, paquete->buffer->stream, paquete->buffer->size, MSG_WAITALL);

    return paquete;
}

// DECODE: interpreta el contenido del paquete como una instrucción
t_instruccion* decode(t_paquete* paquete) {
    if (paquete->codigo_operacion != 1) return NULL; // Suponiendo 1 = INSTRUCCION

    char* linea = deserializar_a_string(paquete->buffer); // 

    t_instruccion* instruccion = malloc(sizeof(t_instruccion));
    instruccion->arg1 = calloc(50, 1); // TODO: chequear si este tamaño almacenado es correcto
    instruccion->arg2 = calloc(100, 1); // TODO: chequear si este tamaño almacenado es correcto
    instruccion->requiere_traduccion = false;

    char comando[15];
    sscanf(linea, "%s %s %s", comando, instruccion->arg1, instruccion->arg2);

    // en caso de utilizar el cant chequear que en cada if sea correcto el numero al que se iguala cant
    if (strcmp(comando, "NOOP") == 0) {
        instruccion->tipo = NOOP;
    } else if (strcmp(comando, "WRITE") == 0) {
        instruccion->tipo = WRITE;
        instruccion->requiere_traduccion = true;
    } else if (strcmp(comando, "READ") == 0) {
        instruccion->tipo = READ;
        instruccion->requiere_traduccion = true;
    } else if (strcmp(comando, "GOTO") == 0) {
        instruccion->tipo = GOTO;
        instruccion->requiere_traduccion = true;
    } else if (strcmp(comando, "IO") == 0) {
        instruccion->tipo = IO;
    } else if (strcmp(comando, "INIT_PROC") == 0) {
        instruccion->tipo = INIT_PROC;
    } else if (strcmp(comando, "DUMP_MEMORY") == 0) {
        instruccion->tipo = DUMP_MEMORY;
    } else if (strcmp(comando, "EXIT") == 0) {
        instruccion->tipo = EXIT;
    } else {
        instruccion->tipo = INSTRUCCION_INVALIDA;
    }

    free(linea);
    return instruccion;
}

// EXECUTE: realiza la acción correspondiente a la instrucción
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

void execute(t_instruccion* instruccion, int* PC) {
    switch (instruccion->tipo) {
        // INSTRUCCION REALIZADA
        case NOOP: // ningun argumento
            log_info(logger,  "## PID: %d - Ejecutando: NOOP", PID);
            // sleep(1);
            (*PC)++;
            break;
        // INSTRUCCION REALIZADA
        case GOTO: // int valor
            log_info(logger, "## PID: %d - Ejecutando: GOTO - %d", PID, instruccion->arg1);
            *PC = atoi(instruccion->arg1);
            break;
        // TODO: REALIZAR INSTRUCCION
        case IO: // char* dispositivo // int tiempo
            log_info(logger, "## PID: %d - Ejecutando: IO - %s, %d", PID, instruccion->arg1, instruccion->arg2);
            syscall(instruccion);
            (*PC)++;
            break;
        // TODO: REALIZAR INSTRUCCION
        case INIT_PROC: // char* archivo_instrucciones // int tamanio
            log_info(logger, "## PID: %d - Ejecutando: INIT_PROC - %s, %d", PID, instruccion->arg1, instruccion->arg2);
            syscall(instruccion);
            (*PC)++;
            break;
        // TODO: REALIZAR INSTRUCCION
        case DUMP_MEMORY: // ningun argumento
            log_info(logger, "## PID: %d - Ejecutando: DUMP_MEMORY", PID);
            syscall(instruccion);
            (*PC)++;
            break;
        // TODO: REALIZAR INSTRUCCION
        case EXIT: // ningun argumento
            log_info(logger, "## PID: %d - Ejecutando: EXIT", PID);
            syscall(instruccion);
            (*PC)++;
            break;
        default:
            log_warning(logger, "[EXECUTE] Instrucción inválida");
            (*PC)++;
            break;
    }
}

syscall(t_instruccion* instruccion){
    t_paquete* p_syscall = crear_paquete(instruccion->tipo);
    crear_buffer(p_syscall);
    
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
    int entrada_actual = 0;

    for (int nivel = 1; nivel <= cantidad_niveles; nivel++) {
        int entrada_nivel = (nro_pagina / (int)pow(entradas_por_tabla, cantidad_niveles - nivel)) % entradas_por_tabla;
        send(fd_memoria, &entrada_nivel, sizeof(int), 0);
        recv(fd_memoria, &entrada_actual, sizeof(int), MSG_WAITALL);
    }

    return entrada_actual;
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

int recorrer_mmu(int direccion_logica) {
    int numero_pagina   = floor(direccion_logica / tamanio_paginas);
    int desplazamiento  = direccion_logica % tamanio_paginas;
    int direccion_fisica = 0;

    for(int x = 0; x < cantidad_niveles; x++) {
        int entrada_nivel_X = floor(numero_pagina / cantidad_entradas ^ (cantidad_niveles - x)) % cantidad_entradas;
        mmu[x]= entrada_nivel_X;
        desplazamiento = desplazamiento % cantidad entradas;
    }
    mmu[cantidad_niveles+1] = desplazamiento
    for (int i = 0) {
        direccion_fisica = direccion_fisica + mmu[i];
    }

    return direccion_fisica;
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
