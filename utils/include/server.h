#ifndef SERVER_H_
#define SERVER_H_

#include "init.h"
#include<stdio.h>
#include<stdlib.h>
#include<sys/socket.h>
#include<unistd.h>
#include<netdb.h>
#include<commons/log.h>
#include<commons/collections/list.h>
#include<string.h>
#include<assert.h>
#include <errno.h>


int iniciar_servidor(char* puerto, t_log* logger, char* tipoServer);
int esperar_cliente(int socket_servidor, t_log* logger, char* tipoCliente);
int recibir_operacion(int);
/** @brief Recepcion por parte del server del handshake iniciado por el cliente.
 *  @param cod_handshake Es el codigo handshake del server. Debe ser un numero positivo.
 *  @param id_cliente Es el nombre del server respondiendo el handshake (9 caracteres max).
 * 
 */
int recibir_handshake(int socket_cliente,int cod_handshake,char* id_server,t_log* logger);


#endif /* SERVER_H_*/