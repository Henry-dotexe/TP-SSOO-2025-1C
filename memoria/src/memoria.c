#include "../include/memoria.h"
#include "../include/declaraciones.h"

int main(int argc, char* argv[]) {
    /*TODO: IMPORTANTES: 
        -ordenar este código. 
        -descifrar cómo se obtiene el tamaño de un proceso (lo envía kernel o se calcula del txt?)
        -implementar acceso al swapfile.bin
        -implementar servidor multihilo para cpu (y para kernel?)
        -armar las interacciones con memoria (usar bitarray.h, process.h y memory.h)
        -introducir los logs necesarios
    */
    //------------------------------ INICIO ----------------------------//
    cargar_configuracion("../memoria.config");
    logger = iniciar_logger("../log_memoria.log", "Modulo MEMORIA", valores_memoria.log_level);

    char*           memoria_usuario = malloc(valores_memoria.tam_memoria);
    t_bitarray      *marcos         = inicializar_bitmap();
    tabla_paginas   *tabla          = crear_tabla_paginacion(1);

    lista_cpu_activas = list_create();

    //----------------------------------- CONEXIONES -----------------------------------//
    // INICIO Memoria como servidor //
    fd_memoria = iniciar_servidor(valores_memoria.puerto_escucha, logger, "MEMORIA");
    fd_kernel = esperar_cliente(fd_memoria,logger,"KERNEL");
    recibir_handshake(fd_kernel, logger);

    /*
    fd_cpu = esperar_cliente(fd_memoria,logger,"CPU");
    recibir_handshake(fd_cpu, logger);
    */
    fd_server_cpu = iniciar_servidor(valores_memoria.puerto_escucha_cpu, logger, "MEMORIA - CPU");
    crear_hilo_escucha_cpu();

    // Atender a CPU y Kernel
    //while(server_escuchar("MEMORIA")); //Funcion que estara en recepcion

    // paquete_instruccion: codigo_operacion , [parametros]
    //TODO: inicializar stream del pseudocodigo a memoria.c y enganchar el ifstream a la seria_
    //TODO: lizacion del paquete.
    //TODO: plantear como memoria identifica el fin de una operacion y reconoce cada argumento.

    // Envio config de mmu
    enviar_configuracion_mmu(fd_cpu);
    
    //---------------LECTURA DE INSTRUCCIONES A CPU----------------------//
    /*FILE* archivo = abrir_archivo("../include/pseudocodigo.txt");
    char linea[256]; // buffer para cada línea

    while(fgets(linea, sizeof(linea), archivo) != NULL) {
        char* token = strtok(linea, " ");
        t_paquete paquete_instruccion = *crear_paquete(token);

        while(sizeof(linea) != NULL) {
            token = strtok(linea, "");
            agregar_a_paquete(paquete_instruccion,token, sizeof(token));
        }
    }

    fclose(archivo);*/

    /* Fin de programa */
    destruir_listas();
    int conexiones[] = {fd_memoria, fd_server_cpu, -1}; // Agregar -1 como valor sentinel
	terminar_programa(conexiones, logger, config);

    return 0;
}

void cargar_configuracion(char* path) {
    config = config_create(path); //Leo el archivo de configuracion

    if (config == NULL) {
        perror("Archivo de configuracion de memoria no encontrado \n");
        exit(EXIT_FAILURE);
    }

    valores_memoria.puerto_escucha     = config_get_string_value(config, "PUERTO_ESCUCHA");
    valores_memoria.tam_memoria        = config_get_int_value(config, "TAM_MEMORIA");
    valores_memoria.tam_pagina         = config_get_int_value(config, "TAM_PAGINA");
    valores_memoria.entradas_por_tabla = config_get_int_value(config, "ENTRADAS_POR_TABLA");
    valores_memoria.cantidad_niveles   = config_get_int_value(config, "CANTIDAD_NIVELES");
    valores_memoria.retardo_memoria    = config_get_int_value(config, "RETARDO_MEMORIA");  
    valores_memoria.path_swapfile      = config_get_string_value(config, "PATH_SWAPFILE");
    valores_memoria.retardo_swap       = config_get_int_value(config, "RETARDO_SWAP");    
    valores_memoria.log_level          = config_get_string_value(config, "LOG_LEVEL");
    valores_memoria.dump_path          = config_get_string_value(config, "DUMP_PATH");
}

