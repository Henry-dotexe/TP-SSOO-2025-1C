#include "../include/cpu.h"

void cargar_configuracion(char* path);

void ciclo_decode(instruccion_t* instruccion);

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
    //TODO: Completar Fetch(), Decode() y Execute() [CHECKPOINT 2]
    int32_t PID;
    int32_t PC;
    char buffer_instruccion[30];

    while(1){ // CiCLO DE LA INSTRUCCION

    recv(fd_kernel_dispatch, &PID, sizeof(int32_t), MSG_WAITALL);
    recv(fd_kernel_dispatch, &PC, sizeof(int32_t), MSG_WAITALL);

    // FETCH (posible funcion)
    // log FETCH TODO
    log_info(logger, "CPU: FETCH - PID: %d - PC: %d", PID, PC);
    send(fd_memoria, &PC, sizeof(int32_t), 0);
    recv(fd_memoria, &buffer_instruccion, sizeof(buffer_instruccion), MSG_WAITALL);

    char* tok_instruccion = strtok(buffer_instruccion, " "); //Divide lo recibido de un char en tokens separados por espacio. 
    instruccion_t instruccion = parse_instruccion(tok_instruccion);
    log_info(logger, "CPU: DECODE - Instrucción: %s", tok_instruccion);
    // DECODE (posible funcion)
    ciclo_decode(instruccion); // Se interpreta la instrucción (qué operación hacer y qué operandos usar).
     // EXECUTE (posible funcion) TODO
        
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
   if instruccion     == "NOOP")  return NOOP;
    if instruccion     == "WRITE")  return WRITE;
    if  instruccion    == "READ") rreturn READ;
    if  instruccion    == "NOOP") rreturn GOTO;
    if  instruccion    == "IO") rreturn IO;
    if  instruccion    == "INIT_PROC") rreturn INIT_PROC;
    if instruccion     == "DUMP_MEMORY") rreturn DUMP_MEMORY;
    if  instruccion    == "EXIT") rreturn EXIT;
    return DESCONOCIDA;
}
//probando con MMU
//[entrada_nivel_1 | entrada_nivel_2 | … | entrada_nivel_X | desplazamiento]
void mmu(direccion_logica){
nro_página = floor(dirección_lógica / tamanio_página)
entrada_nivel_X = floor(nro_página  / cant_entradas_tabla ^ (N - X)) % cant_entradas_tabla
desplazamiento = dirección_lógica % tamanio_página
}
//

void ciclo_decode(instruccion_t* instruccion) {
    switch (instruccion) { 
        case NOOP: 
            // TODO:
            log_info(logger, "CPU: EXECUTE - NOOP");
            break;
            // usleep(valores_cpu.retardo_cache * 1000); //Simulamos una espera
            // TODO: esta no sería una acción a tomar en execute? por lo que estoy entendiendo,
            // TODO: decode es para identificar si necesita cambio de l a f y hacer el cambio (mati).
        case WRITE: // Necesita cambiar de direccion logica a fisica (MMU)
            char* tok_direccion = strtok(NULL, " ");
            char* tok_datos = strtok(NULL, " ");
            log_info(logger, "CPU: EXECUTE - WRITE, %s, %s", tok_direccion, tok_datos);     
            // TODO
            break;

        case READ: // Necesita cambiar de direccion logica a fisica (MMU) >  <  
            char* tok_direccion = strtok(NULL, " ");
            char* tok_tamanio = strtok(NULL, " ");
            log_info(logger, "CPU: EXECUTE - READ, %s, %s", tok_direccion, tok_tamanio);      
            // TODO
            break;

        case GOTO: // Necesita cambiar de direccion logica a fisica (MMU) **creo...** --> CONFIRMAR
            char* tok_valor = strtok(NULL, " ");
            log_info(logger, "CPU: EXECUTE - GOTO, %s", tok_valor);      
            // TODO
            break;

        case IO: 
            char* tok_dispositivo= strtok(NULL, " ");
            char* tok_tiempo = strtok(NULL, " ");
            log_info(logger, "CPU: EXECUTE - IO, %s, %s", tok_dispositivo, tok_tiempo);     
            // TODO syscall
            break;

        case INIT_PROC:
            char* tok_archivo_instrucciones = strtok(NULL, " ");
            char* tok_tamanio = strtok(NULL, " ");
            log_info(logger, "CPU: EXECUTE - INIT_PROC, %s, %s", tok_archivo_instrucciones, tok_tamanio); 
            // TODO syscall
            break;

        case DUMP_MEMORY: 
            // TODO syscall
            log_info(logger, "CPU: EXECUTE - DUMP_MEMORY");
            break;

        case EXIT: 
            // TODO syscall
             log_info(logger, "CPU: EXECUTE - EXIT");
            break;

        default:
            log_warning(logger,"La instruccion %s es desconocida", instruccion);
            break;    
    }
}