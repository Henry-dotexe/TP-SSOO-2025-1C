#include "../include/planificadores.h"

/*------------------ Funciones de procesos -------------------*/

t_PCB* crear_pcb(char* path, int size_proceso){ 
    t_PCB* pcb = malloc(sizeof(t_PCB)); //Reservo memoria para el PCB
    pcb->pid = nro_procesos; //Genero un PID unico para el proceso
    nro_procesos++; //Aumento el contador de procesos creados
    pcb->program_counter = 0; //Inicializo el contador de programa en 0
    pcb->estado = NEW; 
    for(int i = 0; i < 7; i++) { //Inicializo las metricas de estado y tiempo por estado
        pcb->ME[i] = 0; 
        pcb->MT[i] = 0.0;
    }
    //pcb->nombre_archivo = strdup(path); //En caso de necesitar guardar el nombre del archivo
    pcb->size_proceso = size_proceso; //Seteo el tamanio del archivo


    log_debug(logger, "PCB creado con PID %d", pcb->pid);
    return pcb;
}

void crear_proceso_en_NEW(char* path, int size_proceso){ 

    t_PCB* pcb = crear_pcb(path, size_proceso); //Creo el PCB

    encolar_proceso_en_NEW(pcb); //Encola el proceso en cola_NEW y avisa al planificador
    
    log_info(logger, "## (<%d>) Se crea el proceso - Estado: NEW", pcb->pid);
}

void encolar_proceso_en_NEW(t_PCB* pcb) {
    pthread_mutex_lock(&mutex_cola_NEW);
    list_add(cola_NEW, pcb); 
    pthread_mutex_unlock(&mutex_cola_NEW); 

    sem_post(&sem_proceso_en_NEW); //Señal para indicar que hay un proceso en NEW
    log_debug(logger, "Se agrega el PCB con PID %d a la cola NEW", pcb->pid);
}

void encolar_proceso_en_ready(t_PCB* pcb) {
    //Encola un proceso en READY
    char* estado_actual = nombre_estado_proceso(pcb); 
    log_info(logger, "## (<%d>) Pasa del estado <%s> al estado <%s>", pcb->pid, estado_actual, "READY");
    pcb->estado = READY;
    pthread_mutex_lock(&mutex_cola_READY); 
    list_add(cola_READY, pcb); //Agrego el PCB a la cola READY
    pthread_mutex_unlock(&mutex_cola_READY); //Desbloqueo el mutex
    sem_post(&sem_proceso_en_READY); //Señal para indicar que hay un proceso en READY
    log_debug(logger, "Se agrega el PID %d a la cola READY", pcb->pid);
}

void inicializar_proceso(t_PCB* pcb){
    //Inicializa el proceso pasando de NEW a READY. Esta funcion es solo un wrapper para mejorar entendimiento del codigo segun enunciado.
    encolar_proceso_en_ready(pcb); //Encola el proceso en READY`
}

/*------------- Funciones auxiliares del planificador ------------------*/

void inicializar_semaforos(){ 
    //FIXME Agregar semaforos segun sea necesario
    sem_init(&sem_proceso_en_NEW, 0, 0); //Semaforo para cuando haya al menos un proceso en new
    sem_init(&sem_proceso_en_READY, 0, 0); //Semaforo para cuando haya al menos un proceso en ready
    sem_init(&sem_proceso_terminado, 0, 0); //Semaforo para cuando haya un proceso terminado
    sem_init(&sem_memoria_liberada, 0, 0); //Semaforo para cuando haya memoria liberada para iniciar procesos nuevos
    sem_init(&sem_proceso_finalizado_en_memoria, 0, 0); //Semaforo para cuando se finaliza un proceso en memoria y se libera el PCB asociado
}

t_PCB* planificar_fifo_largo(){
    pthread_mutex_lock(&mutex_cola_NEW);
    t_PCB* pcb = list_remove(cola_NEW, 0); //Saco el primer PCB de la cola NEW para inicializarlo
    pthread_mutex_unlock(&mutex_cola_NEW);
    return pcb;
}

