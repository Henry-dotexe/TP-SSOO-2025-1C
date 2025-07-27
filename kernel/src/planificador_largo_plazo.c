#include "../include/planificadores.h"
#include "../include/kernel.h"

/*------------------ Funciones de procesos -------------------*/

t_PCB* crear_pcb(char* path, int size_proceso){ 
    t_PCB* pcb = malloc(sizeof(t_PCB)); //Reservo memoria para el PCB
    pcb->pid = nro_procesos; //Genero un PID unico para el proceso
    nro_procesos++; //Aumento el contador de procesos creados
    pcb->program_counter = 0; //Inicializo el contador de programa en 0
    pcb->estado = NEW; 
    for(int i = 0; i < 7; i++) { //Inicializo las metricas de estado y tiempo por estado
        pcb->ME[i] = 0; 
        pcb->MT[i] = temporal_create(); //Inicializo los timers de estado
        if(i!=0) {
            temporal_stop(pcb->MT[i]); //Detengo los timers de estado excepto el de NEW
        }
    }
    pcb->cpu_asignada = NULL; //Inicializo la CPU asignada a NULL
    pcb->nombre_archivo = strdup(path); //En caso de necesitar guardar el nombre del archivo
    pcb->ME[NEW]++; //Aumento la metrica de estado NEW
    pcb->size_proceso = size_proceso; //Seteo el tamanio del archivo
    pcb->estimacion_rafaga = valores_kernel.estimacion_inicial; //Inicializo al valor inicial indicado por config

    pcb->timer_ultima_rafaga = temporal_create(); //se destruye y crea al momento de ejecutar el proceso
    temporal_stop(pcb->timer_ultima_rafaga); 

    log_debug(logger, "PCB creado con PID %d", pcb->pid);
    return pcb;
}

void crear_proceso_en_NEW(char* path, int size_proceso){ 

    t_PCB* pcb = crear_pcb(path, size_proceso); //Creo el PCB

    encolar_proceso_en_NEW(pcb); //Encola el proceso en cola_NEW y avisa al planificador
}

void encolar_proceso_en_NEW(t_PCB* pcb) {
    log_info(logger, "## (<%d>) Se crea el proceso - Estado: NEW", pcb->pid);
    
    pthread_mutex_lock(&mutex_cola_NEW);
    list_add(cola_NEW, pcb); 
    pthread_mutex_unlock(&mutex_cola_NEW); 


    
    log_debug(logger, "Se agrega el PCB con PID %d a la cola NEW", pcb->pid);
    
    sem_post(&sem_proceso_en_NEW); //Señal para indicar que hay un proceso en NEW
}

void encolar_proceso_en_READY(t_PCB* pcb) {
    
    bool comparar_pcb_por_estimacion(void* a, void* b) {
        t_PCB* pcb_a = (t_PCB*)a;
        t_PCB* pcb_b = (t_PCB*)b;
    return pcb_a->estimacion_rafaga < pcb_b->estimacion_rafaga;
    };

    //Encola un proceso en READY
    char* estado_actual = nombre_estado_proceso(pcb); 
    log_info(logger, "## (<%d>) Pasa del estado <%s> al estado <%s>", pcb->pid, estado_actual, "READY");
    pcb->cpu_asignada = NULL; //NULL porque el proceso no esta ejecutandose en ninguna CPU
    
    //Actualizo las metricas de estado y tiempo
    temporal_stop(pcb->MT[pcb->estado]); 
    pcb->estado = READY;
    pcb->ME[READY]++; 
    temporal_resume(pcb->MT[READY]); 

    //Insert en READY segun algoritmo
    if(strcmp(valores_kernel.algoritmo_corto_plazo, "SJF") == 0 || strcmp(valores_kernel.algoritmo_corto_plazo, "SRT") == 0) {
        estimar_siguiente_rafaga(pcb); //Estimo la siguiente rafaga del proceso
        pthread_mutex_lock(&mutex_cola_READY);
        list_add_sorted(cola_READY, pcb, (void*) comparar_pcb_por_estimacion);
        pthread_mutex_unlock(&mutex_cola_READY);
        log_debug(logger, "Se agrega el PID %d a la cola READY ordenado por estimacion de rafaga", pcb->pid);
    }else{
        pthread_mutex_lock(&mutex_cola_READY); 
        list_add(cola_READY, pcb); //Agrego el PCB a la cola READY en orden de llegada
        pthread_mutex_unlock(&mutex_cola_READY); 
        log_debug(logger, "Se agrega el PID %d a la cola READY", pcb->pid);
    }

    sem_post(&sem_proceso_en_READY); //Señal para indicar que hay un proceso en READY
}

