#include "../include/cpu.h"

int main(int argc, char* argv[]) {

    //------------------------------ INICIO ----------------------------//
    cargar_configuracion("../cpu.config");
    logger = iniciar_logger("../log_cpu.log", "Modulo CPU", valores_cpu.log_level);

    //----------------------------------- CONEXIONES -----------------------------------//
    // CPU como cliente //TODO Completar conexiones
    fd_memoria = crear_conexion(valores_cpu.ip_memoria,valores_cpu.puerto_memoria,logger,"MEMORIA");
    if(!handshake(fd_memoria,CLIENTE_CPU_MEM,logger)){ //Si no se conoce con el servidor...
        liberar_conexion(fd_memoria); 
    }

    close(fd_memoria); 
    int conexiones[] = {fd_memoria, -1}; // Agregar -1 como valor sentinel
	terminar_programa(conexiones, logger, config);

    return 0;
}

void cargar_configuracion(char* path) { //FIXME Corregir valores segun config
    config = config_create(path); //Leo el archivo de configuracion

    if (config == NULL) {
        perror("Archivo de configuracion de cpu no encontrado \n");
        exit(EXIT_FAILURE);
    }

    valores_cpu.ip_memoria = config_get_string_value(config,"IP_MEMORIA");
    valores_cpu.puerto_memoria = config_get_string_value(config,"PUERTO_MEMORIA");
    valores_cpu.puerto_escucha_dispatch = config_get_string_value(config,"PUERTO_ESCUCHA_DISPATCH");
    valores_cpu.puerto_escucha_interrupt = config_get_string_value(config,"PUERTO_ESCUCHA_INTERRUPT");
    valores_cpu.log_level = config_get_string_value(config,"LOG_LEVEL");
}