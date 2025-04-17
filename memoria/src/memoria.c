#include "../include/memoria.h"

int main(int argc, char* argv[]) {

    //------------------------------ INICIO ----------------------------//
    cargar_configuracion("../memoria.config");
    logger = iniciar_logger("../log_memoria.log", "Modulo MEMORIA", valores_memoria.log_level);

    // INICIO Memoria como servidor //FIXME Corregir
    fd_memoria = iniciar_servidor(valores_memoria.puerto_escucha, logger, "MEMORIA");
    
    // Atender a CPU y Kernel
    //---- CAMBIAR, no es lo mismo que la conexion entre kernel y CPU------
    while(server_escuchar("MEMORIA"));

    int conexiones[] = {fd_memoria, fd_filesystem, -1}; // Agregar -1 como valor sentinel
	terminar_programa(conexiones, logger, config);

    return 0;
}

void cargar_configuracion(char* path) { //FIXME Corregir valores
    config = config_create(path); //Leo el archivo de configuracion

    if (config == NULL) {
        perror("Archivo de configuracion de memoria no encontrado \n");
        exit(EXIT_FAILURE);
    }

    valores_memoria.puerto_escucha = config_get_string_value(config, "PUERTO_ESCUCHA");
    valores_memoria.ip_filesystem = config_get_string_value(config, "IP_FILESYSTEM");
    valores_memoria.puerto_filesystem = config_get_string_value(config, "PUERTO_FILESYSTEM");
    valores_memoria.tam_memoria = config_get_int_value(config, "TAM_MEMORIA");
    valores_memoria.path_instrucciones = config_get_string_value(config, "PATH_INSTRUCCIONES");
    valores_memoria.retardo_respuesta = config_get_int_value(config, "RETARDO_RESPUESTA");
    valores_memoria.esquema =  config_get_string_value(config, "ESQUEMA");
    valores_memoria.algoritmo_busqueda = config_get_string_value(config, "ALGORITMO_BUSQUEDA");
    valores_memoria.particiones = config_get_string_value(config, "PARTICIONES");      
    valores_memoria.log_level = config_get_string_value(config, "LOG_LEVEL");

}