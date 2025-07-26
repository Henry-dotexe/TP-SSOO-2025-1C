#include "../include/planificadores.h"

//Dispatch/Desalojo

void desalojar_proceso_en_ejecucion(cpu_conexion_t* cpu) {
    //Funcion usada por SJF/SRT

    t_PCB* pcb_desalojado = cpu->proceso_ejecutando; //Proceso que se esta ejecutando en la CPU
    send(cpu->socket_interrupt, &pcb_desalojado->pid, sizeof(int), 0); //Envio el PID del proceso que se esta desalojando 
    recv(cpu->socket_interrupt, &pcb_desalojado->program_counter, sizeof(int), MSG_WAITALL); //Recibo el valor nuevo del program counter //TODO Chequear este envio desde CPU
    temporal_stop(proceso_recibido->MT[EXEC]); //Detengo el timer de estado EXEC
    temporal_stop(proceso_recibido->timer_ultima_rafaga); //Detengo el timer de la rafaga actual
    liberar_cpu(cpu);
    encolar_proceso_en_READY(pcb_desalojado); //Encola el proceso desalojado en READY
    log_debug(logger, "## (<%d>) - Desalojado por algoritmo SJF/SRT", pcb_desalojado->pid);
} 

void dispatch(t_PCB* proceso_a_ejecutar, cpu_conexion_t* cpu_recibida) {
    //Esta funcion se encarga de hacer el dispatch a la CPU. Si no se recibe CPU a la que retornar el proceso se busca una CPU libre cualquiera.
    cpu_conexion_t* cpu = NULL;
    if(cpu_recibida != NULL) { 
        cpu = buscar_o_crear_cpu(cpu_recibida->id_cpu); //Se busca la misma CPU que ya estaba ejecutando el proceso
    }else{
        cpu = buscar_cpu_libre(); //Busca una CPU libre para hacer el dispatch. Se bloquea por semaforo si no hay CPU libres

        cpu->proceso_ejecutando = proceso_a_ejecutar; //Asigno el proceso a la CPU
        temporal_stop(proceso_a_ejecutar->MT[READY]); //Detengo el timer de READY
        proceso_a_ejecutar->status = "EXEC";
        proceso_a_ejecutar->ME[EXEC]++; //Aumento la metrica de estado EXEC
        
    }
    cpu->estado = CPU_OCUPADA; //Marca la CPU como ocupada
    proceso_a_ejecutar->cpu_asignada = cpu; //Asigno la CPU al proceso que se esta ejecutando
    
    //Envio del proceso empaquetado a CPU e inicio de timers

    t_paquete* paquete = crear_paquete(CPU_DISPATCH);
    agregar_a_paquete(paquete, &proceso_a_ejecutar->pid, sizeof(int));
    agregar_a_paquete(paquete, &proceso_a_ejecutar->program_counter, sizeof(int));
    
    if(cpu_recibida == NULL){
        temporal_destroy(proceso_a_ejecutar->timer_ultima_rafaga); //Libero el timer de la rafaga anterior
        proceso_a_ejecutar->timer_ultima_rafaga = temporal_create(); //Creo e inicio el timer de la rafaga actual
    }else{
        temporal_resume(proceso_a_ejecutar->timer_ultima_rafaga); //Reanudo el timer de la rafaga actual
    }
    temporal_resume(proceso_a_ejecutar->MT[EXEC]); //Inicio el timer de EXEC

    enviar_paquete(paquete, cpu->socket_dispatch); //Envio proceso (PID + PC) a la CPU libre encontrada
    eliminar_paquete(paquete); 

}

//Bloqueo de procesos

void bloquear_proceso(t_PCB* pcb, char* dispositivo_io){
    
    log_info(logger, "## (<%d>) Pasa del estado EXEC al estado BLOCKED", pcb->pid);
    
    temporal_stop(pcb->MT[pcb->estado]); //Detengo el timer de estado actual
    pcb->estado = BLOCKED; //Seteo el estado del proceso a BLOCKED
    pcb->ME[BLOCKED]++; //Aumento la metrica de estado BLOCKED
    temporal_resume(pcb->MT[BLOCKED]); //Inicio el timer de estado BLOCKED 

    //Inicio timer de suspension
    pthread_t hilo_timer_suspended;
    pthread_create(&hilo_timer_suspended, NULL, (void*) esperar_timer_suspended, pcb); //Inicia un hilo para esperar el timer de suspended
    pthread_detach(hilo_timer_suspended); 

    //Agrego el PCB a la cola de bloqueados
    pthread_mutex_lock(&mutex_cola_BLOCKED);
    list_add(cola_BLOCKED, pcb); //Agrego el PCB a la cola de bloqueados
    pthread_mutex_unlock(&mutex_cola_BLOCKED);
    
    log_info(logger, "## (<%d>) - Bloqueado por IO: <%s>", pcb->pid, dispositivo_io);

    log_debug(logger, "Se agrega el PID %d a la cola de bloqueados", pcb->pid);
} 

