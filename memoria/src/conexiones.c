#include "../include/conexiones.h"

void* aceptar_cpu(void* _) {
    while(1) {
        int fd_client_cpu = esperar_cliente(fd_server_cpu, logger, "CPU");
        
        // Recibir ID de CPU
        int id_cpu = recibir_handshake(fd_client_cpu, logger);//Recibo el id de CPU para identificarla

        //Enviar configuración específica del MMU al CPU
        enviar_configuracion_mmu(fd_client_cpu);

        // Crear o actualizar conexión
        cpu_conexion_t* cpu = buscar_o_crear_cpu(id_cpu);
        cpu->socket = fd_client_cpu;
        
        // Crear hilo para manejar la conexión
        pthread_create(&cpu->hilo, NULL, manejar_conexion_cpu, cpu);
        pthread_detach(cpu->hilo);
        
        log_info(logger, "Nueva conexión de CPU %d establecida", id_cpu);
    }
}

void aceptar_kernel() {
    while(1) {
        fd_kernel = esperar_cliente(fd_memoria, logger, "KERNEL");
        
        // Establecer handshake con Kernel
        recibir_handshake(fd_kernel, logger);

        pthread_t hilo_kernel;
        pthread_create(&hilo_kernel, NULL, atender_kernel, NULL);
        pthread_detach(hilo_kernel);
        log_debug(logger, "Conexión con Kernel establecida");
        
    }
}

void crear_hilo_escucha_cpu(){
    pthread_t hilo_cpu;
    pthread_create(&hilo_cpu, NULL, (void*) aceptar_cpu, NULL);
    pthread_detach(hilo_cpu);
    log_debug(logger, "Hilo de escucha de CPU creado");
}

void crear_hilo_escucha_kernel(){
    pthread_t hilo_kernel;
    pthread_create(&hilo_kernel, NULL, (void*) aceptar_kernel, NULL);
    pthread_detach(hilo_kernel);
    log_debug(logger, "Hilo de escucha de Kernel creado");
}

void enviar_configuracion_mmu(int fd_cpu) {
    int tam_pagina = valores_memoria.tam_pagina;
    int cant_niveles = valores_memoria.cantidad_niveles;
    t_paquete* paquete = crear_paquete(cod_op); //TODO: qué código usamos para enviar config?
    agregar_a_paquete(paquete, &tam_pagina, sizeof(int)); 
    agregar_a_paquete(paquete, &cant_niveles, sizeof(int)); 
    enviar_paquete(paquete, fd_memoria); 
    eliminar_paquete(paquete); 
}

cpu_conexion_t* buscar_o_crear_cpu(int id_cpu) { 
    
    void* buscar_cpu_por_id(void* elemento) {
        cpu_conexion_t* cpu = (cpu_conexion_t*) elemento;
        return cpu->id_cpu == id_cpu;
    };
    
    // Buscar la CPU en la lista de CPUs activas
    cpu_conexion_t* cpu = list_find(lista_cpu_activas, (void*) buscar_cpu_por_id); //Busca la CPU por id y la retorna. Retorna NULL si no existe
    
    if (cpu == NULL) { // Si no existe la CPU, se crea una nueva
        cpu = malloc(sizeof(cpu_conexion_t));
        
        // Inicializar los campos
        cpu->id_cpu = id_cpu;
        cpu->socket = -1;
        cpu->activo = true; // Por defecto, se considera la conexion activa ya que el CPU que se conecto esta ejecutando
        cpu->hilo = 0;
        
        // Agregar a la lista de CPUs activas
        pthread_mutex_lock(&mutex_lista_cpu_activas);
        list_add(lista_cpu_activas, cpu);
        pthread_mutex_unlock(&mutex_lista_cpu_activas);
        
        log_debug(logger, "CPU %d agregada a la lista", cpu->id_cpu);
    }
    
    return cpu;
}

void* manejar_conexion_cpu(void* arg) {
    cpu_conexion_t* cpu = (cpu_conexion_t*)arg;
    
    while(cpu->activo) {
        // Recibir tipo de operación
        int tipo_operacion; //TODO Usar op_code como tipo de dato
        if(recv(cpu->socket, &tipo_operacion, sizeof(tipo_operacion), MSG_WAITALL) <= 0) {
            log_error(logger, "Error en conexión con CPU %d", cpu->id_cpu);
            break;
        }

        
        // Procesar según el tipo de operación
        switch(tipo_operacion) { 
            case SOLICITUD_INSTRUCCION:
                manejar_solicitud_instruccion(cpu);
                break;
            case ACCESO_TABLA_PAGINAS:
                manejar_acceso_tabla_paginas(cpu);
                break;
            case LECTURA_MEMORIA:
                manejar_lectura_memoria(cpu);
                break;
            case ESCRITURA_MEMORIA:
                manejar_escritura_memoria(cpu);
                break;
            case LECTURA_PAGINA; //TODO Revisar sintaxis 
                manejar_lectura_pagina(cpu);
                break;
            case ACTUALIZACION_PAGINA;
                manejar_actualizacion_pagina(cpu);
                break;
        }
    }
    
    // Limpiar conexión
    pthread_mutex_lock(&cpu->mutex);
    cpu->activo = false;
    pthread_mutex_unlock(&cpu->mutex);
    
    return NULL;
}

