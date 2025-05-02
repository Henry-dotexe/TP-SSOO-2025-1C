#include "../include/kernel.h"

int main(int argc, char* argv[]) {
    
    //------------------------------ INICIO ----------------------------//
    cargar_configuracion("../kernel.config");

	logger = iniciar_logger("../log_kernel.log", "Modulo KERNEL", valores_kernel.log_level);


    //----------------------------------- CONEXIONES -----------------------------------//

    //Conexion cliente
    fd_memoria = crear_conexion(valores_kernel.ip_memoria, valores_kernel.puerto_memoria, logger, "MEMORIA");
    handshake(fd_memoria, 1, logger);

    //Conexiones servidor
    fd_server_cpu_dispatch = iniciar_servidor(valores_kernel.puerto_escucha_dispatch, logger, "KERNEL - CPU DISPATCH");
    fd_client_cpu_dispatch = esperar_cliente(fd_server_cpu_dispatch,logger,"CPU - DISPATCH");
    recibir_handshake(fd_client_cpu_dispatch, logger);
    
    fd_server_cpu_interrupt = iniciar_servidor(valores_kernel.puerto_escucha_interrupt, logger, "KERNEL - CPU INTERRUPT");
    fd_client_cpu_interrupt = esperar_cliente(fd_server_cpu_interrupt,logger,"CPU - INTERRUPT");
    recibir_handshake(fd_client_cpu_interrupt, logger);
    
    fd_server_io = iniciar_servidor(valores_kernel.puerto_escucha_io, logger, "KERNEL - IO");
    fd_client_io = esperar_cliente(fd_server_io,logger,"IO");
    recibir_handshake(fd_client_io, logger);

    //Ejecucion de modulos del kernel
    
    //inicializar_semaforos();
    //crear_hilo_planificador_corto_plazo();
    //crear_hilo_planificador_largo_plazo();
    escuchar_peticiones_de_CPU();
    //escuchar_avisos_interrupcion(); //TODO Desarrollar recepcion de fd_client_cpu_interrupt
    //escuchar_avisos_de_Memoria(); //Desarrollar comunicacion con memoria
    
    /* Fin de programa */
    int conexiones[] = {fd_server_cpu_interrupt, fd_client_cpu_interrupt, fd_server_cpu_dispatch,fd_client_cpu_dispatch, fd_memoria,fd_server_io,fd_client_io, -1}; //-1 es valor de corte
	terminar_programa(conexiones, logger, config);
    log_debug(logger,"Fin de programa");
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
    valores_kernel.alfa = config_get_long_value(config, "ALFA");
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
