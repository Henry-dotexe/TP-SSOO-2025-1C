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
        int pid_recibido = *(int*)list_get(lista_parametros, 0);  
        t_PCB* proceso_recibido = buscar_PCB(pid_recibido); //Obtengo el PCB a partir del PID recibido
        
        switch (cod_op) { 

            case INIT_PROC: //TODO 3er Checkpoint: Desarrollar syscall
                //Logica creacion de proceso (Cola NEW)

                break;

            case EXIT: //TODO 3er Checkpoint: Desarrollar syscall
                //...
                avisar_finalizacion_proceso(proceso_recibido->pid); //Aviso a memoria que el proceso finalizo
                log_debug(logger, "Se finaliza el proceso con PID %d", proceso_recibido->pid);

                break;

            case DUMP_MEMORY: //TODO 3er Checkpoint: Desarrollar syscall
                
                break;

            case IO: 
                char* nombre_dispositivo = *(char*)list_get(lista_parametros, 1);
                int tiempo_IO = *(int*)list_get(lista_parametros, 2);
                
                io_conexion_t* dispositivo_io = existe_dispositivo_IO(nombre_dispositivo); //Consultar existencia de IO
                if(dispositivo_io == NULL) {
                    log_error(logger, "El dispositivo IO %s no existe", nombre_dispositivo);
                    //TODO Logica para finalizar proceso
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

                }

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

io_conexion_t* existe_dispositivo_IO(char* nombre_dispositivo) {

    void* buscar_dispositivo_io(void* elemento) {
        io_conexion_t* io = (io_conexion_t*) elemento;
        return strcmp(io->nombre, nombre_dispositivo) == 0;
    };
    
    io_conexion_t* dispositivo_io = list_find(lista_io_activas, (void*) buscar_dispositivo_io);
    
    return dispositivo_io;
}

//void solicitar_dump_memoria(int pid_ejecutando){} //TODO Desarrollar funcion