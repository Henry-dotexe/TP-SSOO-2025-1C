#include "../include/cpu.h"

int execute_NOOP(int retardo_cache) {
    log_info(logger, "## PID: %d - Ejecutando: NOOP - retardo cache:%d", PID, retardo_cache);

    usleep(retardo_cache * 1000);

    return 0;
}

int execute_WRITE(int direccion_fisica, char* datos) {
    log_info(logger, "## PID: %d - Ejecutando: WRITE - direccion logica: %d, datos: %s", PID, direccion_fisica, datos);
    // TODO: Implementar traducción de dirección lógica a física usando MMU
    
    // Enviar operación a memoria
    send(fd_memoria, &direccion_fisica, sizeof(int), 0);
    send(fd_memoria, datos, strlen(datos), 0);
    
    return 0;
}

int execute_READ(int direccion_fisica, int tamanio) {
    log_info(logger, "## PID: %d - Ejecutando: READ - direccion logica: %d, tamanio: %d", PID, direccion_fisica, tamanio);
    
    
    // Enviar operación a memoria
    send(fd_memoria, &direccion_fisica, sizeof(int), 0);
    send(fd_memoria, &tamanio, sizeof(int), 0);
    
    return 0;
}

int execute_GOTO(int direccion_logica) {
    
    
    // TODO: Enviar operación a memoria
    log_info(logger, "## PID: %d - Ejecutando: GOTO - direccion logica: %d", PID, direccion_logica);

    PC = direccion_logica;
    
    return 0;
}

int execute_IO(char* dispositivo, int tiempo) {
    log_info(logger, "## PID: %d - Ejecutando: IO - dispositivo: %s, tiempo: %d", PID, dispositivo, tiempo);
            
    // TODO: Simular operación de I/O SYSCALL
    usleep(tiempo * 1000);
    
    
    return 0;
}

int execute_INIT_PROC(char* archivo_instrucciones, int tamanio) {
    
    // TODO: Implementar inicialización de proceso SYSCALL
    log_info(logger, "## PID: %d - Ejecutando: INIT_PROC - archivo de instrucciones: %s, tamanio: %d", archivo_instrucciones, tamanio); 
            
    return 0;
}

int execute_DUMP_MEMORY(void) {
    
    // TODO: Implementar dump de memoria SYSCALL
    log_info(logger, "## PID: %d - Ejecutando: DUMP_MEMORY", PID);
    
    return 0;
}

int execute_EXIT(void) {
    
    // TODO: Implementar salida de proceso SYSCALL
    log_info(logger, "## PID: %d - Ejecutando: EXIT", PID);
    
    return 0;
}
