#include "../include/kernel.h"

static void atender_CPU(void* arg){
    //FIXME El argumento recibido es el socket de la CPU que se esta atendiendo. Corregir los sockets de abajo
    //Se setea para empezar a escuchar
    op_code cod_op;
    int control_key =1;

    while (control_key) {
         
        log_debug(logger,"Esperando a que llegue la syscall");
        if (recv(fd_client_cpu_dispatch, &cod_op, sizeof(op_code), MSG_WAITALL) < 1) { //TODO Revisar el otro extremo de esta comunicacion
        	log_info(logger, "Cliente desconectado");
            return;
        }
        
        // Obtengo los parametros de la syscall en una lista
        t_list* lista_parametros = recibir_paquete(fd_client_cpu_dispatch);
        int pid_ejecutando = *(int*)list_get(lista_parametros, 0); //Cambiar segun consigna
        //int tid_ejecutando = *(int*)list_get(lista_parametros, 1);
        
        t_PCB* proceso = buscar_PCB(pid_ejecutando); //Obtengo el PCB a partir del PID recibido
        
        switch (cod_op) { 

            case INIT_PROC: //TODO Desarrollar syscall
                
                break;

            case EXIT: //TODO Desarrollar syscall
                
                break;

            case DUMP_MEMORY: //TODO Desarrollar syscall
                
                break;

            case IO: //TODO Desarrollar syscall
                
                break;

            case -1:
                log_error(logger, "El cliente %d se desconecto",fd_client_cpu_dispatch);
                control_key = 0;
                break;

            default:
                log_warning(logger,"Operacion %d esconocida.",op_code);
                break;    
        }
    }
}

void escuchar_peticiones_de_CPU() { //TODO Confirmar si es necesaria
    pthread_t hilo_atencion_CPU;
    pthread_create(&hilo_atencion_CPU, NULL, (void*) atender_CPU, NULL);
    pthread_detach(hilo_atencion_CPU);
}

//void solicitar_dump_memoria(int pid_ejecutando){} //TODO Desarrollar funcion