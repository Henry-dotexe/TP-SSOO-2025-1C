#include "../include/planificadores.h"

/* Funciones para creacion, inicializacion y finalizacion de procesos*/

t_PCB* crear_pcb(char* path, int size_proceso){  //TODO Desarrollar funcion

}

void crear_proceso_en_NEW(char* path, int size_proceso){ //TODO Desarrollar funcion

}

void inicializar_proceso(){ //TODO Desarrollar funcion

}

void liberar_tpb(t_PCB *pcb){ //TODO Desarrollar funcion

}

void finalizar_proceso(t_PCB* pcb){ //TODO Desarrollar funcion

}

//Funciones auxiliares

t_PCB* buscar_PCB(int pid){ //TODO Desarrollar funcion

}


//Funcion principal del planificador
void planificador_largo_plazo(){ //TODO Desarrollar funcion
    //Logica que usa las funciones desarrolladas del planificadores para creacion e inicializacion automatica de procesos segun lo requerido por CPU
    
    //Logica creacion de proceso (Cola NEW)
    //Logica inicializacion de proceso conectando con memoria (NEW->READY)

}

//void crear_hilo_planificador_largo_plazo(){} //TODO Desarrollar funcion

//void inicializar_semaforos(){}
//void solicitar_creacion_proceso_a_memoria(int pid, int tamanio){}
//void avisar_finalizacion_proceso(int pid){}
//void levantar_conexion_memoria(){}