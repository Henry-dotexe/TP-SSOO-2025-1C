#ifndef SERVER_H_
#define SERVER_H_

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
int recibir_handshake(int socket_cliente,t_log* logger);


#endif /* SERVER_H_*/