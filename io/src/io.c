#include "../include/io.h"

int main(int argc, char* argv[]) {

    char nombre_modulo[10];
    sprintf(nombre_modulo,"IO");
    //------------------------------ INICIO ----------------------------//
    cargar_configuracion("../io.config");
    logger = iniciar_logger("../log_io.log", "Modulo IO", valores_io.log_level);

    //----------------------------------- CONEXIONES -----------------------------------//
    //Iniciar como cliente 
    fd_kernel = crear_conexion(valores_io.ip_kernel, valores_io.puerto_kernel, logger, "KERNEL");
    handshake(fd_kernel, 1, nombre_modulo, logger);

    /* Fin de programa */
    int conexiones[] = {fd_kernel, -1}; // Agregar -1 como valor sentinel
	terminar_programa(conexiones, logger, config);
    log_debug(logger,"Fin de programa");
    return 0;
}

void cargar_configuracion(char* path) { 
    config = config_create(path); //Leo el archivo de configuracion
    if (config == NULL) {
        perror("Archivo de configuracion de io no encontrado \n");
        exit(EXIT_FAILURE);
    }
    valores_io.ip_kernel = config_get_string_value(config, "IP_KERNEL");
    valores_io.puerto_kernel = config_get_string_value(config, "PUERTO_KERNEL");
    valores_io.log_level = config_get_string_value(config, "LOG_LEVEL");
}