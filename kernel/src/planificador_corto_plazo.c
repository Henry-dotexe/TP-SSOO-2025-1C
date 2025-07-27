#include "../include/planificadores.h"
#include "../include/kernel.h"

//Dispatch/Desalojo

void desalojar_proceso_en_ejecucion(cpu_conexion_t* cpu) {
    //Funcion usada por SJF/SRT

    t_PCB* pcb_desalojado = cpu->proceso_ejecutando; //Proceso que se esta ejecutando en la CPU
    send(cpu->socket_interrupt, &pcb_desalojado->pid, sizeof(int), 0); //Envio el PID del proceso que se esta desalojando 
    recv(cpu->socket_interrupt, &pcb_desalojado->program_counter, sizeof(int), MSG_WAITALL); //Recibo el valor nuevo del program counter //TODO Chequear este envio desde CPU

    temporal_stop(pcb_desalojado->MT[EXEC]); //Detengo el timer de estado EXEC
    temporal_stop(pcb_desalojado->timer_ultima_rafaga); //Detengo el timer de la rafaga actual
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
        proceso_a_ejecutar->estado = EXEC;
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

        dispatch(proceso_a_ejecutar,NULL);
        log_debug(logger, "Se hace dispatch del proceso con PID %d", proceso_a_ejecutar->pid);
        
    }
    
}

void estimar_siguiente_rafaga(t_PCB* pcb) { 
    float rafaga_anterior_estimacion = pcb->estimacion_rafaga; //Obtengo la estimacion de la rafaga anterior
    float rafaga_anterior_real = temporal_gettime(pcb->timer_ultima_rafaga); //Obtengo el tiempo total de la ultima rafaga
    
    float estimado_siguiente_rafaga = valores_kernel.alfa * rafaga_anterior_real + (1 - valores_kernel.alfa) * rafaga_anterior_estimacion; //Calculo la estimacion de la siguiente
    pcb->estimacion_rafaga = estimado_siguiente_rafaga; //Actualizo la estimacion de la siguiente rafaga
    log_trace(logger, "Estimacion de la siguiente rafaga del proceso <%d> es: %f", pcb->pid, pcb->estimacion_rafaga);
}

t_list* calcular_tiempos_restantes(){
    t_tiempo_restante_proceso* tiempo_restante_proceso;
    cpu_conexion_t* cpu;
    t_list* lista_tiempos_restantes = list_create();

    for(int i=0; i<list_size(lista_cpu_activas);i++){
        cpu = list_get(lista_cpu_activas,i);
        if(cpu->proceso_ejecutando != NULL){
            tiempo_restante_proceso = malloc(sizeof(t_tiempo_restante_proceso));
            tiempo_restante_proceso->tiempo_restante = temporal_gettime(cpu->proceso_ejecutando->timer_ultima_rafaga);
            tiempo_restante_proceso->pid = cpu->proceso_ejecutando->pid;
            list_add(lista_tiempos_restantes,tiempo_restante_proceso);
        }
    }
    return lista_tiempos_restantes;
}

void planificar_sjf(){
    //Esta funcion es un wrapper del algoritmo FIFO. Al ser SJF el algoritmo, la cola READY esta ordenada por estimacion de rafaga y el resto del funcionamiento del algoritmo es esencialmente igual a FIFO
    planificar_fifo_corto(); 
}

void planificar_sjf_con_desalojo(){

    void* tiempo_restante_minimo(void* a, void* b){
        t_tiempo_restante_proceso* tiempo_a = (t_tiempo_restante_proceso*) a;
        t_tiempo_restante_proceso* tiempo_b = (t_tiempo_restante_proceso*) b;
        return tiempo_a->tiempo_restante < tiempo_b->tiempo_restante ? tiempo_a:tiempo_b;
    };

    void* tiempo_restante_maximo(void* a, void* b){
        t_tiempo_restante_proceso* tiempo_a = (t_tiempo_restante_proceso*) a;
        t_tiempo_restante_proceso* tiempo_b = (t_tiempo_restante_proceso*) b;
        return tiempo_a->tiempo_restante > tiempo_b->tiempo_restante ? tiempo_a:tiempo_b;
    };
    cpu_conexion_t* cpu_liberada = NULL;
    while(1){
        sem_wait(&sem_proceso_en_READY); //Espera a que haya al menos un proceso en READY
        
        pthread_mutex_lock(&mutex_cola_READY);
        t_PCB* proceso_a_ejecutar = list_remove(cola_READY, 0); //Saco el primer PCB de la cola de ready
        pthread_mutex_unlock(&mutex_cola_READY);

        if(!hay_cpu_libre()) {
            t_list* lista_tiempos_restantes = calcular_tiempos_restantes();
            //Obtener menor tiempo restante y tiempo restante mas alto
            t_tiempo_restante_proceso* menor_tiempo = list_get_minimum(lista_tiempos_restantes,(void*) tiempo_restante_minimo);
            t_tiempo_restante_proceso* mayor_tiempo =list_get_maximum(lista_tiempos_restantes,(void*) tiempo_restante_maximo);
            if(proceso_a_ejecutar->estimacion_rafaga < menor_tiempo->tiempo_restante){
                t_PCB* pcb_a_desalojar = buscar_PCB(mayor_tiempo->pid);
                cpu_liberada = pcb_a_desalojar->cpu_asignada;
                desalojar_proceso_en_ejecucion(pcb_a_desalojar->cpu_asignada); //Desalojo proceso con tiempo restante mas alto
            }
            //Eliminar lista de tiempos restantes
            list_clean_and_destroy_elements(lista_tiempos_restantes,(void*) free); //Libero y elimino el primer elemento hasta vaciar la lista
            list_destroy(lista_tiempos_restantes);
        }

        dispatch(proceso_a_ejecutar,cpu_liberada); //Dispatch del proceso a la CPU
        log_debug(logger, "Se hace dispatch del proceso con PID %d", proceso_a_ejecutar->pid);
    }
} 

/*-------------- Funcion principal de planificador corto plazo ------------*/

void planificador_corto_plazo(void* _){
    //Logica para escoger un algoritmo y ejecutarlo en bucle para hacer el dispatch a cpu
    
    if(strcmp(valores_kernel.algoritmo_corto_plazo, "FIFO") == 0) {
        log_debug(logger, "Planificador corto plazo iniciado con algoritmo FIFO");
        planificar_fifo_corto();
    } else if(strcmp(valores_kernel.algoritmo_corto_plazo, "SJF") == 0) {
        log_debug(logger, "Planificador corto plazo iniciado con algoritmo SJF");
        planificar_sjf();
    } else if(strcmp(valores_kernel.algoritmo_corto_plazo, "SRT") == 0) {
        log_debug(logger, "Planificador corto plazo iniciado con algoritmo SJF con desalojo");
        planificar_sjf_con_desalojo();
    }
} 

void crear_hilo_planificador_corto_plazo(){
    pthread_t hilo_planificador_corto_plazo; //Variable para el hilo de planificacion
    pthread_create(&hilo_planificador_corto_plazo, NULL, (void*) planificador_corto_plazo, NULL); //Se crea hilo de atencion para el dispositivo
    pthread_detach(hilo_planificador_corto_plazo); //Se separa el hilo para que no se quede esperando
    log_debug(logger, "Hilo de planificador corto plazo creado");
}

char* nombre_estado_proceso(t_PCB* pcb) {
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