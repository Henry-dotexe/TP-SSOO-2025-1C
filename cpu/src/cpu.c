#include "../include/cpu.h"

void cargar_configuracion(char* path);

instruccion_t parse_instruccion(char* instruccion);

int main(int argc, char* argv[]) {
    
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
    int32_t PID;
    int32_t PC;
    char buffer_instruccion[30];

    recv(fd_kernel_dispatch, &PID, sizeof(int32_t), MSG_WAITALL);
    recv(fd_kernel_dispatch, &PC, sizeof(int32_t), MSG_WAITALL);

    // FETCH (posible funcion)
    // log FETCH TODO
    send(fd_memoria, &PC, sizeof(int32_t), 0);
    recv(fd_memoria, &buffer_instruccion, sizeof(buffer_instruccion), MSG_WAITALL);

    char* tok_instruccion = strtok(buffer_instruccion, " "); //Divide lo recibido de un char en tokens separados por espacio. 
    instruccion_t instruccion = parse_instruccion(tok_instruccion);
    // DECODE (posible funcion)
    switch (instruccion) { 
        case NOOP: 
            usleep(valores_cpu.retardo_cache * 1000); //Simulamos una espera
            // TODO
            break;
            
        case WRITE: // Necesita cambiar de direccion logica a fisica (MMU)
            char* tok_direccion = strtok(NULL, " ");
            char* tok_datos = strtok(NULL, " ");     
            // TODO
            break;

        case READ: // Necesita cambiar de direccion logica a fisica (MMU) >  <  
            char* tok_direccion = strtok(NULL, " ");
            char* tok_tamanio = strtok(NULL, " "); 
            // TODO
            break;

        case GOTO: // Necesita cambiar de direccion logica a fisica (MMU) **creo...** --> CONFIRMAR
            char* tok_valor = strtok(NULL, " "); 
            // TODO
            break;

        case IO: 
            char* tok_dispositivo= strtok(NULL, " ");
            char* tok_tiempo = strtok(NULL, " ");
            // TODO syscall
            break;

        case INIT_PROC:
            char* tok_archivo_instrucciones = strtok(NULL, " ");
            char* tok_tamanio = strtok(NULL, " "); 
            // TODO syscall
            break;

        case DUMP_MEMORY: 
            // TODO syscall
            break;

        case EXIT: 
            // TODO syscall
            break;

        default:
            log_warning(logger,"La instruccion %s es desconocida", instruccion);
            break;    
    }

    // EXECUTE (posible funcion) TODO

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

    valores_cpu.ip_memoria = config_get_string_value(config,"IP_MEMORIA");
    valores_cpu.puerto_memoria = config_get_string_value(config,"PUERTO_MEMORIA");
    valores_cpu.ip_kernel = config_get_string_value(config,"IP_KERNEL");
    valores_cpu.puerto_kernel_dispatch = config_get_string_value(config,"PUERTO_KERNEL_DISPATCH");
    valores_cpu.puerto_kernel_interrupt = config_get_string_value(config,"PUERTO_KERNEL_INTERRUPT");
    valores_cpu.entradas_tlb = config_get_int_value(config,"ENTRADAS_TLB");
    valores_cpu.reemplazo_tlb = config_get_string_value(config,"REEMPLAZO_TLB");\
    valores_cpu.entradas_cache = config_get_int_value(config,"ENTRADAS_CACHE");
    valores_cpu.reemplazo_cache = config_get_string_value(config,"REEMPLAZO_CACHE");
    valores_cpu.retardo_cache = config_get_int_value(config,"RETARDO_CACHE");
    valores_cpu.log_level = config_get_string_value(config,"LOG_LEVEL");
}

instruccion_t parse_instruccion(char* instruccion) {
    if (strcmp(instruccion, "NOOP") == 0) return NOOP;
    if (strcmp(instruccion, "WRITE") == 0) return WRITE;
    if (strcmp(instruccion, "READ") == 0) return READ;
    if (strcmp(instruccion, "GOTO") == 0) return GOTO;
    if (strcmp(instruccion, "IO") == 0) return IO;
    if (strcmp(instruccion, "INIT_PROC") == 0) return INIT_PROC;
    if (strcmp(instruccion, "DUMP_MEMORY") == 0) return DUMP_MEMORY;
    if (strcmp(instruccion, "EXIT") == 0) return EXIT;
    return DESCONOCIDA;
}