void desbloquear_proceso(int pid){

    bool _buscar_pcb(void* ptr){
        t_PCB* pcb = (t_PCB*) ptr;
        return pcb->pid == pid;
    };
    t_PCB* pcb = buscar_PCB(pid); //Busco el PCB por PID
    if(pcb->estado == SUSPENDED_BLOCKED) {
        log_debug(logger, "El proceso <%d> se desencola de SUSPENDED_READY",pcb->pid);
        pthread_mutex_lock(&mutex_cola_SUSPENDED_BLOCKED);
        list_remove_by_condition(cola_SUSPENDED_BLOCKED, _buscar_pcb);
        pthread_mutex_unlock(&mutex_cola_SUSPENDED_BLOCKED);
        avisar_suspension_a_memoria(pcb,false); //Envía aviso a memoria para desuspender el proceso
        encolar_proceso_en_SUSPENDED_READY(pcb);
        return; //Si el proceso no esta en estado BLOCKED, no se puede desbloquear
    }else{
        pthread_mutex_lock(&mutex_cola_BLOCKED); 
        t_PCB* pcb_desbloqueado = list_remove_by_condition(cola_BLOCKED,_buscar_pcb);
        pthread_mutex_unlock(&mutex_cola_BLOCKED);
    
        encolar_proceso_en_READY(pcb_desbloqueado); //Encola el proceso en READY
    
        log_debug(logger,"Se ha desbloqueado el proceso con ID:%d",pcb->pid);
    }
}

//Planificadores

void planificar_fifo_corto(){
    //Se manda a ejecutar el primer proceso de la cola de ready
    //Si no hay procesos en la cola de ready, se espera a que llegue uno nuevo
    while(1){ 
        sem_wait(&sem_proceso_en_READY); //Espera a que haya al menos un proceso en READY
        
        pthread_mutex_lock(&mutex_cola_READY); 
        t_PCB* proceso_a_ejecutar = list_remove(cola_READY, 0); //Saco el primer PCB de la cola de ready
        pthread_mutex_unlock(&mutex_cola_READY);

        dispatch(proceso_a_ejecutar);
        log_debug(logger, "Se hace dispatch del proceso con PID %d", proceso_a_ejecutar->pid);
        
    }
    
}

void planificar_sjf(){

    while(1){
        sem_wait(&sem_proceso_en_READY); //Espera a que haya al menos un proceso en READY
        
        pthread_mutex_lock(&mutex_cola_READY);
        t_PCB* proceso_a_ejecutar = list_remove(cola_READY, 0); //Saco el primer PCB de la cola de ready
        pthread_mutex_unlock(&mutex_cola_READY);

        dispatch(proceso_a_ejecutar);
        log_debug(logger, "Se hace dispatch del proceso con PID %d", proceso_a_ejecutar->pid);
    }
} //TODO Desarrollar funcion

void planificar_sjf_con_desalojo(){

} //TODO Desarrollar funcion

/*-------------- Funcion principal de planificador corto plazo ------------*/

void planificador_corto_plazo(void* _){
    //Logica para escoger un algoritmo y ejecutarlo en bucle para hacer el dispatch a cpu
    switch(valores_kernel.algoritmo_corto_plazo){
        case FIFO:
            planificar_fifo_corto();
            break;
        case SJF:
            //planificar_sjf();
            break;
        case SJF_CON_DESALOJO:
            //planificar_sjf_con_desalojo();
            break;
        default:
            log_error(logger, "Algoritmo de planificacion corto plazo no valido");
            break;
    }
} 

void crear_hilo_planificador_corto_plazo(){
    pthread_t hilo_planificador_corto_plazo; //Variable para el hilo de planificacion
    pthread_create(&hilo_planificador_corto_plazo, NULL, (void*) planificador_corto_plazo, NULL); //Se crea hilo de atencion para el dispositivo
    pthread_detach(hilo_planificador_corto_plazo); //Se separa el hilo para que no se quede esperando
    log_debug(logger, "Hilo de planificador corto plazo creado");
}

const char* nombre_estado_proceso(t_PCB* pcb) {
    //Devuelve el nombre del estado del proceso
    switch (pcb->estado) {
        case NEW: return "NEW";
        case READY: return "READY";
        case EXEC: return "EXEC";
        case BLOCKED: return "BLOCKED";
        case SUSPENDED_BLOCKED: return "SUSPENDED_BLOCKED";
        case SUSPENDED_READY: return "SUSPENDED_READY";
        case EXIT: return "EXIT";
        default: return "???";
    }
}