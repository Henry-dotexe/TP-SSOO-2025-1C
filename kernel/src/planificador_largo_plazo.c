#include "../include/planificadores.h"

/* Funciones para creacion, inicializacion y finalizacion de procesos*/

t_PCB* crear_pcb(char* path, int size_proceso){ 
    t_PCB* pcb = malloc(sizeof(t_PCB)); //Reservo memoria para el PCB
    pcb->pid = nro_procesos; //Genero un PID unico para el proceso
    nro_procesos++; //Aumento el contador de procesos creados
    pcb->program_counter = 0; //Inicializo el contador de programa en 0
    pcb->estado = NEW; 
    for(int i = 0; i < 7; i++) { //Inicializo las metricas de estado y tiempo por estado
        pcb->metricas_estado[i] = 0; 
        pcb->metricas_tiempo_por_estado[i] = 0.0;
    }
    pcb->nombre_archivo = strdup(path); //Copio el nombre del archivo al PCB
    pcb->tamanio_archivo = size_proceso; //Seteo el tamanio del archivo
    //pcb->lista_mutex = list_create(); //TODO Creo la lista de mutex del PCB

    log_debug(logger, "PCB creado con PID %d", pcb->pid);
    return pcb;
}

void crear_proceso_en_NEW(char* path, int size_proceso){ 

    t_PCB* pcb = crear_pcb(path, size_proceso); //Creo el PCB

    //mutex
    list_add(cola_NEW, pcb); //Agrego el PCB a la cola NEW
    //mutex

    log_debug(logger, "Se agrega el PID %d a la cola NEW", pcb->pid);
    //TODO Semaforo para proceso en NEW
}

void inicializar_proceso(t_PCB* pcb){ //TODO Desarrollar funcion
    pcb->estado = READY; //Seteo el estado del proceso a READY
    //mutex
    list_add(cola_READY, pcb); //Agrego el PCB a la cola READY
    //mutex
    log_debug(logger, "Se agrega el PID %d a la cola READY", pcb->pid);
}

t_PCB* planificar_fifo_largo(){
    //mutex
    t_PCB* pcb = list_remove(cola_NEW, 0); //Saco el primer PCB de la cola NEW para inicializarlo
    //mutex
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
    //mutex
    t_PCB* pcb = list_find(lista_PCB, (void*) buscar_pcb_por_pid);
    //mutex
    return pcb;
}

void solicitar_creacion_proceso_a_memoria(int pid, int size_proceso){ //TODO 3er Checkpoint: Completar

    respuesta_memoria = true;

}

//Funciones principales del planificador
void iniciar_procesos(){ 
    //Funcion para hilo de planificador largo plazo que crea los procesos (PCB) en NEW y los pasa a READY
    //Los procesos nuevos solicitados por CPU se crean en la funcion de atender_CPU
    while(1){
        //TODO wait proceso en cola NEW
        t_PCB* pcb = planificar_fifo_largo(); //Obtengo siguiente proceso a ejecutar
        
        solicitar_creacion_proceso_a_memoria(pcb->pid, pcb->tamanio_archivo); //Consulta a memoria por espacio para el archivo
    
        if(!respuesta_memoria_disponible) { 
            log_debug(logger, "Inicializacion de procesos detenida por memoria insuficiente");
            //TODO wait de memoria liberada para inicializar proceso
            log_debug(logger, "Reanudando inicializacion de procesos");
        }
        
        inicializar_proceso(pcb); //Paso a ready el proceso cuando hay espacio en memoria
        
        if(!list_is_empty(cola_NEW)){ //desbloqueo el semaforo para que planifique el siguiente proceso, si lo hay
            //TODO signal proceso en cola NEW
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
        
        t_PCB* pcb = list_remove_by_condition(lista_PCB,_buscar_pcb); //elimino el PCB de la lista de procesos
        //TODO Guardar la lista de metricas del pcb
        //free(pcb->lista_mutex);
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

//void inicializar_semaforos(){}
void avisar_finalizacion_proceso(int pid){ //TODO Desarrollar

}
//void levantar_conexion_memoria(){}