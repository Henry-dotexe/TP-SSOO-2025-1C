#include "../include/io.h"

int main(int argc, char* argv[]) {

    //------------------------------ INICIO ----------------------------//
    cargar_configuracion("../io.config");
    logger = iniciar_logger("../log_io.log", "Modulo IO", valores_io.log_level);

    //----------------------------------- CONEXIONES -----------------------------------//
    //Iniciar como cliente //TODO Hacer
    log_debug(logger,"Fin de programa");
    int conexiones[] = {fd_io, -1}; // Agregar -1 como valor sentinel
	terminar_programa(conexiones, logger, config);

    return 0;
}

void cargar_configuracion(char* path) { //TODO Completar valores segun config
    config = config_create(path); //Leo el archivo de configuracion
    if (config == NULL) {
        perror("Archivo de configuracion de io no encontrado \n");
        exit(EXIT_FAILURE);
    }

    
}