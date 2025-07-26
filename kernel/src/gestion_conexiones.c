#include "../include/kernel.h"

/* CPU (Dispositivo)*/

cpu_conexion_t* buscar_o_crear_cpu(int id_cpu) { 
    
    void* buscar_cpu_por_id(void* elemento) {
        cpu_conexion_t* cpu = (cpu_conexion_t*) elemento;
        return cpu->id_cpu == id_cpu;
    };
    
    cpu_conexion_t* cpu = list_find(lista_cpu_activas, (void*) buscar_cpu_por_id); //Busca la CPU por id y la retorna. Retorna NULL si no existe

    if (cpu == NULL) { //Si no existe la CPU, se crea
        cpu = malloc(sizeof(cpu_conexion_t)); //TODO Duda: Se puede desconectar una cpu a mitad de la ejecucion? En tal caso debe haber logica para liberar estas estructuras. 
        cpu->id_cpu = id_cpu;
        cpu->socket_dispatch = -1;
        cpu->socket_interrupt = -1;
        cpu->estado = CPU_LIBRE;
        cpu->registrada = false;
        cpu->hilo_atencion = 0;
        cpu->proceso_ejecutando = NULL; 
        
        pthread_mutex_lock(&mutex_lista_cpu_activas);
        list_add(lista_cpu_activas, cpu);
        pthread_mutex_unlock(&mutex_lista_cpu_activas);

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
        sem_post(&sem_cpu_libre); //Aumento el semaforo de CPU libre para que pueda ser usada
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
        
        int id_cpu = recibir_handshake(fd_client_cpu_dispatch, logger);//Recibo el id de CPU para identificarla
        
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
        int id_cpu = recibir_handshake(fd_client_cpu_dispatch, logger); //Recibo el id de CPU para identificarla

        //Chequeo si la CPU ya existe. Si no existe, la creo y asigno el socket.
        cpu_conexion_t* cpu = buscar_o_crear_cpu(id_cpu);
        cpu->socket_interrupt = fd_client_cpu_interrupt;
        log_debug(logger, "Socket interrupt registrado para CPU %d", cpu->id_cpu);
        registrar_cpu(cpu); //Si ya tiene dispatch, marca la cpu como registrada para ser usada
    }
}

cpu_conexion_t* buscar_cpu_libre() {

    for (int i = 0; i < list_size(lista_cpu_activas); i++) {
        cpu_conexion_t* cpu = list_get(lista_cpu_activas, i);
        if (cpu->estado == CPU_LIBRE && cpu->registrada) { //Si la CPU esta libre y registrada
            sem_wait(&sem_cpu_libre); //resto un cpu libre
            return cpu;
        }
    }
    return NULL;
}

bool hay_cpu_libre() {
    //Retorna true si hay al menos una CPU libre
    for (int i = 0; i < list_size(lista_cpu_activas); i++) {
        cpu_conexion_t* cpu = list_get(lista_cpu_activas, i);
        if (cpu->estado == CPU_LIBRE && cpu->registrada) {
            return true;
        }
    }
    return false;
}

void liberar_cpu(cpu_conexion_t* cpu) {
    cpu->estado = CPU_LIBRE;
    cpu->proceso_ejecutando = NULL; //reinicio el valor del proceso que estaba ejecutando
    log_debug(logger, "CPU %d liberada", cpu->id_cpu);
    sem_post(&sem_cpu_libre); //Aviso que se acaba de liberar un cpu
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
        recv(socket, *nombre_dispositivo, sizeof(nombre_dispositivo), MSG_WAITALL);
        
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
    io_conexion_t* io = malloc(sizeof(io_conexion_t)); 
    io->socket = -1;
    io->cola_io = queue_create(); //Cola de procesos esperando por el dispositivo
    io->estado = IO_LIBRE;
    io->pid_ejecutando = -1; //-1 para ningun proceso ejecutandose
    io->hilo_atencion = 0; //Hilo de atencion no creado

    return io;
}

