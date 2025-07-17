#include "../include/kernel.h"

/* CPU (Dispositivo)*/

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

/* Dispositivos IO */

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
    io->estado = IO_LIBRE;
    io->pid_ejecutando = -1; //Seteo el PID del proceso que esta usando el IO a 0 (ninguno)
    return io;
}

void atender_io(void* arg){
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
            desbloquear_proceso(peticion.pid); //Desbloqueo el proceso en la cola de bloqueados
            t_PCB* pcb = buscar_PCB(peticion.pid); //Busco el PCB del proceso que termino de usar el IO
            list_add(cola_READY, pcb); //Agrego el PCB a la cola de ready
        }else{
            //TODO Completar logica de atencion de IO
        }
    }

}

void crear_hilo_atencion_io(io_conexion_t* io) {
    pthread_create(&io->hilo_atencion, NULL, (void*) atender_io, (void*) io); //Se crea hilo de atencion para el dispositivo
    pthread_detach(io->hilo_atencion); //Se separa el hilo para que no se quede esperando
    log_debug(logger, "Hilo de atencion creado para IO %s", io->nombre);
}

io_conexion_t* existe_dispositivo_IO(char* nombre_dispositivo) {

    void* buscar_dispositivo_io(void* elemento) {
        io_conexion_t* io = (io_conexion_t*) elemento;
        return strcmp(io->nombre, nombre_dispositivo) == 0;
    };
    
    io_conexion_t* dispositivo_io = list_find(lista_io_activas, (void*) buscar_dispositivo_io);
    
    return dispositivo_io;
}


