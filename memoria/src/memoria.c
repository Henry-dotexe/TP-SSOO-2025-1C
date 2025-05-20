#include "../include/memoria.h"

int main(int argc, char* argv[]) {

    //------------------------------ INICIO ----------------------------//
    cargar_configuracion("../memoria.config");
    logger = iniciar_logger("../log_memoria.log", "Modulo MEMORIA", valores_memoria.log_level);

    //----------------------------------- CONEXIONES -----------------------------------//
    // INICIO Memoria como servidor //
    fd_memoria = iniciar_servidor(valores_memoria.puerto_escucha, logger, "MEMORIA");
    fd_kernel = esperar_cliente(fd_memoria,logger,"KERNEL");
    recibir_handshake(fd_kernel, logger);

    fd_cpu = esperar_cliente(fd_memoria,logger,"CPU");
    recibir_handshake(fd_cpu, logger);

    //TODO: hacer send del buffer de instruccion a CPU, y enviar tamanio pagina, entrada x tabla 
    // y cantidad de niveles a mmu.c (del archivo memoria.config)

    // Atender a CPU y Kernel
    //while(server_escuchar("MEMORIA")); //Funcion que estara en recepcion

    /* Fin de programa */
    int conexiones[] = {fd_memoria, fd_cpu, -1}; // Agregar -1 como valor sentinel
	terminar_programa(conexiones, logger, config);

    return 0;
}

void cargar_configuracion(char* path) {
    config = config_create(path); //Leo el archivo de configuracion

    if (config == NULL) {
        perror("Archivo de configuracion de memoria no encontrado \n");
        exit(EXIT_FAILURE);
    }

    valores_memoria.puerto_escucha     = config_get_string_value(config, "PUERTO_ESCUCHA");
    valores_memoria.tam_memoria        = config_get_int_value(config, "TAM_MEMORIA");
    valores_memoria.tam_pagina         = config_get_int_value(config, "TAM_PAGINA");
    valores_memoria.entradas_por_tabla = config_get_int_value(config, "ENTRADAS_POR_TABLA");
    valores_memoria.cantidad_niveles   = config_get_int_value(config, "CANTIDAD_NIVELES");
    valores_memoria.retardo_memoria    = config_get_int_value(config, "RETARDO_MEMORIA");  
    valores_memoria.path_swapfile      = config_get_string_value(config, "PATH_SWAPFILE");
    valores_memoria.retardo_swap       = config_get_int_value(config, "RETARDO_SWAP");    
    valores_memoria.log_level          = config_get_string_value(config, "LOG_LEVEL");
    valores_memoria.dump_path          = config_get_string_value(config, "DUMP_PATH");

}