#include "../include/kernel.h"

static void atender_CPU(void* arg){
    cpu_conexion_t* cpu = (cpu_conexion_t*) arg;
    log_debug(logger, "Hilo de atencion de CPU %d iniciado", cpu->id_cpu);
    //Se setea para empezar a escuchar
    op_code cod_op;
    int control_key =1;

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
        
        switch (cod_op) { 

            case INIT_PROC:
                char* path = *(char*)list_get(lista_parametros, 1);
                int size_proceso = *(int*)list_get(lista_parametros, 2);
                crear_proceso_en_NEW(path, size_proceso); //Se crea el PCB y se encola en NEW
                //TODO Duda: Se hace dispatch a la misma CPU? En CPU el proceso simplemente puede seguir ejecutando y esto se hace en diferido sin necesidad de volver a hacer dispatch
                break;

            case EXIT:
                encolar_proceso_terminado(proceso_recibido); //Encola el proceso en la cola de EXIT
                avisar_finalizacion_proceso(proceso_recibido->pid); //Aviso a memoria que el proceso finalizo
                log_debug(logger, "Se finaliza el proceso con PID %d", proceso_recibido->pid);
                //Se espera siguiente syscall del CPU
                break;

            case DUMP_MEMORY:
                int program_counter = *(int*)list_get(lista_parametros, 1); //Se recibe PC para actualizar PCB en caso de exito
                int respuesta_dump = 0;
                bloquear_proceso(proceso_recibido);
                //TODO Pedir dump a memoria
                //Esperar confirmacion de dump
                if(respuesta_dump){
                    desbloquear_proceso(proceso_recibido); //Desbloqueo el proceso y lo mando a READY
                }else{
                    encolar_proceso_terminado(proceso_recibido);
                    avisar_finalizacion_proceso(proceso_recibido->pid);
                    log_debug(logger, "Se finaliza el proceso <%d> por error de dump", proceso_recibido->pid);
                }
                //Se espera siguiente syscall del CPU
                break;

            case IO: //TODO Terminar
                int program_counter = *(int*)list_get(lista_parametros, 1); //Se recibe PC para actualizar PCB en caso de exito
                char* nombre_dispositivo = *(char*)list_get(lista_parametros, 2);
                int tiempo_IO = *(int*)list_get(lista_parametros, 3);
                
                io_conexion_t* dispositivo_io = existe_dispositivo_IO(nombre_dispositivo); //Consultar existencia de IO
                if(dispositivo_io == NULL) {
                    log_error(logger, "El dispositivo IO %s no existe", nombre_dispositivo);
                    encolar_proceso_terminado(proceso_recibido);
                    avisar_finalizacion_proceso(proceso_recibido->pid);
                    log_debug(logger, "Se finaliza el proceso <%d> por error de dump", proceso_recibido->pid);
                }else{
                    log_debug(logger, "El dispositivo IO %s existe", nombre_dispositivo);
                    
                    //Armo peticion para enviar al IO
                    t_peticion_io peticion_io;
                    peticion_io.pid = pid_recibido;
                    peticion_io.tiempo_io = tiempo_IO;
                    
                    if(dispositivo_io->pid_ejecutando == 0) { //Si el IO no tiene ningun proceso ejecutandose
                        //mutex
                        dispositivo_io->pid_ejecutando = pid_recibido; //Seteo el PID del proceso que esta usando el IO
                        //mutex
                        
                        send(dispositivo_io->socket, &peticion_io, sizeof(t_peticion_io), 0); //Envio la peticion al IO
                        log_debug(logger, "Se envia peticion de IO de PID %d al dispositivo %s ", pid_recibido, nombre_dispositivo);
                    }else{
                        log_debug(logger, "El dispositivo IO %s esta ocupado por el PID %d", nombre_dispositivo, dispositivo_io->pid_ejecutando);

                        //mutex
                        queue_push(dispositivo_io->cola_io, peticion_io); //Agrego la peticion a la cola de espera
                        //mutex

                        bloquear_proceso(proceso_recibido); //Bloqueo el proceso en la cola de bloqueados
                        log_debug(logger, "Se agrega el PID %d a la cola de espera del dispositivo IO %s", pid_recibido, nombre_dispositivo);
                    }
                    proceso_recibido->program_counter = program_counter; //Actualizo contexto
                    log_info(logger, "## (<%d>) finalizó IO y pasa a READY", proceso_recibido->pid, nombre_dispositivo);
                    encolar_proceso_en_ready(proceso_recibido);
                }

                break;

            case -1:
                log_error(logger, "El cliente 'CPU <%d>' se desconecto",cpu->id_cpu);
                control_key = 0;
                break;

            default:
                log_warning(logger,"Operacion %d esconocida.",op_code);
                break;    
        }
    }
}

const char* nombre_operacion(op_code operacion) {
    switch (operacion) {
        case INIT_PROC: return "INIT_PROC";
        case EXIT: return "EXIT";
        case DUMP_MEMORY: return "DUMP_MEMORY";
        case IO: return "IO";
        default: return "SYSCALL DESCONOCIDA";
    }
}

//void solicitar_dump_memoria(int pid_ejecutando){} //TODO Desarrollar funcion