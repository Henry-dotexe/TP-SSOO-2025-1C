#include "../include/conexiones.h"

void* aceptar_cpu(void* _) {
    while(1) {
        int fd_client_cpu = esperar_cliente(fd_server_cpu, logger, "CPU");
        
        // Recibir ID de CPU
        int id_cpu;
        recv(fd_client_cpu, &id_cpu, sizeof(id_cpu), MSG_WAITALL);

        //Enviar configuración específica del MMU al CPU
        enviar_configuracion_mmu(fd_client_cpu);
    
        //Establecer handshake con CPU
        recibir_handshake(fd_client_cpu, logger);

        // Crear o actualizar conexión
        cpu_conexion_t* cpu = buscar_o_crear_cpu(id_cpu);
        
        pthread_mutex_lock(&cpu->mutex);
        cpu->socket = fd_client_cpu;
        cpu->activo = true;
        pthread_mutex_unlock(&cpu->mutex);
        
        // Crear hilo para manejar la conexión
        pthread_create(&cpu->hilo, NULL, manejar_conexion_cpu, cpu);
        pthread_detach(cpu->hilo);
        
        log_info(logger, "Nueva conexión de CPU %d establecida", id_cpu);
    }
}

void enviar_configuracion_mmu(int fd_cpu) {
    int tam_pagina = valores_memoria.tam_pagina;
    int cant_niveles = valores_memoria.cantidad_niveles;
    
    send(fd_cpu, &tam_pagina, sizeof(int), 0);
    send(fd_cpu, &cant_niveles, sizeof(int), 0);
}

void crear_hilo_escucha_cpu(){
    pthread_t hilo_cpu;
    pthread_create(&hilo_cpu, NULL, (void*) aceptar_cpu, NULL);
    pthread_detach(hilo_cpu);
    log_debug(logger, "Hilo de escucha de CPU creado");
}

cpu_conexion_t* buscar_o_crear_cpu(int id_cpu) { 
    
    // Buscar la CPU en la lista de CPUs activas
    id_cpu_a_buscar = id_cpu; // Asignar el ID de CPU a buscar
    cpu_conexion_t* cpu = list_find(lista_cpu_activas, buscar_cpu_por_id);
    
    if (cpu == NULL) { 
        // Si no existe la CPU, se crea una nueva
        cpu = malloc(sizeof(cpu_conexion_t));
        
        // Inicializar los campos
        cpu->id_cpu = id_cpu;
        cpu->socket = -1;
        cpu->activo = false;
        
        // Inicializar el mutex
        pthread_mutex_init(&cpu->mutex, NULL);
        
        // Agregar a la lista de CPUs activas
        list_add(lista_cpu_activas, cpu);
        
        log_debug(logger, "CPU %d agregada a la lista", cpu->id_cpu);
    }
    
    return cpu;
}

// Función auxiliar para buscar CPU por ID
bool buscar_cpu_por_id(void* elemento) {
        cpu_conexion_t* cpu = (cpu_conexion_t*) elemento;
        return cpu->id_cpu == id_cpu_a_buscar;
    }

void* manejar_conexion_cpu(void* arg) {
    cpu_conexion_t* cpu = (cpu_conexion_t*)arg;
    
    while(cpu->activo) {
        // Recibir tipo de operación
        int tipo_operacion;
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
            case MEMORY_DUMP:
                manejar_memory_dump(cpu);
                break;
            case OPERACION_SWAP:
                manejar_operacion_swap(cpu);
                break;
        }
    }
    
    // Limpiar conexión
    pthread_mutex_lock(&cpu->mutex);
    cpu->activo = false;
    pthread_mutex_unlock(&cpu->mutex);
    
    return NULL;
}
