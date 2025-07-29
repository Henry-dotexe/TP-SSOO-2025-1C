#include "../include/conexiones.h"

void solicitar_instruccion_a_memoria() {
    t_paquete* solicitud_instruccion = crear_paquete(SOLICITUD_INSTRUCCION);

    agregar_a_paquete(solicitud_instruccion, &PID, sizeof(PID));
    agregar_a_paquete(solicitud_instruccion, &PC, sizeof(PC));

    serializar_paquete(solicitud_instruccion, sizeof(solicitud_instruccion));
    enviar_paquete(solicitud_instruccion, fd_memoria);

    eliminar_paquete(solicitud_instruccion);
}

int consultar_marco_a_memoria(int nro_pagina, int cantidad_niveles, int entradas_por_tabla) {
    int marco;
    t_paquete* solicitud_entrada = crear_paquete(SOLICITUD_MARCO); //FIXME: poner el op_code que corresponde

    for (int nivel = 1; nivel <= cantidad_niveles; nivel++) {
        int entrada_nivel = floor(nro_pagina / pow(entradas_por_tabla, cantidad_niveles - nivel)) % entradas_por_tabla;
        agregar_a_paquete(solicitud_entrada, &entrada_nivel, sizeof(int));
    }

    serializar_paquete(solicitud_entrada, sizeof(solicitud_entrada));
    enviar_paquete(solicitud_entrada, fd_memoria);

    eliminar_paquete(solicitud_entrada);

    recv(fd_memoria, &marco, sizeof(int), MSG_WAITALL);
    return marco;
}

/*
//Enviar contexto al kernel por interrupción
void enviar_contexto_a_kernel() {
    t_paquete* contexto_de_ejecucion = crear_paquete(//);
    
    agregar_a_paquete(contexto_de_ejecucion, PID, sizeof(PID));
    agregar_a_paquete(contexto_de_ejecucion, PC, sizeof(PC));
    
    serializar_paquete(contexto_de_ejecucion, sizeof(contexto_de_ejecucion));
    enviar_paquete(contexto_de_ejecucion, fd_kernel_interrupt);

    eliminar_paquete(contexto_de_ejecucion);
}
*/

// SYSCALL: envía la instrucción al Kernel para su procesamiento
void syscall(t_instruccion* instruccion) {
    t_paquete* p_syscall = crear_paquete(instruccion->tipo);
    
    agregar_a_paquete(p_syscall, PID, sizeof(PID));
    if (instruccion->tipo == SYSCALL_IO || instruccion->tipo == SYSCALL_DUMP_MEMORY) {
        agregar_a_paquete(p_syscall, PC, sizeof(PC));
    }
    agregar_a_paquete(p_syscall, instruccion->arg1, sizeof(instruccion->arg1));
    agregar_a_paquete(p_syscall, instruccion->arg2, sizeof(instruccion->arg2));

    serializar_paquete(p_syscall, sizeof(p_syscall));
    enviar_paquete(p_syscall, fd_kernel_dispatch);

    eliminar_paquete(p_syscall);
}

t_list* recibir_proceso_kernel(int pid, int pc) {
    op_code cod_op;
    if(recv(fd_kernel_dispatch, &cod_op, sizeof(op_code), MSG_WAITALL) != CPU_DISPATCH) {
        log_error(logger, "Error al recibir proceso de Kernel");
        return -1;
    }
    return recibir_paquete(fd_kernel_dispatch);
}

t_list* recibir_configuracion_mmu(int tamanio_pagina, int entradas_por_tabla, int cantidad_niveles) {
    op_code cod_op;
    if(recv(fd_kernel_dispatch, &cod_op, sizeof(op_code), MSG_WAITALL) != MMU_CONFIG) {
        log_error(logger, "Error al recibir configuracion de MMU");
        return -1;
    }
    return recibir_paquete(fd_memoria);
}