void encolar_proceso_en_SUSPENDED_READY(t_PCB* pcb) {
    //Encola un proceso en SUSPENDED_READY
    log_info(logger, "## (<%d>) Pasa del estado SUSPENDED BLOCKED al estado SUSPENDED READY", pcb->pid);
    
    //Actualizo las metricas de estado y tiempo
    temporal_stop(pcb->MT[pcb->estado]); //Detengo el timer de estado actual
    pcb->estado = SUSPENDED_READY;
    pcb->ME[SUSPENDED_READY]++; //Aumento la metrica de estado SUSPENDED_READY
    temporal_resume(pcb->MT[SUSPENDED_READY]); //Inicio el timer de estado SUSPENDED_READY

    pthread_mutex_lock(&mutex_cola_SUSPENDED_READY); 
    list_add(cola_SUSPENDED_READY, pcb); //Agrego el PCB a la cola SUSPENDED_READY
    pthread_mutex_unlock(&mutex_cola_SUSPENDED_READY); //Desbloqueo el mutex

    log_debug(logger, "Se agrega el PID %d a la cola SUSPENDED_READY", pcb->pid);
}

void encolar_proceso_en_SUSPENDED_BLOCKED(t_PCB* pcb) {
    //Encola un proceso en SUSPENDED_BLOCKED
    log_info(logger, "## (<%d>) Pasa del estado <%s> al estado <%s>", pcb->pid, "BLOCKED", "SUSPENDED_BLOCKED");
    
    avisar_suspension_a_memoria(pcb,true); //Envía aviso a memoria para suspender el proceso

    //Actualizo las metricas de estado y tiempo
    temporal_stop(pcb->MT[pcb->estado]); //Detengo el timer de estado actual
    pcb->estado = SUSPENDED_BLOCKED;
    pcb->ME[SUSPENDED_BLOCKED]++; //Aumento la metrica de estado SUSPENDED_BLOCKED
    temporal_resume(pcb->MT[SUSPENDED_BLOCKED]); //Inicio el timer de estado SUSPENDED_BLOCKED

    pthread_mutex_lock(&mutex_cola_SUSPENDED_BLOCKED); 
    list_add(cola_SUSPENDED_BLOCKED, pcb); //Agrego el PCB a la cola SUSPENDED_BLOCKED
    pthread_mutex_unlock(&mutex_cola_SUSPENDED_BLOCKED); //Desbloqueo el mutex

    log_debug(logger, "Se agrega el PID %d a la cola SUSPENDED_BLOCKED", pcb->pid);
}

void esperar_timer_suspended(void* _pcb) {
    //Espera el timer de suspended para pasar a READY
    t_PCB* pcb = (t_PCB*) _pcb;
    log_debug(logger, "## (<%d>) Inicia timer para pasar a SUSPENDED_BLOCKED", pcb->pid);
    //valores_kernel.tiempo_suspension
    t_temporal* timer_suspended = temporal_create();

    while((temporal_gettime(timer_suspended) < valores_kernel.tiempo_suspension)&&(pcb->estado == BLOCKED)) {
        usleep(1000000); //Espera 1000ms y vuelve a chequear
    }

    temporal_stop(timer_suspended);
    if(temporal_gettime(timer_suspended) >= valores_kernel.tiempo_suspension) {
        log_debug(logger, "## (<%d>) Se suspende el proceso por tiempo de suspension", pcb->pid);
        encolar_proceso_en_SUSPENDED_BLOCKED(pcb); //Suspende el proceso y avisa a memoria
    } else{
        switch(pcb->estado) {
            case READY:
                log_debug(logger, "## (<%d>) Proceso desbloqueado antes de tiempo de suspension", pcb->pid);
                break;
            case EXIT:
                log_debug(logger, "## (<%d>) Proceso terminado antes de tiempo de suspension", pcb->pid);
                break;
            default:
                log_error(logger, "Estado inesperado del proceso <%d>: %s", pcb->pid, nombre_estado_proceso(pcb));
        }
        
    }

    temporal_destroy(timer_suspended); //Libero el timer de suspended
    return;
}

