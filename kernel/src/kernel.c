#include "../include/kernel.h"

int main(int argc, char* argv[]) {
    
    //------------------------------ INICIO ----------------------------//
    cargar_configuracion("../kernel.config");

	logger = iniciar_logger("../log_kernel.log", "Modulo KERNEL", valores_kernel.log_level);

    //Inicializaciones
    lista_cpu_activas = list_create();
    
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

    //inicializar_semaforos();
    //crear_hilo_planificador_corto_plazo();
    //crear_hilo_planificador_largo_plazo(); 
    //
    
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
    //TODO Completar liberacion de listas segun avance desarrollo. Considerar liberacion de sub-listas en caso de haberlas.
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
        cpu = malloc(sizeof(cpu_conexion_t)); //TODO Duda: Se puede desconectar una cpu a mitad de la ejecucion? En tal caso debe haber logica para liberar estructuras estas estructuras. 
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

void crear_hilo_escucha_io(){
    pthread_t hilo_io;
    pthread_create(&hilo_io, NULL, (void*) aceptar_io, NULL);
    pthread_detach(hilo_io);
    log_debug(logger, "Hilo de escucha de IO creado");
}

void *aceptar_io(void* _){
    while (1) {
        fd_client_io = esperar_cliente(fd_server_io,logger,"IO");
        recibir_handshake(fd_client_io, logger);
        //Recibo el id de IO para identificarla
        char nombre_dispositivo[64];
        recv(socket, nombre_dispositivo, sizeof(nombre_dispositivo), MSG_WAITALL);
        
        //Creacion de la estructura de IO
        io_conexion_t* io = crear_io();
        io->socket = fd_client_io;
        io->nombre = strdup(nombre_dispositivo);

        list_add(lista_io_activas, io);
        crear_hilo_atencion_io(io); //Se crea hilo de atencion para el dispositivo
        
        log_debug(logger, "Dispositivo IO %s agregado a la lista", io->nombre);
    }
}

io_conexion_t* crear_io(){
    io_conexion_t* io = malloc(sizeof(io_conexion_t)); //TODO Duda: Se puede desconectar un IO a mitad de la ejecucion? En tal caso debe haber logica para liberar estructuras estas estructuras. 
    io->socket = -1;
    io->cola_io = queue_create(); //Creo la cola de espera del IO
    //TODO Chequear si no se necesita nada mas
    return io;
}

void atender_io(void* arg){ //TODO Completar logica de atencion de IO
    io_conexion_t* io = (io_conexion_t*) arg;
    log_debug(logger, "Atendiendo IO %s", io->nombre);
    
    while(1) {
        //Primero chequeo si hay peticiones en la cola de espera
        if(!queue_is_empty(io->cola_io)) { //Si la cola de espera tiene elementos se desbloquea el primer PCB de la cola
            //mutex
            t_peticion_io peticion = queue_pop(io->cola_io); //Desencolar el primer PCB de la cola
            //mutex
            send(dispositivo_io->socket, &peticion, sizeof(t_peticion_io), 0); //Envio la peticion al dispositivo IO
        }
        //Recibo respuesta del IO (debe ser IO_TERMINADA si termino de ejecutar alguna peticion)
        int respuesta;
        recv(io->socket, &respuesta, sizeof(int), MSG_WAITALL); //Espera por peticiones
        if(respuesta == IO_TERMINADA) {
            log_info(logger, "## PID: %d - Fin de IO", peticion.pid);
        }
    }

}

void crear_hilo_atencion_io(io_conexion_t* io) {
    pthread_create(&io->hilo_atencion, NULL, (void*) atender_io, (void*) io); //Se crea hilo de atencion para el dispositivo
    pthread_detach(io->hilo_atencion); //Se separa el hilo para que no se quede esperando
    log_debug(logger, "Hilo de atencion creado para IO %s", io->nombre);
}

void* aceptar_dispatch(void* _) {

    while (1) {
        fd_client_cpu_dispatch = esperar_cliente(fd_server_cpu_dispatch,logger,"CPU - DISPATCH");
        //TODO Duda: se recibe handshake por cada CPU? O se crea logica para reconocimiento mediante la recepcion del id de CPU?
        
        //Recibo el id de CPU para identificarla
        int id_cpu;
        recv(fd_client_cpu_dispatch, &id_cpu, sizeof(int), MSG_WAITALL);

        //Chequeo si la CPU ya existe. Si no existe, la creo y asigno el socket.
        cpu_conexion_t* cpu = buscar_o_crear_cpu(id_cpu);
        cpu->socket_dispatch = fd_client_cpu_dispatch;
        log_debug(logger, "Socket dispatch registrado para CPU %d", cpu->id_cpu);
        registrar_cpu(cpu); //Si ya tiene interrupt, marca la cpu como registrada para ser usada
    }
}

void* aceptar_interrupt(void* _) {

    while (1) {
        fd_client_cpu_interrupt = esperar_cliente(fd_server_cpu_interrupt,logger,"CPU - INTERRUPT");

        //Recibo el id de CPU para identificarla
        int id_cpu;
        recv(fd_client_cpu_interrupt, &id_cpu, sizeof(int), MSG_WAITALL);

        //Chequeo si la CPU ya existe. Si no existe, la creo y asigno el socket.
        cpu_conexion_t* cpu = buscar_o_crear_cpu(id_cpu);
        cpu->socket_interrupt = fd_client_cpu_interrupt;
        log_debug(logger, "Socket interrupt registrado para CPU %d", cpu->id_cpu);
        registrar_cpu(cpu); //Si ya tiene dispatch, marca la cpu como registrada para ser usada
    }
}
