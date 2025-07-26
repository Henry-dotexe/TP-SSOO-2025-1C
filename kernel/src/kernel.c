#include "../include/kernel.h"

int main(int argc, char* argv[]) {
    
    //------------------------------ INICIO ----------------------------//
    cargar_configuracion("../kernel.config");

	logger = iniciar_logger("../log_kernel.log", "Modulo KERNEL", valores_kernel.log_level);

    //Inicializaciones
    inicializar_estructuras(); 
    inicializar_semaforos();
    //----------------------------------- CONEXIONES -----------------------------------//

    //Conexion como cliente
    fd_memoria = crear_conexion(valores_kernel.ip_memoria, valores_kernel.puerto_memoria, logger, "MEMORIA");
    handshake(fd_memoria, 1, logger);
    //TODO Duda: Debe cortarse la conexion ahora para que pueda iniciarse nuevamente por cada peticion segun la consigna? O se elimina la conexion inicial y solo se conecta por las peticiones?

    //Conexiones como servidor
    
    fd_server_cpu_dispatch = iniciar_servidor(valores_kernel.puerto_escucha_dispatch, logger, "KERNEL - CPU DISPATCH");
    fd_server_cpu_interrupt = iniciar_servidor(valores_kernel.puerto_escucha_interrupt, logger, "KERNEL - CPU INTERRUPT");
    fd_server_io = iniciar_servidor(valores_kernel.puerto_escucha_io, logger, "KERNEL - IO");

    //Ejecucion de modulos del kernel
    crear_hilos_escucha_cpu(); //Se crean los hilos de escucha de CPU por dispatch e interrupt
    crear_hilo_escucha_io(); //Se crea el hilo de escucha de IO

    crear_hilo_planificador_corto_plazo();
    getchar(); //Espero ingreso de Enter para iniciar el planificador de largo plazo
    crear_hilos_planificador_largo_plazo(); 
    
    /* Fin de programa */
    destruir_listas();
    int conexiones[] = {fd_server_cpu_interrupt, fd_server_cpu_dispatch, fd_memoria,fd_server_io, -1}; //-1 es valor de corte
	terminar_programa(conexiones, logger, config);
    log_debug(logger,"Fin de programa");
    return 0;
}

void inicializar_estructuras() {
    //FIXME Completar inicializacion segun avance desarrollo
    lista_cpu_activas = list_create();
    lista_io_activas = list_create(); 
    lista_PCB = list_create();
    cola_NEW = list_create();
    cola_READY = list_create();
    cola_BLOCKED = list_create();
    cola_SUSPENDED_BLOCKED = list_create();
    cola_SUSPENDED_READY = list_create();
    nro_procesos = 0;

}

void inicializar_semaforos(){ 
    //FIXME Completar segun avance desarrollo
    sem_init(&sem_proceso_en_NEW, 0, 0); //Semaforo para cuando haya al menos un proceso en new
    sem_init(&sem_proceso_en_READY, 0, 0); //Semaforo para cuando haya al menos un proceso en ready
    sem_init(&sem_proceso_terminado, 0, 0); //Semaforo para cuando haya un proceso terminado
    sem_init(&sem_memoria_liberada, 0, 0); //Semaforo para cuando haya memoria liberada para iniciar procesos nuevos
    sem_init(&sem_proceso_finalizado_en_memoria, 0, 0); //Semaforo para cuando se finaliza un proceso en memoria y se libera el PCB asociado
    sem_init(&sem_cpu_libre, 0, 1); //Semaforo para cuando hay una CPU libre para hacer dispatch. Arranca en 1 porque hay CPU libre, pasa a cero cuando no hay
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
    valores_kernel.estimacion_inicial = config_get_long_value(config, "ESTIMACION_INICIAL");
}

void destruir_listas(){
    void liberar_elemento(void* elemento) {
        free(elemento);
    };
    //FIXME Completar liberacion de listas segun avance desarrollo. Considerar liberacion de sub-listas en caso de haberlas.
    list_destroy_and_destroy_elements(lista_cpu_activas, liberar_elemento);
    list_destroy_and_destroy_elements(lista_io_activas, liberar_elemento);
    list_destroy_and_destroy_elements(lista_PCB, liberar_elemento);
    list_destroy_and_destroy_elements(cola_NEW, liberar_elemento);
    list_destroy_and_destroy_elements(cola_READY, liberar_elemento);
    list_destroy_and_destroy_elements(cola_BLOCKED, liberar_elemento);
    list_destroy_and_destroy_elements(cola_SUSPENDED_BLOCKED, liberar_elemento);
    list_destroy_and_destroy_elements(cola_SUSPENDED_READY, liberar_elemento);
}