void inicializar_proceso(t_PCB* pcb){
    //Inicializa el proceso pasando de NEW a READY. Esta funcion es solo un wrapper para mejorar entendimiento del codigo segun enunciado.
    encolar_proceso_en_READY(pcb); //Encola el proceso en READY`
}

/*------------- Funciones auxiliares del planificador ------------------*/

void crear_hilos_planificador_largo_plazo(){
    pthread_t hilo_new, hilo_exit;

    pthread_create(&hilo_new, NULL, (void*) iniciar_procesos, NULL);
    pthread_detach(hilo_new);

    pthread_create(&hilo_exit, NULL, (void*) terminar_procesos, NULL);
    pthread_detach(hilo_exit);

    log_debug(logger, "Hilos de planificacion largo plazo creado");
}

bool comparar_pcb_por_size(void* pcb1, void* pcb2) {
    t_PCB* proceso1 = (t_PCB*) pcb1;
    t_PCB* proceso2 = (t_PCB*) pcb2;
    return proceso1->size_proceso < proceso2->size_proceso; //Ordena por size de proceso ascendente
}

t_PCB* planificar_fifo_largo(){
    pthread_mutex_lock(&mutex_cola_NEW);
    t_PCB* pcb = list_remove(cola_NEW, 0); //Saco el primer PCB de la cola NEW para inicializarlo
    pthread_mutex_unlock(&mutex_cola_NEW);
    return pcb;
}

t_PCB* planificar_pmcp_largo(){
    list_sort(cola_NEW, (void*) comparar_pcb_por_size); //Ordena la cola NEW por size de proceso ascendente
    pthread_mutex_lock(&mutex_cola_NEW);
    t_PCB* pcb = list_remove(cola_NEW, 0); //Saco el primer PCB (proceso mas chico despues de ordenar)
    pthread_mutex_unlock(&mutex_cola_NEW);
    return pcb;
}

t_PCB* buscar_PCB(int pid){ 
    //Busca el PCB en la lista de procesos
    bool buscar_pcb_por_pid(void* elemento){
        t_PCB* pcb = (t_PCB*) elemento;
        return pcb->pid == pid;
    };
    t_PCB* pcb = list_find(lista_PCB, (void*) buscar_pcb_por_pid);
    return pcb;
}

int solicitar_creacion_proceso_a_memoria(t_PCB* pcb){
    //Retorna true si la memoria tiene espacio para el proceso, false si no hay espacio

    fd_memoria = crear_conexion(valores_kernel.ip_memoria, valores_kernel.puerto_memoria, logger, "MEMORIA");
    t_paquete* paquete = crear_paquete(CREAR_PROCESO);
    agregar_a_paquete(paquete, &pcb->pid, sizeof(int)); 
    agregar_a_paquete(paquete, &pcb->size_proceso, sizeof(int)); 
    agregar_a_paquete(paquete, pcb->nombre_archivo, strlen(pcb->nombre_archivo) + 1); 
    enviar_paquete(paquete, fd_memoria); 
    eliminar_paquete(paquete); 

    int respuesta;
    int bytes_recibidos = recv(fd_memoria, &respuesta, sizeof(int), MSG_WAITALL); //Espera la respuesta de memoria
    if(bytes_recibidos <= 0) {
        log_error(logger, "Error al recibir respuesta de memoria sobre cracion del proceso <%d>", pcb->pid);
        respuesta = 0; //Si hubo error, se considera que no se pudo crear el proceso
    }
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
    int bytes_recibidos = recv(fd_memoria, &respuesta, sizeof(int), MSG_WAITALL); //Espera la respuesta de memoria sobre eliminacion de proceso
    if(bytes_recibidos <= 0) {
        log_error(logger, "Error al recibir respuesta de memoria sobre finalizacion del proceso <%d>", pid);
        respuesta = 0; //Si hubo error, se considera que no se pudo hacer el
    }
    if(respuesta == 1){
        log_debug(logger,"Proceso <%d> finalizado por modulo de memoria",pid);
    }

    sem_post(&sem_proceso_finalizado_en_memoria); //Habilito que el PCB se elimine en hilo de terminacion
    close(fd_memoria); 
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

    for(int i = 0; i < 7; i++) { //Libero los timers de estado
        temporal_destroy(pcb->MT[i]);
    }
    temporal_destroy(pcb->timer_ultima_rafaga);

    free(pcb);
    log_debug(logger, "Se ha eliminado el proceso <%d> de la lista de procesos activos y se libero su PCB",pcb->pid);
}

