#include "../include/planificadores.h"

//Manejo de CPU

void agregar_cpu(int id_cpu, int socket_dispatch, int socket_interrupt) {
    cpu_conexion_t* cpu = malloc(sizeof(cpu_conexion_t));
    cpu->id_cpu = id_cpu;
    cpu->socket_dispatch = socket_dispatch;
    cpu->socket_interrupt = socket_interrupt;
    cpu->estado = CPU_LIBRE;
    list_add(lista_cpu_activas, cpu);
    pthread_create(&cpu->hilo_atencion, NULL, (void*) atender_CPU, (void*) cpu); //Se crea hilo de atencion de dispatch para ese CPU
    pthread_detach(cpu->hilo_atencion); //Se separa el hilo para que no se quede esperando
}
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