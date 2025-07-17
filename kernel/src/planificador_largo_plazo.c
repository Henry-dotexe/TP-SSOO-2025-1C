#include "../include/planificadores.h"

/* Funciones para creacion, inicializacion y finalizacion de procesos*/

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
    pcb->nombre_archivo = strdup(path); //Copio el nombre del archivo al PCB
    pcb->tamanio_archivo = size_proceso; //Seteo el tamanio del archivo


    log_debug(logger, "PCB creado con PID %d", pcb->pid);
    return pcb;
}

void crear_proceso_en_NEW(char* path, int size_proceso){ 

    t_PCB* pcb = crear_pcb(path, size_proceso); //Creo el PCB

    pthread_mutex_lock(&mutex_cola_NEW); //Mutex para evitar condiciones de carrera al agregar el PCB a la cola NEW
    list_add(cola_NEW, pcb); //Agrego el PCB a la cola NEW
    pthread_mutex_unlock(&mutex_cola_NEW); //Desbloqueo el mutex
    
    sem_post(&sem_proceso_en_NEW); //Señal para indicar que hay un proceso en NEW

    log_debug(logger, "Se agrega el PID %d a la cola NEW", pcb->pid);
    
}

void inicializar_proceso(t_PCB* pcb){
    //Inicializa el proceso pasando de NEW a READY
    pcb->estado = READY; //Seteo el estado del proceso a READY
   
    pthread_mutex_lock(&mutex_cola_READY); 
    list_add(cola_READY, pcb); //Agrego el PCB a la cola READY
    pthread_mutex_unlock(&mutex_cola_READY); //Desbloqueo el mutex
    
    log_debug(logger, "Se agrega el PID %d a la cola READY", pcb->pid);
}

t_PCB* planificar_fifo_largo(){
    pthread_mutex_lock(&mutex_cola_NEW);
    t_PCB* pcb = list_remove(cola_NEW, 0); //Saco el primer PCB de la cola NEW para inicializarlo
    pthread_mutex_unlock(&mutex_cola_NEW);
    return pcb;
}

void planificar_pmcp_largo(){ //TODO 3er Checkpoint: Desarrollar

}

//Funciones auxiliares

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
    //TODO Iniciar conexion
    t_paquete* paquete = crear_paquete(CREAR_PROCESO);
    agregar_a_paquete(paquete, &pid, sizeof(int)); //Agrego el PID del proceso al paquete
    agregar_a_paquete(paquete, &size_proceso, sizeof(int)); //Agrego el tamanio del proceso al paquete
    enviar_paquete(paquete, fd_memoria); //Envio el paquete a memoria
    eliminar_paquete(paquete); //Libero el paquete


    int respuesta;
    recv(fd_memoria, &respuesta, sizeof(int), MSG_WAITALL); //Espera la respuesta de memoria
    return respuesta; 
}

//Funciones principales del planificador
void iniciar_procesos(){ 
    //Funcion para hilo de planificador largo plazo que crea los procesos (PCB) en NEW y los pasa a READY
    //Los procesos nuevos solicitados por CPU se crean en la funcion de atender_CPU
    while(1){
        sem_wait(&sem_proceso_en_NEW); //Espera a que haya al menos un proceso en NEW
        t_PCB* pcb = planificar_fifo_largo(); //Obtengo siguiente proceso a ejecutar de la cola NEW
        
        bool respuesta = solicitar_creacion_proceso_a_memoria(pcb->pid, pcb->tamanio_archivo); //Consulta a memoria por espacio para el archivo
    
        if(!respuesta) { 
            log_debug(logger, "Inicializacion de procesos detenida por memoria insuficiente");
            sem_wait(&sem_memoria_liberada); //Espera a que termine un proceso y se libere memoria
            log_debug(logger, "Reanudando inicializacion de procesos");
        }
        
        inicializar_proceso(pcb); //Paso a ready el proceso cuando hay espacio en memoria
        
        if(!list_is_empty(cola_NEW)){ //desbloqueo el semaforo para que planifique el siguiente proceso, si lo hay
            sem_post(&sem_proceso_en_NEW); //Señal para indicar que hay un proceso en NEW
        }
    }
    
}

void terminar_procesos(){ 
    
    bool _buscar_pcb(void* ptr){
        t_PCB* pcb = (t_PCB*) ptr;
        return pcb->pid == pid;
    };

    while(1){
        //TODO wait confirmacion de memoria sobre fin de proceso
        int pid = 0; //TODO Recibir PID del proceso a finalizar desde Memoria
        sem_wait(&sem_proceso_terminado); //Espera a que haya un proceso terminado para eliminarlo
        //mutex
        pthread_mutex_lock(&mutex_lista_PCB); 
        t_PCB* pcb = list_remove_by_condition(lista_PCB,_buscar_pcb); //elimino el PCB de la lista de procesos
        pthread_mutex_unlock(&mutex_lista_PCB);
        log_info(logger, "## (<%d>) - Métricas de estado: NEW (%d) (%f), READY (%d) (%f), EXEC (%d) (%f), BLOCKED (%d) (%f), SUSPENDED BLOCKED (%d) (%f), SUSPENDED READY (%d) (%f)",pcb->pid,pcb->ME[0],pcb->MT[0],pcb->ME[1],pcb->MT[1],pcb->ME[2],pcb->MT[2],pcb->ME[3],pcb->MT[3],pcb->ME[4],pcb->MT[4],pcb->ME[5],pcb->MT[5],pcb->ME[6],pcb->MT[6]);
        log_info(logger, "Se finaliza el proceso con PID %d", pcb->pid);
        free(pcb);
        //TODO Loguear metricas de proceso finalizado
        
        if(list_is_empty(cola_SUSPENDED_READY)){
            //TODO signal memoria liberada para iniciar procesos nuevos
        }else{
            //TODO signal memoria liberada para inicializar procesos en estado SUSPENDED READY
        }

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

void inicializar_semaforos(){ //TODO Terminar

    sem_init(&sem_proceso_en_NEW, 0, 0); //Semaforo para cuando haya al menos un proceso en new
    sem_init(&sem_memoria_liberada, 0, 0); //Semaforo para cuando haya memoria liberada para iniciar procesos nuevos
}


void avisar_finalizacion_proceso(int pid){ //TODO Desarrollar
    //Envio a memoria que el proceso con PID pid ha finalizado y se libera la memoria
    t_paquete* paquete = crear_paquete(FINALIZAR_PROCESO);
    agregar_a_paquete(paquete, &pid, sizeof(int)); //Agrego el PID del proceso al paquete
    enviar_paquete(paquete, fd_memoria); //Envio el paquete a memoria
    eliminar_paquete(paquete); //Libero el paquete

    sem_post(&sem_proceso_terminado); //Señal para indicar que hay un proceso terminado
}
//void levantar_conexion_memoria(){}