void atender_kernel(void* arg) {
    op_code cod_op;
    int socket_kernel = *(int*)arg; //Socket del kernel
    
    if (recv(socket_kernel, &cod_op, sizeof(op_code), MSG_WAITALL) < 1) {
        log_debug(logger, "Cliente desconectado");
        return;
    }
    t_list* lista_parametros = recibir_paquete(socket_kernel);
    int pid = *(int*)list_get(lista_parametros, 0);
    switch(cod_op){
        case CREAR_PROCESO:
            int size_proceso = *(int*)list_get(lista_parametros, 1);
            char* nombre_archivo = *(char**)list_get(lista_parametros, 2);
            inicializar_proceso(pid,size_proceso,nombre_archivo);
            //TODO Respuesta positiva o negativa al kernel
            break;

        case FINALIZAR_PROCESO:
            //t_proceso* proceso = buscar_proceso(pid); //buscar proceso por pid
            //finalizar_proceso(proceso);
            int respuesta = 1; //Proceso finalizado correctamente
            send(socket_kernel, &respuesta,sizeof(int),0);
            break;
        
        case HACER_DUMP:
            //peticion_memory_dump();
            break;
        
        case -1:
            log_error(logger, "El cliente 'KERNEL' se desconecto");
            control_key = 0;
            break;

        default:
            log_warning(logger,"Operacion %d desconocida.",cod_op);
            break;
    }
    close(socket_kernel);
    log_debug(logger, "Atención a modulo Kernel finalizada. Finalizando hilo de atencion");
}

int manejar_solicitud_instruccion(cpu_conexion_t* cpu) { //TODO: chequear que tan legal está esta función. Cómo conecto procesos.c con conexiones.c?
    int program_counter; // Recibir contador de programa
    
    t_proceso* proceso = obtener_proceso_del_CPU(cpu);
    t_paquete* paquete = crear_paquete(INSTRUCCION); //o ENVIAR_INSTR?
    
    recv(cpu->socket, &program_counter, sizeof(int), MSG_WAITALL);

    
    t_instruccion* instruccion = list_get(proceso->instrucciones, program_counter);
    if (instruccion == NULL) {
        perror("Instrucción no encontrada en el proceso");
        eliminar_paquete(paquete);
        return;
    }
    agregar_a_paquete(paquete, instruccion->operador, sizeof(const char*));
    agregar_a_paquete(paquete, instruccion->arg1, sizeof(const char*));
    agregar_a_paquete(paquete, instruccion->arg2, sizeof(const char*));
    enviar_paquete(paquete, cpu->socket);
    eliminar_paquete(paquete);

    return 0;
}

int manejar_acceso_tabla_paginas(cpu_conexion_t* cpu) {
    t_proceso* proceso = obtener_proceso_del_CPU(cpu);
    //TODO: SERIALIZAR DESEMPAQUETADO DE LA DIRECCIÓN LÓGICA
    recv(cpu->socket, &direccion_logica, sizeof(direccion_logica), MSG_WAITALL);
    
    int marco = acceso_tabla_paginas(proceso, tabla_paginacion, direccion_logica);
    
    if (marco == -1) {
        perror("Error al acceder a la tabla de páginas para el PID %d", proceso->pid);
        return;
    }
    
    // Enviar marco encontrado al CPU
    send(cpu->socket, &marco, sizeof(int), 0); //código para acceso de tabla?

    return 0;
}

int manejar_lectura_memoria(cpu_conexion_t* cpu){//TODO: están bien estas serializaciones?
    t_proceso* proceso = obtener_proceso_del_CPU(cpu);
    int direccion_fisica; // Recibir dirección física
    int tamanio; // Recibir tamaño de la lectura
    recv(cpu->socket, &direccion_fisica, sizeof(int), MSG_WAITALL);
    recv(cpu->socket, &tamanio, sizeof(int), MSG_WAITALL);

    void* direccion_fisica_ptr = (void*)(intptr_t)direccion_fisica; // Convertir a puntero
    char* lectura = lectura_memoria(proceso, direccion_fisica_ptr, tamanio);
    
    if (lectura == NULL) {
        perror("Error al leer memoria para el PID %d", proceso->pid);
        return;
    }

    t_paquete* paquete = crear_paquete(READ_MEM_RESPUESTA);
    agregar_a_paquete(paquete, lectura, tamanio);
    enviar_paquete(paquete, cpu->socket);
    eliminar_paquete(paquete);
    free(lectura); // Liberar memoria de la lectura
    return 0;
}

