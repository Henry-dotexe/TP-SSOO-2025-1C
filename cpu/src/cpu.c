#include "../include/cpu.h"
#include "../include/mmu.h"
#include "../include/declaraciones.h"
#include "../include/execute_instructions.h"


int main(int argc, char* argv[]) {

    /*
    TODO: 
    -   rehacer mmu y tlb.
    -   terminar de configurar recepción de instrucciones de parte de memoria.
    -   hacer que la lectura de instrucciones sea más agnóstica del contenido:
            (no esperar que reciba un int y un char después de cierta instrucción, sino esperar que reciba x cantidad
            de argumentos tras una instrucción, y confiar que van a estar bien tipados. esto nos va a dejar separar
            Decode y Execute correctamente en 2 funciones distintas.)
    -   armar el cache de páginas.
    -   terminar los logs.
    */
    
    //----------------------------------- INICIO ----------------------------------------//
    int identificador = atoi(argv[1]);
    cargar_configuracion("../cpu.config"); 
    logger = iniciar_logger("../log_cpu.log", "Modulo CPU", valores_cpu.log_level);

    //----------------------------------- CONEXIONES -----------------------------------//
    // CPU como cliente
    fd_memoria = crear_conexion(valores_cpu.ip_memoria, valores_cpu.puerto_memoria, logger, "MEMORIA");
    handshake(fd_memoria, identificador, logger);

    fd_kernel_dispatch = crear_conexion(valores_cpu.ip_kernel, valores_cpu.puerto_kernel_dispatch, logger, "KERNEL");
    handshake(fd_kernel_dispatch, identificador, logger);
    
    //send(fd_kernel_dispatch, &identificador, sizeof(int), 0); // Envio el id de la CPU al kernel

    fd_kernel_interrupt = crear_conexion(valores_cpu.ip_kernel, valores_cpu.puerto_kernel_interrupt, logger, "KERNEL");
    handshake(fd_kernel_interrupt, identificador, logger);
    
    //----------------------------------- CICLO ---------------------------------------//
    //TODO: Completar Fetch(), Decode() y Execute() [CHECKPOINT 2]
    // PID Y PC ESTAN DEFINIDAS GLOBALMENTE
    char buffer_instruccion[255];

    while(1){ // CiCLO DE LA INSTRUCCION

        if (check_interrupt()) {
            log_info(logger, "## Llega interrupción al puerto Interrupt");
            // Esperar nueva instruccion del kernel
           continue;
        }   

        recv(fd_kernel_dispatch, &PID, sizeof(int32_t), MSG_WAITALL);
        recv(fd_kernel_dispatch, &PC, sizeof(int32_t), MSG_WAITALL);

        // FETCH (posible funcion)
        log_info(logger, "## PID: %d - FETCH - Program Counter: %d", PID, PC); // log FETCH TODO
        send(fd_memoria, &PC, sizeof(int32_t), 0);
        recv(fd_memoria, &buffer_instruccion, sizeof(buffer_instruccion), MSG_WAITALL); //TODO Desarrollar esto del lado de memoria
        
        // DECODE (posible funcion)
        ciclo_decode_y_execute(buffer_instruccion); // Se interpreta la instruccion (que operacion hacer y que operandos usar).
        
    }

    // CHECK INTERRUPT (posible funcion) TODO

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

instruccion_t parse_instruccion(char* instruccion) { 
    if (strcmp(instruccion, "NOOP")        == 0) return NOOP;
    if (strcmp(instruccion, "WRITE")       == 0) return WRITE;
    if (strcmp(instruccion, "READ")        == 0) return READ;
    if (strcmp(instruccion, "GOTO")        == 0) return GOTO;
    if (strcmp(instruccion, "IO")          == 0) return IO;
    if (strcmp(instruccion, "INIT_PROC")   == 0) return INIT_PROC;
    if (strcmp(instruccion, "DUMP_MEMORY") == 0) return DUMP_MEMORY;
    if (strcmp(instruccion, "EXIT")        == 0) return EXIT;
    return DESCONOCIDA;
}

void ciclo_decode_y_execute(char *buffer_instruccion) {
    char *tok_direccion_logica, *tok_datos, *tok_tamanio, *tok_valor, *tok_dispositivo, *tok_tiempo, *tok_archivo_instrucciones; 
    int direccion_fisica, tamanio, valor, tiempo;

    char* tok_instruccion = strtok(buffer_instruccion, " "); //Divide lo recibido de un char en tokens separados por espacio. 
    instruccion_t instruccion = parse_instruccion(tok_instruccion);
    log_info(logger, "CPU: DECODE - Instruccion: %s", tok_instruccion);
    
    switch (instruccion) {
        
        case NOOP:

            execute_NOOP(valores_cpu.retardo_cache);
            break;

        case WRITE: // Necesita cambiar de direccion logica a fisica (MMU)
            tok_direccion_logica = strtok(NULL, " ");
            tok_datos = strtok(NULL, " ");
            direccion_fisica = mmu(tok_direccion_logica); // TODO: Implementar traduccion de direccion logica a fisica usando MMU

            execute_WRITE(direccion_fisica, tok_datos);
            break;

        case READ: // Necesita cambiar de direccion logica a fisica (MMU) >  <  
            tok_direccion_logica = strtok(NULL, " ");
            tok_tamanio = strtok(NULL, " ");
            tamanio = atoi(tok_tamanio);
            direccion_fisica = mmu(tok_direccion_logica); // TODO: Implementar traduccion de direccion logica a fisica usando MMU
            
            execute_READ(direccion_fisica, tamanio);      
            break;

        case GOTO:
            tok_valor = strtok(NULL, " ");
            valor = atoi(tok_valor);
            
            execute_GOTO(valor);      
            break;

        case IO: 
            tok_dispositivo = strtok(NULL, " ");
            tok_tiempo = strtok(NULL, " ");
            tiempo = atoi(tok_tiempo);
            
            execute_IO(tok_dispositivo, tiempo); // TODO syscall
            break;

        case INIT_PROC:
            tok_archivo_instrucciones = strtok(NULL, " ");
            tok_tamanio = strtok(NULL, " ");
            tamanio = atoi(tok_tamanio);
            
            excute_INIT_PROC(tok_archivo_instrucciones, tamanio); // TODO syscall
            break;

        case DUMP_MEMORY: 

            execute_DUMP_MEMORY(); // TODO syscall
            break;

        case EXIT:

            execute_EXIT(); // TODO syscall
            break;

        default:
            log_warning(logger,"La instruccion %s es desconocida", instruccion);
            break;    
    }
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