t_PCB* planificar_pmcp_largo(){
    if(!list_is_empty(cola_NEW)){
        //TODO Ordenar cola READY de forma ascendente
        pthread_mutex_lock(&mutex_cola_NEW);
        t_PCB* pcb = list_remove(cola_NEW, 0); //Saco el primer PCB (proceso mas chico despues de ordenar)
        pthread_mutex_unlock(&mutex_cola_NEW);
        return pcb;
    }
}

t_PCB* buscar_PCB(int pid){ 
    //Busca el PCB en la lista de procesos
    void buscar_pcb_por_pid(void* elemento){
        t_PCB* pcb = (t_PCB*) elemento;
        return pcb->pid == pid;
    };
    t_PCB* pcb = list_find(lista_PCB, (void*) buscar_pcb_por_pid);
    return pcb;
}

int solicitar_creacion_proceso_a_memoria(int pid, int size_proceso){
    //Retorna true si la memoria tiene espacio para el proceso, false si no hay espacio

    fd_memoria = crear_conexion(valores_kernel.ip_memoria, valores_kernel.puerto_memoria, logger, "MEMORIA");
    t_paquete* paquete = crear_paquete(CREAR_PROCESO);
    agregar_a_paquete(paquete, &pid, sizeof(int)); //Agrego el PID del proceso al paquete
    agregar_a_paquete(paquete, &size_proceso, sizeof(int)); //Agrego el tamanio del proceso al paquete
    enviar_paquete(paquete, fd_memoria); //Envio el paquete a memoria
    eliminar_paquete(paquete); //Libero el paquete

    int respuesta;
    recv(fd_memoria, &respuesta, sizeof(int), MSG_WAITALL); //Espera la respuesta de memoria

    close(fd_memoria); //Cierro la conexion con memoria

    return respuesta; 
}

void avisar_finalizacion_proceso(int pid){ 
    //Envio a memoria que el proceso con PID pid ha finalizado y se libera la memoria
    fd_memoria = crear_conexion(valores_kernel.ip_memoria, valores_kernel.puerto_memoria, logger, "MEMORIA");
    t_paquete* paquete = crear_paquete(FINALIZAR_PROCESO);
    agregar_a_paquete(paquete, &pid, sizeof(int)); //Agrego el PID del proceso al paquete
    enviar_paquete(paquete, fd_memoria); //Envio el paquete a memoria
    eliminar_paquete(paquete); //Libero el paquete
    int respuesta;
    recv(fd_memoria, &respuesta, sizeof(int), MSG_WAITALL); //Espera la respuesta de memoria sobre eliminacion de proceso
    close(fd_memoria); 
    sem_post(&sem_proceso_finalizado_en_memoria); //Habilito que el PCB se elimine en hilo de terminacion
}

void eliminar_proceso(int pid){
    //Elimina el proceso de lista_PCB desde su pid.
    bool _buscar_pcb(void* ptr){
        t_PCB* pcb = (t_PCB*) ptr;
        return pcb->pid == pid;
    };
    pthread_mutex_lock(&mutex_lista_PCB); 
    t_PCB* pcb = list_remove_by_condition(lista_PCB,_buscar_pcb); //elimino el PCB de la lista de procesos
    pthread_mutex_unlock(&mutex_lista_PCB);
    
    log_debug(logger, "Se ha eliminado el proceso <%d> de la lista de procesos activos",pcb->pid);
}

void encolar_proceso_terminado(t_PCB* pcb){
    //Encola el proceso en la cola EXIT
    pthread_mutex_lock(&mutex_proceso_terminado);
    list_add(cola_EXIT, pcb); //Agrego el PCB a la cola EXIT
    pthread_mutex_unlock(&mutex_proceso_terminado);
    sem_post(&sem_proceso_terminado); //Señal para indicar que hay un proceso terminado
    log_debug(logger, "Se ha encolado el proceso <%d> en la cola EXIT",pcb->pid);
}

/*------------- Funciones principales del planificador ------------------*/

