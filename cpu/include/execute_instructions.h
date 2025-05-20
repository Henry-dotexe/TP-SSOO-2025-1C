#ifndef EXECUTE_INSTRUCTIONS_H
#define EXECUTE_INSTRUCTIONS_H

#include <stdint.h>

int execute_NOOP(int retardo_cache);
int execute_WRITE(int direccion_logica, char* datos);
int execute_READ(int direccion_logica, int tamanio);
int execute_GOTO(int direccion_logica);
int execute_IO(char* dispositivo, int tiempo);
int execute_INIT_PROC(char* archivo_instrucciones, int tamanio);
int execute_DUMP_MEMORY(void);
int execute_EXIT(void);

#endif