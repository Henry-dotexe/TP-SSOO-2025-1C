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

void desalojar_proceso_en_ejecucion(){ //TODO Desarrollar funcion

} 

void dispatch_proceso(){
    //Esto es un wrapper de la funcion dispatch. Se usa para procesos que se mandan a ejecutar por planificacion ya que contiene los semaforos del planificador.

} //TODO 3er checkpoint: Desarrollar funcion

void dispatch(){
    //Esta funcion se encarga de hacer el dispatch a la CPU. Se puede usar directamente para procesos que vuelven a la CPU instantaneamente sin pasar por planificador, o mediando la funcion dispatch_proceso para procesos que se mandan a ejecutar por planificacion.
    cpu_conexion_t* cpu = buscar_cpu_libre(); //Busca una CPU libre para hacer el dispatch
    
    //mutex proceso_ejecutando 
    pthread_mutex_lock(&mutex_proceso_ejecutando); //Bloqueo el mutex para evitar que se modifique el proceso_ejecutando mientras se hace el dispatch
    proceso_ejecutando = proceso_a_ejecutar;
    proceso_ejecutando->status = "EXEC";
    pthread_mutex_unlock(&mutex_proceso_ejecutando);

    //Envio a CPU
    send(cpu->socket_dispatch, proceso_ejecutando->pid, sizeof(int), 0); //Envia el PCB al socket de dispatch de la CPU

}

//Bloqueo de procesos

void bloquear_proceso(t_PCB* pcb){
    //Bloquea el proceso en la cola de bloqueados

    //mutex
    pcb->estado = BLOCKED; //Seteo el estado del proceso a BLOCKED
    //mutex

    //Agrego el PCB a la cola de bloqueados
    //mutex
    list_add(cola_BLOCKED, pcb); //Agrego el PCB a la cola de bloqueados
    //mutex
    log_debug(logger, "Se agrega el PID %d a la cola de bloqueados", pcb->pid);
} 

void desbloquear_proceso(int pid){

    bool _buscar_pcb(void* ptr){
        t_PCB* pcb = (t_PCB*) ptr;
        return pcb->pid == pid;
    };
    //mutex
    t_PCB* pcb = list_remove_by_condition(cola_BLOCKED,_buscar_pcb);
    //mutex
    //mutex
    pcb->estado = READY; //Seteo el estado del proceso a READY
    //mutex
    log_debug(logger,"Se ha desbloqueado el proceso con ID:%d",pcb->pid);
    //Opcional retornar el pcb.
}

//Planificadores

void planificar_fifo_corto(){
    //Se manda a ejecutar el primer proceso de la cola de ready
    //Si no hay procesos en la cola de ready, se espera a que llegue uno nuevo
    while(1){ 
        //TODO wait semaforo binario de proceso en ready
        //mutex
        proceso_a_ejecutar = list_remove(cola_READY, 0); //Saco el primer PCB de la cola de ready
        //mutex
    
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
} /