int manejar_escritura_memoria(cpu_conexion_t* cpu){
    t_proceso* proceso = obtener_proceso_del_CPU(cpu);
    int direccion_fisica; // Recibir dirección física
    int tamanio; // Recibir tamaño de la escritura
    void* pagina_actualizada; // Recibir página actualizada
    
    recv(cpu->socket, &direccion_fisica, sizeof(int), MSG_WAITALL);
    recv(cpu->socket, &tamanio, sizeof(int), MSG_WAITALL);
    pagina_actualizada = malloc(tamanio);
    recv(cpu->socket, pagina_actualizada, tamanio, MSG_WAITALL);

    void* direccion_fisica_ptr = (void*)(intptr_t)direccion_fisica; // Convertir a puntero
    char* resultado = escritura_memoria(proceso, direccion_fisica_ptr, pagina_actualizada, tamanio);
    
    if (resultado == NULL) {
        perror("Error al escribir memoria para el PID %d", proceso->pid);
        free(pagina_actualizada); // Liberar memoria de la página actualizada
        return;
    }

    t_paquete* paquete = crear_paquete(WRITE_MEM_RESPUESTA);
    agregar_a_paquete(paquete, resultado, strlen(resultado) + 1); // +1 para incluir el terminador nulo
    enviar_paquete(paquete, cpu->socket);
    eliminar_paquete(paquete);
    free(pagina_actualizada); // Liberar memoria de la página actualizada
    return 0;
}

int manejar_lectura_pagina(cpu_conexion_t* cpu) {
    
    t_proceso* proceso = obtener_proceso_del_CPU(cpu);
    int direccion_fisica; // Recibir dirección física
    recv(cpu->socket, &direccion_fisica, sizeof(int), MSG_WAITALL);
    
    void* direccion_fisica_ptr = (void*)(intptr_t)direccion_fisica; // Convertir a puntero
    char* lectura = lectura_memoria(proceso, direccion_fisica_ptr, valores_memoria.tam_pagina);
    
    if (lectura == NULL) {
        perror("Error al leer pagina en memoria para el PID %d", proceso->pid);
        return;
    }

    t_paquete* paquete = crear_paquete(READ_MEM_RESPUESTA);
    agregar_a_paquete(paquete, lectura, valores_memoria.tam_pagina);
    enviar_paquete(paquete, cpu->socket);
    eliminar_paquete(paquete);
    free(lectura); // Liberar memoria de la lectura
    return 0;
}

int manejar_actualizacion_pagina(cpu_conexion_t* cpu) {
    t_proceso* proceso = obtener_proceso_del_CPU(cpu);
    int direccion_fisica; // Recibir dirección física
    void* pagina_actualizada; // Recibir página actualizada

    recv(cpu->socket, &direccion_fisica, sizeof(int), MSG_WAITALL);
    pagina_actualizada = malloc(valores_memoria.tam_pagina);
    recv(cpu->socket, pagina_actualizada, valores_memoria.tam_pagina, MSG_WAITALL);

    void* direccion_fisica_ptr = (void*)(intptr_t)direccion_fisica; // Convertir a puntero
    char* resultado = actualizar_pagina_completa(proceso, direccion_fisica_ptr, pagina_actualizada);

    if (resultado == NULL) {
        perror("Error al al actualizar la pagina en memoria para el PID %d", proceso->pid);
        free(pagina_actualizada); // Liberar memoria de la página actualizada
        return;
    }

    t_paquete* paquete = crear_paquete(WRITE_MEM_RESPUESTA);
    agregar_a_paquete(paquete, resultado, strlen(resultado) + 1); // +1 para incluir el terminador nulo
    enviar_paquete(paquete, cpu->socket);
    eliminar_paquete(paquete);
    free(pagina_actualizada); // Liberar memoria de la página actualizada
    return 0;
}


t_proceso* obtener_proceso_del_CPU(cpu_conexion_t* cpu) {
    
    int pid;
    recv(cpu->socket, &pid, sizeof(int), MSG_WAITALL);

    bool mismo_PID(void* elemento) {
        t_proceso* proceso = (t_proceso*) elemento;
        return proceso->pid == pid;
    }

    t_proceso* proceso = list_find(lista_procesos, (void*)mismo_PID);

    if (proceso == NULL) {
        perror("Proceso no encontrado para el PID especificado");
        return NULL;
    }
    return proceso;
}