void iniciar_procesos(){ 
    //Funcion para hilo de planificador largo plazo que crea los procesos (PCB) en NEW y los pasa a READY
    //Los procesos nuevos solicitados por syscall se crean en la funcion de atender_CPU y este hilo los inicializa
    while(1){
        t_PCB* pcb = NULL;
        sem_wait(&sem_proceso_en_NEW); //Espera a que haya al menos un proceso en NEW

        if(!list_is_empty(cola_SUSPENDED_READY)){ 
            //Si hay procesos en la cola SUSPENDED_READY se priorizan
            pthread_mutex_lock(&mutex_cola_SUSPENDED_READY);
            pcb = list_remove(cola_SUSPENDED_READY, 0); 
            pthread_mutex_unlock(&mutex_cola_SUSPENDED_READY);
            //log_debug(logger, "Se ha reanudado el proceso con PID %d desde SUSPENDED_READY", pcb->pid);
            
        }else {
            //Si la cola SUSP_READY esta vacia, se inicializan procesos de cola_NEW segun el algoritmo de largo plazo
            switch(valores_kernel.algoritmo_largo_plazo){
                case FIFO:
                    pcb = planificar_fifo_largo(); 
                    break;
                case PMCP:
                    pcb = planificar_fifo_largo(); 
                    break;
                default:
                    log_error(logger, "Algoritmo de planificacion largo plazo no valido");
                    break;
            }
        }
        if(solicitar_creacion_proceso_a_memoria(pcb->pid, pcb->size_proceso) == -1){ 
            
            if(valores_kernel.algoritmo_largo_plazo == PMCP){ 
                encolar_proceso_en_NEW(pcb); //Si no hay espacio, se encola el proceso de nuevo
                continue; //Reinicio ciclo while para intentar con el siguiente proceso
            }
            
            log_debug(logger, "Inicializacion de procesos detenida por memoria insuficiente");
            sem_wait(&sem_memoria_liberada); //Espera a que termine un proceso y se libere memoria
            log_debug(logger, "Reanudando inicializacion de procesos");
        }
        
        inicializar_proceso(pcb); //Paso a ready el proceso cuando hay espacio en memoria
        
        if(!list_is_empty(cola_NEW)){ //desbloqueo el semaforo para que planifique el siguiente proceso, si lo hay
            sem_post(&sem_proceso_en_NEW); 
        }
    }
}

void terminar_procesos(){ 
    //Funcion para hilo de planificador largo plazo que finaliza los procesos en cola EXIT

    while(1){
        sem_wait(&sem_proceso_terminado); //Espera a que haya un proceso en cola EXIT
        sem_wait(&sem_proceso_finalizado_en_memoria); //Espera a que la memoria finalice el proceso de su lado

        pthread_mutex_lock(&mutex_proceso_terminado);
        t_PCB* pcb = list_remove(cola_EXIT, 0);
        pthread_mutex_unlock(&mutex_proceso_terminado);

        eliminar_proceso(pcb->pid); //Elimina el proceso de la lista de procesos activos

        log_info(logger, "## (<%d>) - Métricas de estado: NEW (%d) (%f), READY (%d) (%f), EXEC (%d) (%f), BLOCKED (%d) (%f), SUSPENDED BLOCKED (%d) (%f), SUSPENDED READY (%d) (%f)",pcb->pid,pcb->ME[0],pcb->MT[0],pcb->ME[1],pcb->MT[1],pcb->ME[2],pcb->MT[2],pcb->ME[3],pcb->MT[3],pcb->ME[4],pcb->MT[4],pcb->ME[5],pcb->MT[5],pcb->ME[6],pcb->MT[6]);
        log_info(logger, "## (<%d>) - Finaliza el proceso", pcb->pid);

        free(pcb);
        
        sem_post(&sem_memoria_liberada); //Señal para indicar que se libero memoria y puede inicializarse un nuevo proceso
        log_debug(logger, "Memoria liberada para nuevos procesos");
    }

}

void crear_hilos_planificador_largo_plazo(){
    pthread_t hilo_new, hilo_exit;

    pthread_create(&hilo_new, NULL, (void*) iniciar_procesos, NULL);
    pthread_detach(hilo_new);

    pthread_create(&hilo_exit, NULL, (void*) terminar_procesos, NULL);
    pthread_detach(hilo_exit);

    log_debug(logger, "Hilos de planificacion largo plazo creado");
}


