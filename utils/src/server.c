#include"../include/server.h"

// Recibe el puerto, logger y nombre del servidor que lo utiliza
int iniciar_servidor(char* puerto, t_log* logger, char* tipoServer)
{
	int socket_servidor;

	struct addrinfo hints, *servinfo;

	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;
	hints.ai_flags = AI_PASSIVE;

	getaddrinfo(NULL, puerto, &hints, &servinfo);

	// Creamos el socket de escucha del servidor
	socket_servidor = socket(servinfo->ai_family,
                        servinfo->ai_socktype,
                        servinfo->ai_protocol);

	// Asociamos el socket a un puerto
	bind(socket_servidor, servinfo->ai_addr, servinfo->ai_addrlen);

	// Escuchamos las conexiones entrantes
	listen(socket_servidor, SOMAXCONN);

	freeaddrinfo(servinfo);
	log_info(logger,"\tServidor: %s", tipoServer);
    log_info(logger, "Listo para recibir al modulo cliente\n");

	return socket_servidor;
}

int esperar_cliente(int socket_servidor, t_log* logger, char* tipoCliente)
{
	// Aceptamos un nuevo cliente
	int socket_cliente;
	socket_cliente = accept(socket_servidor, NULL, NULL);

    if (socket_cliente == -1) { // Verificamos si hubo un error
        log_error(logger, "Error al aceptar la conexión: %s", strerror(errno));
        return -1; // Retornamos -1 en caso de error
    }

	return socket_cliente;
}

int recibir_operacion(int socket_cliente)
{
	int cod_op;
	if(recv(socket_cliente, &cod_op, sizeof(int), MSG_WAITALL) > 0)
		return cod_op;
	else
	{
		close(socket_cliente);
		return -1;
	}
}

/* /recibir_handshake original
int recibir_handshake(int socket_cliente,t_log* logger){
	int handshake,respuesta_positiva = 1, respuesta_negativa = 0;
	
	recv(socket_cliente,&handshake,sizeof(handshake),MSG_WAITALL);

	if(handshake){
		log_info(logger,"Reconozco al cliente!");
		send(socket_cliente,&respuesta_positiva,sizeof(respuesta_positiva),0);
		return handshake;
	}else{
		log_info(logger,"Cliente desconocido. Terminando conexión...");
		send(socket_cliente,&respuesta_negativa,sizeof(respuesta_negativa),0);
		liberar_conexion(socket_cliente);
		return 0;
	}

}
*/

int recibir_handshake(int socket_cliente,int cod_handshake,char* id_server,t_log* logger){
	int handshake = 0,respuesta_negativa = -1;
	
	ssize_t bytes_recibidos = recv(socket_cliente,&handshake,sizeof(int),MSG_WAITALL); //Recibo cod handshake del cliente
	
	if (bytes_recibidos <= 0) {
		log_info(logger, "Error o desconexión inesperada al recibir el handshake.");
		return 0;  // Error o desconexión, terminamos la conexión
	}

	if(handshake){
		send(socket_cliente,&cod_handshake,sizeof(int),0); //Envio valor de handshake que el cliente debe identificar
		char id_cliente[10]; 
		recv(socket_cliente,id_cliente,sizeof(id_cliente),MSG_WAITALL); //Recibo id cliente
		log_info(logger,"Reconozco al cliente %s!",id_cliente);
		send(socket_cliente,&id_server,sizeof(char)*10,0); //Envio id del server
		return 1;
	}else{
		log_info(logger,"Cliente desconocido. Terminando conexión...");
		send(socket_cliente,&respuesta_negativa,sizeof(respuesta_negativa),0);
		liberar_conexion(socket_cliente);
		return 0;
	}

}