void crear_hilo_escucha_cpu(){
    pthread_t hilo_cpu;
    pthread_create(&hilo_cpu, NULL, (void*) aceptar_cpu, NULL);
    pthread_detach(hilo_cpu);
    log_debug(logger, "Hilo de escucha de CPU creado");
}

// Función para aceptar nuevas conexiones de CPU
void* aceptar_cpu(void* _) {
    while(1) {
        int fd_client_cpu = esperar_cliente(fd_server_cpu, logger, "CPU");
        
        // Recibir ID de CPU
        int id_cpu;
        recv(fd_client_cpu, &id_cpu, sizeof(id_cpu), MSG_WAITALL);
        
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

void destruir_listas(){
    void liberar_elemento(void* elemento) {
        free(elemento);
    };
    list_destroy_and_destroy_elements(lista_cpu_activas, liberar_elemento);
}

cpu_conexion_t* buscar_o_crear_cpu(int id_cpu) { 
    // Función auxiliar para buscar CPU por ID
    void* buscar_cpu_por_id(void* elemento) {
        cpu_conexion_t* cpu = (cpu_conexion_t*) elemento;
        return cpu->id_cpu == id_cpu;
    }
    
    // Buscar la CPU en la lista de CPUs activas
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

// Función para manejar cada conexión de CPU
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

instruccion_t obtener_codigo_operacion(const char* nombre) {
    for (size_t i = 0; i < NUM_INSTRUCCIONES; ++i) {
        if (strcmp(nombre, operaciones[i].nombre) == 0) {
            return operaciones[i].cod_op;
        }
    }
    return DESCONOCIDA;
}
FILE* abrir_archivo(const char* nombre_archivo) {
    FILE* archivo = fopen(nombre_archivo, "r");
    if (archivo == NULL) {
        perror("Error al abrir el archivo");
        return NULL;
    }
    return archivo;
}
void procesar_archivo(const char* nombre_archivo) {
    FILE* archivo = fopen(nombre_archivo, "r");
    char linea[256]; // buffer para cada línea

    while (fgets(linea, sizeof(linea), archivo) != NULL) {
        // Eliminar salto de línea si está
        linea[strcspn(linea, "\n")] = 0;

        // Obtener el primer token (la instrucción)
        char* token = strtok(linea, " ");
        if (token == NULL) continue;

        instruccion_t cod_op = obtener_codigo_operacion(token);

        // Aquí podrías procesar los parámetros restantes usando strtok(NULL, " ")
    }

    fclose(archivo);
}

tabla_paginas* crear_tabla_paginacion(int nivel_actual){
    int cantidad_entradas   = valores_memoria.entradas_por_tabla;
    int cantidad_niveles    = valores_memoria.cantidad_niveles;
    
    tabla_paginas *tabla        = malloc(sizeof(tabla_paginas));
    tabla->nivel                = nivel_actual;
    tabla->cantidad_entradas    = cantidad_entradas;
    tabla->entradas             = calloc(cantidad_entradas, sizeof(void*));

    if(nivel_actual < cantidad_niveles) {
        for (int i = 0; i < cantidad_entradas; i++){
            tabla->entradas[i] = crear_tabla_paginacion(nivel_actual + 1);
        }
    }

    return tabla;
}

void enviar_configuracion_mmu(int fd_cpu) {
    int tam_pagina = valores_memoria.tam_pagina;
    int cant_niveles = valores_memoria.cantidad_niveles;

    send(fd_cpu, &tam_pagina, sizeof(int), 0);
    send(fd_cpu, &cant_niveles, sizeof(int), 0);
}
/*
__Parametros por funcion__
NOOP: ninguno

WRITE:
    - int direccion_fisica
    - char* datos

READ:
    - int direccion_fisica
    - int tamanio

GOTO:
    - int valor

IO:
    - char* dispositivo
    - int   tiempo

INIT_PROC:
    - char* archivo_instrucciones
    - int tamanio

DUMP_MEMORY: ninguno

EXIT: ninguno
*/

t_bitarray *inicializar_bitmap() {
    int cantidad_marcos = valores_memoria.tam_memoria/valores_memoria.tam_pagina
    int espacio_total_bitmap = (cantidad_marcos + 7) / 8;
    char* bitmap_marcos         =   malloc(espacio_total_bitmap);
    char* bitmap_marcos         =   memset(bitmap_marcos, 0, espacio_total_bitmap); 
    return bitarray_create_with_mode(bitmap_marcos, cantidad_marcos, LSB_FIRST);
}