#include "../include/planificadores.h"

//Manejo de CPU

cpu_conexion_t* buscar_cpu_libre() {
    for (int i = 0; i < list_size(lista_cpu_activas); i++) {
        cpu_conexion_t* cpu = list_get(lista_cpu_activas, i);
        if (cpu->estado == CPU_LIBRE) {
            return cpu;
        }
    }
    return NULL;
}

//Dispatch/Desalojo

void desalojar_proceso_en_ejecucion(){} //TODO Desarrollar funcion

void dispatch_proceso(){} //TODO Desarrollar funcion

void dispatch(){} //TODO Desarrollar funcion

//Bloqueo de procesos

void bloquear_proceso(t_PCB* pcb){} //TODO Desarrollar funcion

void desbloquear_proceso(int pid){} //TODO Desarrollar funcion

//Planificadores

void planificar_fifo(){} //TODO Desarrollar funcion

void planificar_sjf(){} //TODO Desarrollar funcion

void planificar_sjf_con_desalojo(){} //TODO Desarrollar funcion

//Funcion principal de planificador corto plazo

void planificador_corto_plazo(void* arg){
    //Logica para escoger un algoritmo y ejecutarlo en bucle para hacer el dispatch a cpu

} //TODO Desarrollar funcion

void crear_hilo_planificador_corto_plazo(){} //TODO Desarrollar funcion