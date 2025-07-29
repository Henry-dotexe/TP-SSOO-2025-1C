#ifndef INIT_H_
#define INIT_H_

#include<stdio.h>
#include<stdlib.h>
#include<sys/socket.h>
#include<commons/log.h>
#include<commons/string.h>
#include<commons/config.h>
#include<readline/readline.h>
#include<unistd.h>
#include <semaphore.h>
#include <pthread.h>

typedef enum {

	//CPU - Kernel (Syscalls)
    SYSCALL_INIT_PROC, //Dos parametros: nombre_archivo y tam_proceso_memoria. Solicita creacion de proceso al kernel y el proceso que la invoca sigue ejecutando.
    SYSCALL_EXIT, //Sin Parametros. Finaliza el proceso que la invoca.
    SYSCALL_DUMP_MEMORY, //Un parametro: PID_proceso. Solicita dump del proceso ejecutando a la memoria.
    SYSCALL_IO, //Dos parametros: nombre_modulo_IO y tiempo_ms. Solicita el uso de un modulo IO en particular por un tiempo en ms.
	
    //CPU - Memoria //TODO Revisar codigos necesarios para esta conexion
	SOLICITUD_INSTRUCCION,
	INTERRUPCION,
	SOLICITUD_CONTEXTO,
	GUARDAR_CONTEXTO,
    ENVIAR_CONTEXTO,
    MMU_CONFIG,
    SOLICITUD_MARCO, //10             
    // ENVIAR_INSTR,
    LECTURA_MEMORIA, 
    ESCRITURA_MEMORIA,
    LECTURA_PAGINA,
    ACTUALIZACION_PAGINA,
    READ_MEM_RESPUESTA,
    WRITE_MEM_RESPUESTA,
    
	//Kernel - Memoria //TODO Revisar codigos necesarios para esta conexion
    CREAR_PROCESO,
    HACER_DUMP,
    OK_FIN_DUMP,
    ERROR_FIN_DUMP,   //20            
    MEMORIA_LIBERADA,
    FINALIZAR_PROCESO,
    OK_FIN_PROCESO,
    SUSPENDER_PROCESO, 
    REANUDAR_PROCESO,

    //KERNEL - CPU
    CPU_DISPATCH,

    //IO - Kernel
    IO_TERMINADA,
    IO_DESCONECTADA,

    //CPU
    WRITE,
    READ, //30
    NOOP,
    GOTO,
    INSTRUCCION_INVALIDA
	
} op_code;


typedef struct
{
	int size;
	void* stream;
} t_buffer;

typedef struct
{
	op_code codigo_operacion;
	t_buffer* buffer;
} t_paquete;


t_log* iniciar_logger(char* path, char* descripcion, char* nivel);
void terminar_programa(int* conexiones, t_log* logger, t_config* config);
void liberar_conexion(int socket_cliente);

void crear_buffer(t_paquete* paquete);
t_paquete* crear_paquete(op_code cod_op);
void agregar_a_paquete(t_paquete* paquete, void* valor, int tamanio);
void* serializar_paquete(t_paquete* paquete, int bytes);
void enviar_paquete(t_paquete* paquete, int socket_cliente);
void eliminar_paquete(t_paquete* paquete);
void paquete(int conexion, op_code code);

void* recibir_buffer(int* size, int socket_cliente);
t_list* recibir_paquete(int socket_cliente);

#endif /* INIT_H_ */