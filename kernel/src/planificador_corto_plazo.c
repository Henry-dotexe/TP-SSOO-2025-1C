#include "../include/planificadores.h"

//Manejo de CPU

cpu_conexion_t* buscar_cpu_libre() {

    for (int i = 0; i < list_size(lista_cpu_activas); i++) {
        cpu_conexion_t* cpu = list_get(lista_cpu_activas, i);
        if (cpu->estado == CPU_LIBRE && cpu->registrada) { //Si la CPU esta libre y registrada
            return cpu;
        }
    }
    return NULL;
}

//Dispatch/Desalojo

void desalojar_proceso_en_ejecucion(cpu_conexion_t* cpu) {
    //Funcion usada por SJF/SRT
    pthread_mutex_lock(&mutex_proceso_ejecutando); //Bloqueo para evitar uso de proceso_ejecutando mientras se hace el desalojo
    send(cpu->socket_interrupt, &proceso_ejecutando->pid, sizeof(int), 0); //Envio el PID del proceso que se esta desalojando //TODO Chequear el otro lado de esta conexion
    t_PCB* pcb_desalojado = proceso_ejecutando; 
    proceso_ejecutando = NULL;
    pthread_mutex_unlock(&mutex_proceso_ejecutando);

    pcb_desalojado->estado = READY;
    encolar_proceso_en_ready(pcb_desalojado); //Encola el proceso desalojado en READY
    log_debug(logger, "## (<%d>) - Desalojado por algoritmo SJF/SRT", pcb_desalojado->pid);
} 

void dispatch_proceso(){
    //Esto es un wrapper de la funcion dispatch. Se usa para procesos que se mandan a ejecutar por planificacion ya que contiene los semaforos del planificador.

} //TODO 3er checkpoint: Desarrollar funcion

void dispatch(){
    //Esta funcion se encarga de hacer el dispatch a la CPU. Se puede usar directamente para procesos que vuelven a la CPU instantaneamente sin pasar por planificador, o mediando la funcion dispatch_proceso para procesos que se mandan a ejecutar por planificacion.
    cpu_conexion_t* cpu = buscar_cpu_libre(); //Busca una CPU libre para hacer el dispatch
    
    pthread_mutex_lock(&mutex_proceso_ejecutando); //Bloqueo el mutex para evitar que se modifique el proceso_ejecutando mientras se hace el dispatch
    proceso_ejecutando = proceso_a_ejecutar;
    proceso_ejecutando->status = "EXEC";
    pthread_mutex_unlock(&mutex_proceso_ejecutando);

    send(cpu->socket_dispatch, proceso_ejecutando->pid, sizeof(int), 0); //Envio a pid al CPU libre para que lo ejecute
    send(cpu->socket_dispatch, proceso_ejecutando->program_counter, sizeof(int), 0); //Envio el PCB del proceso a ejecutar al CPU

}

//Bloqueo de procesos

void bloquear_proceso(t_PCB* pcb){
    
    pcb->estado = BLOCKED; //Seteo el estado del proceso a BLOCKED

    //Agrego el PCB a la cola de bloqueados
    pthread_mutex_lock(&mutex_cola_BLOCKED);
    list_add(cola_BLOCKED, pcb); //Agrego el PCB a la cola de bloqueados
    pthread_mutex_unlock(&mutex_cola_BLOCKED);
    //Inicio timer de bloqueo
    log_debug(logger, "## (<%d>) - Bloqueado por IO: <DISPOSITIVO_IO>", pcb->pid);

    log_debug(logger, "Se agrega el PID %d a la cola de bloqueados", pcb->pid);
} 

void desbloquear_proceso(int pid){

    bool _buscar_pcb(void* ptr){
        t_PCB* pcb = (t_PCB*) ptr;
        return pcb->pid == pid;
    };
    
    pthread_mutex_lock(&mutex_cola_BLOCKED); 
    t_PCB* pcb = list_remove_by_condition(cola_BLOCKED,_buscar_pcb);
    pthread_mutex_unlock(&mutex_cola_BLOCKED);

    encolar_proceso_en_ready(pcb); //Encola el proceso en READY

    log_debug(logger,"Se ha desbloqueado el proceso con ID:%d",pcb->pid);
    //Opcional retornar el pcb.
}

//Planificadores

void planificar_fifo_corto(){
    //Se manda a ejecutar el primer proceso de la cola de ready
    //Si no hay procesos en la cola de ready, se espera a que llegue uno nuevo
    while(1){ 
        sem_wait(&sem_proceso_en_READY); //Espera a que haya al menos un proceso en READY
        
        pthread_mutex_lock(&mutex_cola_READY); 
        proceso_a_ejecutar = list_remove(cola_READY, 0); //Saco el primer PCB de la cola de ready
        pthread_mutex_unlock(&mutex_cola_READY);

        if(proceso_a_ejecutar != NULL) {
            dispatch(); //Dispatch del proceso a la CPU sin semaforos
            log_debug(logger, "Se hace dispatch del proceso con PID %d", pcb->pid);
        }
    }
    
}

void planificar_sjf(){} //TODO Desarrollar funcion

void planificar_sjf_con_desalojo(){} //TODO Desarrollar funcion

//Funcion principal de planificador corto plazo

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