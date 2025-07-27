#include "../include/kernel.h"

void atender_CPU(void* arg){
    cpu_conexion_t* cpu = (cpu_conexion_t*) arg;
    log_debug(logger, "Hilo de atencion de CPU %d iniciado", cpu->id_cpu);
    //Se setea para empezar a escuchar
    op_code cod_op;
    int control_key =1, program_counter = 0;

    while (control_key) {
         
        log_debug(logger,"Esperando a que llegue la syscall");
        if (recv(cpu->socket_dispatch, &cod_op, sizeof(op_code), MSG_WAITALL) < 1) { //TODO Revisar el otro extremo de esta comunicacion
        	log_debug(logger, "Cliente desconectado");
            return;
        }
        char* operacion = nombre_operacion(cod_op);
        log_info(logger, "## (<%d>) - Solicitó syscall: <%s>", cod_op, operacion);
        // Obtengo los parametros de la syscall en una lista
        t_list* lista_parametros = recibir_paquete(cpu->socket_dispatch);
        int pid_recibido = *(int*)list_get(lista_parametros, 0);  
        t_PCB* proceso_recibido = buscar_PCB(pid_recibido); //Obtengo el PCB a partir del PID recibido
        temporal_stop(proceso_recibido->MT[EXEC]); //Detengo el timer de estado EXEC
        temporal_stop(proceso_recibido->timer_ultima_rafaga); //Detengo el timer de la rafaga actual
        
        switch (cod_op) { 

            case SYSCALL_INIT_PROC:
                char* path = *(char*)list_get(lista_parametros, 1);
                int size_proceso = *(int*)list_get(lista_parametros, 2);
                crear_proceso_en_NEW(path, size_proceso); //Se crea el PCB y se encola en NEW
                dispatch(proceso_recibido,proceso_recibido->cpu_asignada); //Se hace dispatch del proceso a la CPU automaticamente sin pasar por planificador (vuelve a su CPU asignada)
            
                break;

            case SYSCALL_EXIT:
                liberar_cpu(proceso_recibido->cpu_asignada);
                encolar_proceso_terminado(proceso_recibido); //Encola el proceso en la cola de EXIT
                avisar_finalizacion_proceso(proceso_recibido->pid); //Aviso a memoria que el proceso finalizo
                log_debug(logger, "Se finaliza el proceso con PID %d", proceso_recibido->pid);
                //Se espera siguiente syscall del CPU
                break;

            case SYSCALL_DUMP_MEMORY:
                program_counter = *(int*)list_get(lista_parametros, 1); //Se recibe PC para actualizar PCB en caso de exito
                proceso_recibido->program_counter = program_counter; //Actualizo contexto del proceso
                liberar_cpu(proceso_recibido->cpu_asignada); //Libero la CPU asignada al proceso
                solicitar_memory_dump(proceso_recibido); //Solicito el dump a memoria y bloqueo el proceso hasta que se reciba la respuesta
                
                //Se espera siguiente syscall del CPU
                break;

            case SYSCALL_IO:
                program_counter = *(int*)list_get(lista_parametros, 1); //Se recibe PC para actualizar PCB en caso de exito
                char* nombre_dispositivo = *(char*)list_get(lista_parametros, 2);
                int tiempo_IO = *(int*)list_get(lista_parametros, 3);
                liberar_cpu(proceso_recibido->cpu_asignada); //Libero la CPU asignada al proceso
                
                io_conexion_t* dispositivo_io = existe_dispositivo_IO(nombre_dispositivo); //Consultar existencia de IO
                if(dispositivo_io == NULL) {
                    log_error(logger, "El dispositivo IO %s no existe", nombre_dispositivo);
                    encolar_proceso_terminado(proceso_recibido);
                    avisar_finalizacion_proceso(proceso_recibido->pid);
                    log_debug(logger, "Se finaliza el proceso <%d> por inexistencia del dispositivo solicitado", proceso_recibido->pid);
                }else{
                    log_debug(logger, "El dispositivo IO %s existe", nombre_dispositivo);
                    
                    //Armo peticion para enviar al IO
                    t_peticion_io peticion_io;
                    peticion_io.pid = pid_recibido;
                    peticion_io.tiempo_io = tiempo_IO;
                    queue_push(dispositivo_io->cola_io, &peticion_io); //Agrego la peticion a la cola de espera
                    bloquear_proceso(proceso_recibido, nombre_dispositivo); //Bloqueo el proceso independientemente del estado del dispositivo (cuando se libere y le toque, este proceso ejecutara el IO y sera desbloqueado)
                    proceso_recibido->program_counter = program_counter; //Actualizo contexto del proceso

                    log_debug(logger, "Se envia peticion de IO de PID %d al dispositivo %s ", pid_recibido, nombre_dispositivo);
                }
                
                //Se espera siguiente syscall del CPU
                break;

            default:
                log_warning(logger,"Operacion %d esconocida.",cod_op);
                log_error(logger, "El cliente 'CPU <%d>' se desconecto",cpu->id_cpu);
                close(cpu->socket_dispatch);
                close(cpu->socket_interrupt);
                control_key = 0;
                break;    
        }
    }
}

char* nombre_operacion(op_code operacion) {
    switch (operacion) {
        case SYSCALL_INIT_PROC: return "INIT_PROC";
        case SYSCALL_EXIT: return "EXIT";
        case SYSCALL_DUMP_MEMORY: return "DUMP_MEMORY";
        case SYSCALL_IO: return "IO";
        default: return "SYSCALL DESCONOCIDA";
    }
}