void atender_io(void* arg){
    int respuesta;
    t_peticion_io peticion;
    io_conexion_t* io = (io_conexion_t*) arg;
    log_debug(logger, "Atendiendo IO %s", io->nombre);
    
    while(1) {
        
        if(!queue_is_empty(io->cola_io)) { //Si hay peticiones en la cola se procesa la primera
            peticion = queue_pop(io->cola_io);
            io->estado = IO_OCUPADA;
            io->pid_ejecutando = peticion.pid; 
            send(dispositivo_io->socket, &peticion, sizeof(t_peticion_io), 0); //Envio la peticion al dispositivo IO
            int bytes_recibidos = recv(io->socket, &respuesta, sizeof(int), MSG_WAITALL); //Recibo respuesta del IO (debe ser IO_TERMINADA si termino de ejecutar alguna peticion)
            if(bytes_recibidos <= 0) {
                log_error(logger, "Desconexion del dispositivo IO %s", io->nombre);
                respuesta = IO_DESCONECTADA;
            }
        }else{
            respuesta = -1; //Reinicio valor de respuesta
        }

        switch(respuesta) {

            case IO_TERMINADA:
                log_info(logger, "## (<%d>) finalizó IO y pasa a READY", peticion.pid);
                desbloquear_proceso(peticion.pid); //Desbloqueo el proceso en la cola de bloqueados
                io->estado = IO_LIBRE;
                io->pid_ejecutando = -1; //Seteo el PID del proceso que esta usando el IO a -1 (ninguno)
                break;
            case IO_DESCONECTADA:
            eliminar_dispositivo_io(io); //Elimina el IO de la lista de IO activas
            log_debug(logger, "Se elimino el dispositivo IO %s de la lista de dispositivos", io->nombre);
                return; //Salir del bucle si el dispositivo se desconecta
            case -1:
                //No hay peticiones en la cola, se espera a que llegue una nueva
                break;
            default:
                log_error(logger, "Respuesta desconocida del dispositivo IO %s: %d", io->nombre, respuesta);
                break;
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

void eliminar_dispositivo_io(io_conexion_t* io) {
    //Elimina un dispositivo IO de la lista de IO activas y libera memoria
    bool mismo_nombre(void* elemento) {
        io_conexion_t* otro_io = (io_conexion_t*) elemento;
        return strcmp(otro_io->nombre, io->nombre) == 0;
    };
     list_remove_and_destroy_by_condition(lista_io_activas, mismo_nombre, (void*) destruir_io); //Elimina el IO de la lista y libera memoria
}

void destruir_io(void* elemento) {
    io_conexion_t* io = (io_conexion_t*) elemento;
    close(io->socket);
    free(io->nombre);
    queue_destroy_and_destroy_elements(io->cola_io, free);
    free(io);
}

/* Memoria */

void solicitar_memory_dump(t_PCB* pcb) {
    int respuesta_dump = 0;
    bloquear_proceso(pcb); //Bloquea el proceso hasta que se reciba la respuesta de memoria
    fd_memoria = crear_conexion(valores_kernel.ip_memoria, valores_kernel.puerto_memoria, logger, "MEMORIA");
    t_paquete* paquete = crear_paquete(HACER_DUMP);
    agregar_a_paquete(paquete, &pcb->pid, sizeof(int)); //Agrego el PID del proceso al paquete
    enviar_paquete(paquete, fd_memoria); //Envio el paquete a memoria
    eliminar_paquete(paquete); //Libero el paquete
    bloquear_proceso(pcb);
    
    int bytes_recibidos = recv(fd_memoria, &respuesta_dump, sizeof(int), MSG_WAITALL); //Espera la respuesta de memoria sobre el dump del proceso
    if(bytes_recibidos <= 0) {
        log_error(logger, "Error al recibir respuesta de memoria para el dump del proceso <%d>", pcb->pid);
        respuesta_dump = 0; //Si hubo error, se considera que no se pudo hacer el dump
    }
    if(respuesta_dump > 0){
        desbloquear_proceso(pcb); //Desbloqueo el proceso y lo mando a READY
    }else{
        log_debug(logger, "Se finaliza el proceso <%d> por error de dump", pcb->pid);
        encolar_proceso_terminado(pcb);
        avisar_finalizacion_proceso(proceso_recibido->pid);
    }
}

void avisar_suspension_a_memoria(t_PCB* pcb,bool suspendido) {
    //Envía aviso a memoria para suspender o reanudar el proceso
    op_code operacion = suspendido ? SUSPENDER_PROCESO : REANUDAR_PROCESO; //Si suspendido es true, se envía SUSPENDER_PROCESO, si es false se envía OK_FIN_PROCESO
    fd_memoria = crear_conexion(valores_kernel.ip_memoria, valores_kernel.puerto_memoria, logger, "MEMORIA");
    t_paquete* paquete = crear_paquete(operacion);
    agregar_a_paquete(paquete, &pcb->pid, sizeof(int)); //Agrego el PID del proceso al paquete
    enviar_paquete(paquete, fd_memoria); //Envio el paquete a memoria
    eliminar_paquete(paquete); //Libero el paquete
    log_debug(logger, "Aviso de suspension enviado a memoria para el proceso <%d>", pcb->pid);
}