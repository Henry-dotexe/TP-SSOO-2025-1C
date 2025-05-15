#include "../include/cpu.h"

int execute_NOOP(void){
    usleep(usleep(valores_cpu.retardo_cache * 1000));
}

int execute_WRITE(int direccion_logica, char* datos) {
    
    // TODO: Implementar traducción de dirección lógica a física usando MMU
    
    
    // Enviar operación a memoria
    send(fd_memoria, &direccion_fisica, sizeof(int), 0);
    send(fd_memoria, datos, strlen(datos), 0);
    
    return 0;
}

int execute_READ(int direccion_logica, int tamanio) {
  
    
    // TODO: Implementar traducción de dirección lógica a física usando MMU
    int direccion_fisica = mmu(direccion_logica);
    
    // Enviar operación a memoria
    send(fd_memoria, &direccion_fisica, sizeof(int), 0);
    send(fd_memoria, &tamanio, sizeof(int), 0);
    
    return 0;
}

int execute_GOTO(int direccion_logica) {
    
    
    // Enviar operación a memoria

    PC = direccion_logica;
    
    return 0;
}

int execute_IO(char* dispositivo, int tiempo) {
    
    
    // Simular operación de I/O
    usleep(tiempo * 1000);
    
    return 0;
}

int execute_INIT_PROC(char* archivo_instrucciones, int tamanio) {
    
    // TODO: Implementar inicialización de proceso
    
    return 0;
}

int execute_DUMP_MEMORY(void) {
    
    
    // TODO: Implementar dump de memoria
    
    return 0;
}

int execute_EXIT(void) {
    
    // TODO: Implementar salida de proceso
    
    return 0;
}
