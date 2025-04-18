#ifndef CLIENTE_H_
#define CLIENTE_H_

#include "init.h"
#include<stdio.h>
#include<stdlib.h>
#include<signal.h>
#include<sys/socket.h>
#include<netdb.h>
#include<string.h>
#include<commons/log.h>

int crear_conexion(char *ip, char* puerto, t_log* logger, char* server_name);
/** @brief Inicio de handshake de parte del cliente.
 *  @param cod_handshake Es el codigo handshake del cliente. Debe ser un numero positivo
 *  @param id_cliente Es el nombre del cliente iniciando el handshake (9 caracteres max).
 * 
 */
int handshake(int socket_server,int cod_handshake,char* id_cliente,t_log* logger);




#endif /* CLIENTE_H_ */