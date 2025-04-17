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

typedef enum {
    //Codigos Handshakes
    HANDSHAKE,                  // 0
    CLIENTE_KERNEl_MEM,
    CLIENTE_KERNEl_DISPATCH,
    CLIENTE_KERNEl_INTERRUPT,
    CLIENTE_CPU_MEM,
    CLIENTE_MEM_FS,


	//Kernel - CPU
    PROCESAR_TID,
    INICIAR_PROCESO,
    INICIAR_PLANIFICACION,
    DETENER_PLANIFICACION,
    PROCESS_DISPATCH,            //10
    PROCESS_INTERRUPT,
	DEVOLUCION_TID,
	//SYSCALLS
    DO_DUMP_MEMORY,
    DO_IO,
    DO_PROCESS_CREATE,
    DO_THREAD_CREATE,
    DO_THREAD_JOIN,
    DO_THREAD_CANCEL,
    DO_MUTEX_CREATE,
    DO_MUTEX_LOCK,               //20
    DO_MUTEX_UNLOCK,
    DO_THREAD_EXIT,
    DO_PROCESS_EXIT,

	//Kernel - Memoria
    CREAR_PROCESO,
    CREAR_HILO,
    HACER_DUMP,
    OK_FIN_DUMP,
    ERROR_FIN_DUMP,
    OK,
    NO_OK,                        //30
    MEMORIA_LIBERADA,
    OK_FIN_PROCESO,
    OK_HILO_CREADO,

    FINALIZAR_PROCESO,
    FINALIZAR_HILO,
    OK_HILO_EXIT,

	//CPU - Memoria
	INSTRUCCIONES,
	INTERRUPCION,
	SOLICITUD_CONTEXTO,
	GUARDAR_CONTEXTO,           //40
    ENVIAR_CONTEXTO,               
    ENVIAR_INSTR,
    READ_MEM_CPU_MEMORIA,
    WRITE_MEM_CPU_MEMORIA,
    READ_MEM_RESPUESTA,             //45 

	//Memoria - Filesystem
    MEMORY_DUMP,
    OK_DUMP,
    ERROR_DUMP,                 //48 TOTAL
    

	//Memoria - Filesystem :D
	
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