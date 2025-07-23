#include "../include/io.h"

int main(int argc, char* argv[]) {

    if (argc > 1) { // Chequeo cantidad de argumentos
        printf("Numero de argumentos incorrecto. Se esperaba 1, se recibieron %d\n", argc);
        return EXIT_FAILURE;
    }
    char* nombre_dispositivo = argv[0];
    //------------------------------ INICIO ----------------------------//
    cargar_configuracion("../io.config");
    logger = iniciar_logger("../log_io.log", "Modulo IO", valores_io.log_level);

    //----------------------------------- CONEXIONES -----------------------------------//
    //Iniciar como cliente 
    fd_kernel = crear_conexion(valores_io.ip_kernel, valores_io.puerto_kernel, logger, "KERNEL");
    handshake(fd_kernel, 1, logger);
    send(fd_kernel, nombre_dispositivo, sizeof(nombre_dispositivo), 0); //Envio de nombre_dispositivo al kernel

    //Atencion de pedidos del Kernel
    atender_peticiones_kernel();
    //Mensaje de desconexion
    op_code desconexion = IO_DESCONECTADA;
    send(fd_kernel, &desconexion, sizeof(op_code), 0); //Envio mensaje de desconexion al kernel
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

void atender_peticiones_kernel() {
    //TODO Definir condicion de corte
    t_peticion_io peticion;
    while (1) {
        log_debug(logger, "Esperando peticion de IO del kernel");
        int recibido = recv(fd_kernel, &peticion, sizeof(t_peticion_io), MSG_WAITALL); //Espera por peticiones
        if (recibido <= 0) {
            log_error(logger, "Error al recibir la peticion de IO del kernel");
            break; // Salir del bucle si hay un error
        }

        log_info(logger, "## PID: %d - Inicio de IO - Tiempo: %d", peticion.pid, peticion.tiempo_io);
        usleep(peticion.tiempo_io*1000); // Simula la operación IO. *1000 porque recibe microsegundos

        int respuesta = IO_TERMINADA; // Respuesta de IO terminada
        send(fd_kernel, &respuesta, sizeof(int), 0);

        log_info(logger, "## PID: %d - Fin de IO", peticion.pid);
    }
}