#include "../include/kernel.h"

int main(int argc, char* argv[]) {
    
    //------------------------------ INICIO ----------------------------//
    cargar_configuracion("../kernel.config");

	logger = iniciar_logger("../log_kernel.log", "Modulo KERNEL", valores_kernel.log_level);


    //----------------------------------- CONEXIONES -----------------------------------//

    //Conexion cliente
    fd_memoria = crear_conexion(valores_kernel.ip_memoria, valores_kernel.puerto_memoria, logger, "MEMORIA");
    if(!handshake(fd_memoria, 1, logger)){ //Si no se conoce con el servidor... //FIXME Definir valor de handshake
        liberar_conexion(fd_memoria); 
    }
    //Conexiones servidor
    fd_cpu_dispatch = iniciar_servidor(valores_kernel.puerto_escucha_dispatch, logger, "KERNEL - CPU DISPATCH");
    if(!recibir_handshake(fd_cpu_dispatch,logger)){ //Si no se conoce con el cliente...
        liberar_conexion(fd_cpu_dispatch); 
    }
    //fd_cpu_interrupt = iniciar_servidor(valores_kernel.puerto_escucha_interrupt, logger, "KERNEL - CPU INTERRUPT");
    
    fd_io = iniciar_servidor(valores_kernel.puerto_escucha_io, logger, "KERNEL - IO");
    if(!recibir_handshake(fd_io,logger)){ //Si no se conoce con el cliente...
        liberar_conexion(fd_io); 
    }
    

    int conexiones[] = {fd_cpu_dispatch, fd_cpu_interrupt, -1}; // Agregar -1 como valor sentinel
	terminar_programa(conexiones, logger, config);
    return 0;
}

void cargar_configuracion(char* path) { 
    config = config_create(path); //Leo el archivo de configuracion

    if (config == NULL) {
        perror("Archivo de configuracion de kernel no encontrado \n");
        exit(EXIT_FAILURE);
    }

    valores_kernel.ip_memoria = config_get_string_value(config, "IP_MEMORIA");
    valores_kernel.puerto_memoria =  config_get_string_value(config, "PUERTO_MEMORIA");
    valores_kernel.puerto_escucha_dispatch = config_get_string_value(config, "PUERTO_ESCUCHA_DISPATCH");
    valores_kernel.puerto_escucha_interrupt = config_get_string_value(config, "PUERTO_ESCUCHA_INTERRUPT");
    valores_kernel.puerto_escucha_io = config_get_string_value(config, "PUERTO_ESCUCHA_IO");
    valores_kernel.algoritmo_corto_plazo = config_get_string_value(config, "ALGORITMO_CORTO_PLAZO");
    valores_kernel.algoritmo_largo_plazo = config_get_string_value(config, "ALGORITMO_INGRESO_A_READY");
    valores_kernel.alfa = config_get_float_value(config, "ALFA");
    valores_kernel.tiempo_suspension = config_get_int_value(config, "TIEMPO_SUSPENSION");
    valores_kernel.log_level = config_get_string_value(config, "LOG_LEVEL");
}

/*
void ejecutar_hilo(int pid, int tid)
{
    t_paquete* paquete = crear_paquete(PROCESAR_TID);
    agregar_a_paquete(paquete, &pid, sizeof(int));
    agregar_a_paquete(paquete, &tid, sizeof(int));
    enviar_paquete(paquete, fd_cpu_dispatch);
    eliminar_paquete(paquete);
}
*/