void encolar_proceso_terminado(t_PCB* pcb){
    //Encola el proceso en la cola EXIT
    pthread_mutex_lock(&mutex_proceso_terminado);
    list_add(cola_EXIT, pcb); //Agrego el PCB a la cola EXIT
    pthread_mutex_unlock(&mutex_proceso_terminado);
    temporal_stop(pcb->MT[pcb->estado]); //Detengo el timer de estado actual
    pcb->estado = EXIT;
    temporal_resume(pcb->MT[EXIT]); //Inicio el timer de estado EXIT
    pcb->ME[EXIT]++; //Aumento la metrica de estado EXIT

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
            temporal_stop(pcb->MT[SUSPENDED_READY]);
            log_debug(logger, "Se ha reanudado el proceso con PID %d desde SUSPENDED_READY", pcb->pid);
            
        }else {
            //Si la cola SUSP_READY esta vacia, se inicializan procesos de cola_NEW segun el algoritmo de largo plazo
            
            if(strcmp(valores_kernel.algoritmo_largo_plazo, "FIFO")){
                pcb = planificar_fifo_largo(); 
            }else{
                pcb = planificar_pmcp_largo(); 
            }
        }
        if(solicitar_creacion_proceso_a_memoria(pcb) < 0){ 
            if(strcmp(valores_kernel.algoritmo_largo_plazo, "PMCP")){ 
                encolar_proceso_en_NEW(pcb); //Si no hay espacio, se encola el proceso de nuevo
                continue; //Reinicio ciclo while para intentar con el siguiente proceso
            }
            
            log_debug(logger, "Inicializacion de procesos detenida por memoria insuficiente");
            sem_wait(&sem_memoria_liberada); //Espera a que termine un proceso y se libere memoria
            log_debug(logger, "Reanudando inicializacion de procesos");
            
            while(solicitar_creacion_proceso_a_memoria(pcb) < 0){ //si aun no hay espacio, vuelve a esperar a que se libere memoria y sigue intentando hasta que haya espacio para el proceso
                log_debug(logger, "Inicializacion de procesos detenida por memoria insuficiente");
                sem_wait(&sem_memoria_liberada); 
                log_debug(logger, "Reanudando inicializacion de procesos");
            }
            
        }
        
        inicializar_proceso(pcb); //Paso a ready el proceso cuando hay espacio en memoria
        
        if(!list_is_empty(cola_NEW)){ //desbloqueo el semaforo para que planifique el siguiente proceso, si lo hay
            sem_post(&sem_proceso_en_NEW); 
        }
    }
}

void terminar_procesos(){ 
    //Funcion para hilo de planificador largo plazo que finaliza los procesos en cola EXIT
    int MT[7];
    while(1){
        sem_wait(&sem_proceso_terminado); //Espera a que haya un proceso en cola EXIT
        sem_wait(&sem_proceso_finalizado_en_memoria); //Espera a que la memoria finalice el proceso de su lado

        pthread_mutex_lock(&mutex_proceso_terminado);
        t_PCB* pcb = list_remove(cola_EXIT, 0);
        pthread_mutex_unlock(&mutex_proceso_terminado);

        temporal_stop(pcb->MT[EXIT]); 
        for(int i=0;i<7;i++){
            MT[i] = temporal_gettime(pcb->MT[i]);
        }
        log_info(logger, "## (<%d>) - Métricas de estado: NEW (%d) (%d), READY (%d) (%d), EXEC (%d) (%d), BLOCKED (%d) (%d), SUSPENDED BLOCKED (%d) (%d), SUSPENDED READY (%d) (%d), EXIT (%d) (%d)",pcb->pid,pcb->ME[0],MT[0],pcb->ME[1],MT[1],pcb->ME[2],MT[2],pcb->ME[3],MT[3],pcb->ME[4],MT[4],pcb->ME[5],MT[5],pcb->ME[6],MT[6]);
        log_info(logger, "## (<%d>) - Finaliza el proceso", pcb->pid);
        
        eliminar_proceso(pcb->pid); //Elimina el proceso de la lista de procesos activos y libera el PCB con sus variables dinamicas
        
        sem_post(&sem_memoria_liberada); //Señal para indicar que se libero memoria y puede inicializarse un nuevo proceso
        log_debug(logger, "Memoria liberada para nuevos procesos");
    }

}



