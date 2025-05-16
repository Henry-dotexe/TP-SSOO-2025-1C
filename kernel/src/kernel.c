#include "../include/kernel.h"

int main(int argc, char* argv[]) {
    
    //------------------------------ INICIO ----------------------------//
    cargar_configuracion("../kernel.config");

	logger = iniciar_logger("../log_kernel.log", "Modulo KERNEL", valores_kernel.log_level);

    //Inicializaciones
    lista_cpu_activas = list_create();
    
    //----------------------------------- CONEXIONES -----------------------------------//

    //Conexion cliente
    fd_memoria = crear_conexion(valores_kernel.ip_memoria, valores_kernel.puerto_memoria, logger, "MEMORIA");
    handshake(fd_memoria, 1, logger);

    //Conexiones servidor
    
    fd_server_cpu_dispatch = iniciar_servidor(valores_kernel.puerto_escucha_dispatch, logger, "KERNEL - CPU DISPATCH");
    fd_server_cpu_interrupt = iniciar_servidor(valores_kernel.puerto_escucha_interrupt, logger, "KERNEL - CPU INTERRUPT");
    crear_hilos_escucha_cpu(); //Ya con esto se sigue la ejecucion del kernel sin esperar por CPU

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
    destruir_listas();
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

void destruir_listas(){
    void liberar_elemento(void* elemento) {
        free(elemento);
    };
    list_destroy_and_destroy_elements(lista_cpu_activas, liberar_elemento);
    //list_destroy_and_destroy_elements(lista_PCB, liberar_elemento);
    //list_destroy_and_destroy_elements(cola_READY, liberar_elemento);
    //list_destroy_and_destroy_elements(lista_BLOCKED, liberar_elemento);
    //list_destroy_and_destroy_elements(cola_SUSPENDED_BLOCKED, liberar_elemento);
    //list_destroy_and_destroy_elements(cola_SUSPENDED_READY, liberar_elemento);
}

cpu_conexion_t* buscar_o_crear_cpu(int id_cpu) { 
    
    void* buscar_cpu_por_id(void* elemento) {
        cpu_conexion_t* cpu = (cpu_conexion_t*) elemento;
        return cpu->id_cpu == id_cpu;
    };
    
    cpu_conexion_t* cpu = list_find(lista_cpu_activas, (void*) buscar_cpu_por_id); //Busca la CPU por id y la retorna. Retorna NULL si no existe

    if (cpu == NULL) { //Si no existe la CPU, se crea
        cpu = malloc(sizeof(cpu_conexion_t));
        cpu->id_cpu = id_cpu;
        cpu->socket_dispatch = -1;
        cpu->socket_interrupt = -1;
        cpu->estado = CPU_LIBRE;
        cpu->registrada = false;
        cpu->hilo_atencion = 0;
        //mutex
        list_add(lista_cpu_activas, cpu);
        //mutex
        log_debug(logger, "CPU %d agregada a la lista", cpu->id_cpu);
    }

    return cpu;
}

void registrar_cpu(cpu_conexion_t* cpu) {
    //Ambos hilos de escucha de CPU ejecutan esta funcion al recibir un socket
    //Si la CPU ya tiene ambos sockets, se marca como registrada y se crea el hilo de atencion. Si no esta completa, no se hace nada
    if (cpu->socket_dispatch > 0 && cpu->socket_interrupt > 0 && !cpu->registrada) {
        cpu->registrada = true;
        log_debug(logger, "CPU %d registrada y lista para usarse", cpu->id_cpu);
        crear_hilo_atencion_cpu(cpu); //Se crea hilo de atencion de dispatch para ese CPU
    }
}

void crear_hilo_atencion_cpu(cpu_conexion_t* cpu) {
    pthread_create(&cpu->hilo_atencion, NULL, (void*) atender_CPU, (void*) cpu); //Se crea hilo de atencion de dispatch para ese CPU
    pthread_detach(cpu->hilo_atencion); //Se separa el hilo para que no se quede esperando
    log_debug(logger, "Hilo de atencion creado para CPU %d", cpu->id_cpu);
}

void crear_hilos_escucha_cpu() {
    pthread_t hilo_dispatch, hilo_interrupt;
    //Cada hilo va a estar permanentemente escuchando su socket de la CPU
    pthread_create(&hilo_dispatch, NULL, (void*) aceptar_dispatch, NULL);
    pthread_detach(hilo_dispatch);

    pthread_create(&hilo_interrupt, NULL, (void*) aceptar_interrupt, NULL);
    pthread_detach(hilo_interrupt);
    log_debug(logger, "Hilos de escucha de CPU creados");
}

void* aceptar_dispatch(void* _) {

    while (1) {
        fd_client_cpu_dispatch = esperar_cliente(fd_server_cpu_dispatch,logger,"CPU - DISPATCH");

        int id_cpu;
        recv(fd_client_cpu_dispatch, &id_cpu, sizeof(int), MSG_WAITALL);

        cpu_conexion_t* cpu = buscar_o_crear_cpu(id_cpu);
        cpu->socket_dispatch = fd_client_cpu_dispatch;
        log_debug(logger, "Socket dispatch registrado para CPU %d", cpu->id_cpu);
        registrar_cpu(cpu); //Si ya tiene interrupt, marca la cpu como registrada para ser usada
    }
}

void* aceptar_interrupt(void* _) {

    while (1) {
        fd_client_cpu_interrupt = esperar_cliente(fd_server_cpu_interrupt,logger,"CPU - INTERRUPT");

        int id_cpu;
        recv(fd_client_cpu_interrupt, &id_cpu, sizeof(int), MSG_WAITALL);

        cpu_conexion_t* cpu = buscar_o_crear_cpu(id_cpu);
        cpu->socket_interrupt = fd_client_cpu_interrupt;
        log_debug(logger, "Socket interrupt registrado para CPU %d", cpu->id_cpu);
        registrar_cpu(cpu); //Si ya tiene dispatch, marca la cpu como registrada para ser usada
    }
}
