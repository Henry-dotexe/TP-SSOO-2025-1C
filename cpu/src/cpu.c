#include "../include/cpu.h"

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

    fd_kernel_interrupt = crear_conexion(valores_cpu.ip_kernel, valores_cpu.puerto_kernel_interrupt, logger, "KERNEL");
    handshake(fd_kernel_interrupt, identificador, logger);
    
    //----------------------------------- CICLO ---------------------------------------//
    int32_t PID;
    int32_t PC;
    int32_t instruccion_logica;

    recv(fd_kernel_dispatch, &PID, sizeof(int32_t), MSG_WAITALL);
    recv(fd_kernel_dispatch, &PC, sizeof(int32_t), MSG_WAITALL);

    // FETCH (posible funcion)
    send(fd_memoria, &PC, sizeof(int32_t), 0);
    recv(fd_memoria, &instruccion_logica, sizeof(int32_t), MSG_WAITALL);

    // DECODE (posible funcion)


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