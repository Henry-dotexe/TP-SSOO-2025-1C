#include "../include/memoria.h"
#include "../include/declaraciones.h"

int main(int argc, char* argv[]) {
    /*TODO: IMPORTANTES: 
        -ordenar este código.    
        -implementar servidor multihilo para cpu (y para kernel?)
        -armar las interacciones con memoria (usar bitarray.h, process.h y memory.h)
        -introducir los logs necesarios
    */
    //------------------------------ INICIO ----------------------------//
    cargar_configuracion("../memoria.config");
    logger = iniciar_logger("../log_memoria.log", "Modulo MEMORIA", valores_memoria.log_level);

    //valores que me facilitan la vida si tengo declarados en algún lado y tengo que ver a donde mover:
    int total_frames    =  valores_memoria.tam_memoria / valores_memoria.tam_pagina;
                        

    char*           memoria_usuario = malloc(valores_memoria.tam_memoria);
    t_bitarray      *marcos         = inicializar_bitmap();
    tabla_paginas   *tabla          = crear_tabla_paginacion(1);
    FILE            *swapfile       = inicializar_swapfile();

    //VARIABLES UTILES

    base                = memoria_usuario;
    memoria_disponible  = valores_memoria.tam_memoria;

    lista_cpu_activas = list_create();

    //----------------------------------- CONEXIONES -----------------------------------//
    // INICIO Memoria como servidor //
    fd_memoria = iniciar_servidor(valores_memoria.puerto_escucha, logger, "MEMORIA");
    fd_kernel = esperar_cliente(fd_memoria,logger,"KERNEL");
    recibir_handshake(fd_kernel, logger);

    fd_server_cpu = iniciar_servidor(valores_memoria.puerto_escucha_cpu, logger, "MEMORIA - CPU");
    crear_hilo_escucha_cpu();

    // Envio config de mmu
    enviar_configuracion_mmu(fd_cpu);
    

    /* Fin de programa */
    //destruir_listas();
    int conexiones[] = {fd_memoria, fd_server_cpu, -1}; // Agregar -1 como valor sentinel
	terminar_programa(conexiones, logger, config);

    return 0;
}

// FUNCIONES INICIALIZADORAS:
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

tabla_paginas* crear_tabla_paginacion(int nivel_actual){
    int cantidad_entradas   = valores_memoria.entradas_por_tabla;
    int cantidad_niveles    = valores_memoria.cantidad_niveles;
    
    tabla_paginas *tabla        = malloc(sizeof(tabla_paginas));
    tabla->nivel                = nivel_actual;
    tabla->cantidad_entradas    = cantidad_entradas;
    tabla->entrada             = calloc(cantidad_entradas, sizeof(void*));

    if(nivel_actual < cantidad_niveles) {
        for (int i = 0; i < cantidad_entradas; i++){
            tabla->entrada[i] = crear_tabla_paginacion(nivel_actual + 1);
        }
    }
    else
    {
        for (int i = 0; i < cantidad_entradas; i++){
            tabla->entrada[i] = crear_entrada_final();
        } 
    }

    return tabla;
}

entrada_final* crear_entrada_final() {
    entrada_final *entrada = malloc(sizeof(entrada_final));
    entrada->nivel = valores_memoria.cantidad_niveles; 
    entrada->marco = -1; // Inicialmente sin marco asignado
    entrada->pid = -1; // Inicialmente sin PID asignado
    return entrada;
}

t_bitarray *inicializar_bitmap() {
    int cantidad_marcos = valores_memoria.tam_memoria / valores_memoria.tam_pagina;
    int espacio_total_bitmap = (cantidad_marcos + 7) / 8;
    char* bitmap_marcos         =   malloc(espacio_total_bitmap);
    memset(bitmap_marcos, 0, espacio_total_bitmap); 
    return bitarray_create_with_mode(bitmap_marcos, cantidad_marcos, LSB_FIRST);
}

FILE *inicializar_swapfile() {
    FILE *swapfile = fopen(valores_memoria.path_swapfile, "r+b");
    if (swapfile == NULL) {
        perror("Error al abrir el archivo de swap");
        exit(EXIT_FAILURE);
    }
    return swapfile;
}

// CONEXIONES

// Función para aceptar nuevas conexiones de CPU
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








// LECTURA DE UN PROCESO

t_proceso* inicializar_proceso(int pid, int tamanio, const char* nombre_archivo) {
    if (pid < 0 || tamanio <= 0 || nombre_archivo == NULL || tamanio > memoria_disponible) {
        perror("Error al inicializar el proceso");
        return NULL;
    }
    t_proceso* proceso = malloc(sizeof(t_proceso));
    proceso->pid = pid;
    proceso->tamanio = tamanio;
    proceso->nombre_archivo = strdup(nombre_archivo);
    proceso->instrucciones = list_create();
    procesar_archivo(nombre_archivo, proceso->instrucciones);
    proceso->metricas = (t_metricas) {
        .accesos_a_tabla = 0,
        .instrucciones_solicitadas = 0,
        .bajadas_a_swap = 0,
        .subidas_a_memoria = 0,
        .lecturas_de_memoria = 0,
        .escrituras_de_memoria = 0
    };
    proceso->marcos_ocupados = list_create();
    
    log_info(logger, "## PID: <%d> - Proceso Creado - Tamaño: <%d>", pid, tamanio);

    return proceso;
}

FILE* abrir_archivo(const char* nombre_archivo) {
    FILE* archivo = fopen(nombre_archivo, "r");
    if (archivo == NULL) {
        perror("Error al abrir el archivo");
        return NULL;
    }
    return archivo;
}

void procesar_archivo(const char* nombre_archivo, t_list* lista_instrucciones) {
    FILE* archivo = fopen(nombre_archivo, "r");
    char linea[256]; // buffer para cada línea
    int cantidad = 0; // contador de instrucciones leídas
    t_instruccion* instruccion = malloc(sizeof(t_instruccion));
    
    while (fgets(linea, sizeof(linea), archivo) != NULL) {
        // Eliminar salto de línea si está
        linea[strcspn(linea, "\n")] = 0;
        
        // Variables para almacenar tokens temporales
        char* token;
        char* operador  = NULL;
        char* arg1      = NULL;
        char* arg2      = NULL;
        
        token = strtok(linea, " ");
        if (token!= NULL){
            operador = token;
            
            token = strtok(linea, " ");
            if (token != NULL) {
                arg1 = token;
                
                token = strtok(linea, " ");
                if (token != NULL) {
                    arg2 = token;
                }
            }
        }
        
        
        instruccion->operador   = operador;
        instruccion->arg1       = arg1;
        instruccion->arg2       = arg2;
        
        list_add(lista_instrucciones, instruccion);
    }
    
    fclose(archivo);
}


void asignar_memoria (t_proceso* proceso, t_bitarray* marcos, tabla_paginas* tabla) {
    int marcos_necesarios = (proceso->tamanio + valores_memoria.tam_pagina - 1) / valores_memoria.tam_pagina;
    for (int i = 0; i < marcos_necesarios; i++) {
        for (int j = 0; j < valores_memoria.tam_memoria / valores_memoria.tam_pagina; j++) {
            if (bitarray_test_bit(marcos, j) == 0) {
                asignar_marco(proceso, tabla, j);
                bitarray_set_bit(marcos, j);
                
            }
        }
    }
}   

void asignar_marco(t_proceso* proceso, tabla_paginas* tabla, int marco) {
    for (int i = 0; i < valores_memoria.entradas_por_tabla; i++) {
        
        if (tabla->nivel == valores_memoria.cantidad_niveles){
            entrada_final *entrada = (entrada_final*) tabla->entrada[i];
            if (entrada->marco == -1) {
                entrada->marco  = marco;
                entrada->pid    = proceso->pid;
                list_add(proceso->marcos_ocupados, (void*)(intptr_t)marco);    
                cambiar_memoria_disponible(-1);
                break;
            }
        }
        else if (tabla->nivel < valores_memoria.cantidad_niveles) {
            asignar_marco(proceso, (tabla_paginas*)tabla->entrada[i], marco);
        }   //  cuando quiera obtener un marco de la lista, debería hacerlo así;
            //      int marco = (int)(intptr_t)list_get(proceso->marcos_ocupados, index);
    }
    
    //TODO: implementar error ante que no tenga marcos para asignar?

}

void suspender_proceso(t_proceso* proceso) {
    escribir_swap(proceso);
    liberar_memoria(proceso, tabla);
}

void liberar_memoria(t_proceso* proceso, tabla_paginas* tabla){
    for(int i = 0; i < valores_memoria.cantidad_niveles; i++){
        for(int j = 0; j < valores_memoria.entradas_por_tabla; j++){

            if( tabla->nivel  == valores_memoria.cantidad_niveles) {
            entrada_final *entrada = (entrada_final*) tabla->entrada[j];
                if (entrada->pid == proceso->pid) {
                    entrada->marco  = -1;
                    entrada->pid    = -1;
                    cambiar_memoria_disponible(1);
                }
            }
            else if (tabla->nivel < valores_memoria.cantidad_niveles) {
                liberar_memoria(proceso, (tabla_paginas*)tabla->entrada[j]);
            }   //  si no es la última tabla, sigo buscando en las tablas de páginas

        }
    }
}

int cambiar_memoria_disponible(int modo){
    if (modo == 1) {
        if (memoria_disponible + valores_memoria.tam_pagina > valores_memoria.tam_memoria) {
            perror("No se puede aumentar la memoria disponible más allá del tamaño total de memoria");
            return -1;
        }
        memoria_disponible += valores_memoria.tam_pagina;
    } else if (modo == -1) {
        if (memoria_disponible - valores_memoria.tam_pagina < 0) {
            perror("No hay suficiente memoria disponible");
            return -1;
        }
        memoria_disponible -= valores_memoria.tam_pagina;
    } 
    else {
        perror("Modo inválido. Use 1 para aumentar o -1 para disminuir la memoria disponible.");
        return -1;
    }
    return 0;
}


int escribir_swap(t_proceso* proceso) {
    while (!list_is_empty(proceso->marcos_ocupados)){
        int marco_a_desocupar = (int)(intptr_t)list_remove(proceso->marcos_ocupados, 0);
        const char* base_char = (const char*)base;
        const char* puntero = base_char + marco_a_desocupar * valores_memoria.tam_pagina;
        escribir_marco_swap(valores_memoria.path_swapfile, (const void*)puntero, valores_memoria.tam_pagina);
    }

}

int escribir_marco_swap(const char* path_swapfile, const void *puntero_memoria, size_t tamanio_escritura) {
    FILE *fp = fopen(path_swapfile, "wb");  // Abrir en modo escritura binaria
    if (!fp) {
        perror("Error abriendo el archivo de swap");
        return -1;
    }

    size_t escritos = fwrite(puntero_memoria, 1, tamanio_escritura, fp);
    if (escritos != tamanio_escritura) {
        perror("Error al escribir en el archivo de swap");
        fclose(fp);
        return -1;
    }

    if (fclose(fp) != 0) {
        perror("Error al cerrar el archivo de swap");
        return -1;
    }

    return 0;
}


int acceso_tabla_paginas(t_proceso* proceso, tabla_paginas* tabla, int* direccion_logica) {
    for (int i = 0; i < valores_memoria.entradas_por_tabla; i++) {
        if (tabla->entrada[i] == direccion_logica[tabla->nivel]){

            proceso->metricas.accesos_a_tabla ++;
            //TODO: incorporar retardo de acceso.

            if (tabla->nivel == valores_memoria.cantidad_niveles) {
                entrada_final *entrada = (entrada_final*) tabla->entrada[i];
                return entrada->marco;
            }

            return acceso_tabla_paginas(proceso, tabla->entrada[i], direccion_logica);

        }
    }
}

char* lectura_memoria(t_proceso* proceso, int direccion_fisica) {
    proceso->metricas.lecturas_de_memoria++;
    //TODO: implementar lectura
    // return lectura;
}

char* escritura_memoria(t_proceso* proceso, int direccion_fisica, char* escritura) {
    proceso->metricas.escrituras_de_memoria++;
    //TODO: implementar escritura
    return "OK";
}

//  FINALIZACION
    
void destruir_listas(){

    void liberar_elemento(void* elemento) {
        free(elemento);
    };
    list_destroy_and_destroy_elements(lista_cpu_activas, liberar_elemento);
}

    //TODO:  FUNCIONES A DESARROLLAR

void des_suspender_proceso(t_proceso* proceso) {}

void finalizar_proceso(t_proceso* proceso) {
    
    log_info(logger, "## PID: <%d> - Proceso Destruido - Métricas - \
    Acc.T.Pag: <%d>; Inst.Sol.: <%d>; SWAP: <%d>; Mem.Prin.: <%d>; \
    Lec.Mem.: <%d>; Esc.Mem.: <%d>", proceso->pid, proceso->metricas.accesos_a_tabla, \
    proceso->metricas.instrucciones_solicitadas, proceso->metricas.bajadas_a_swap, \
    proceso->metricas.subidas_a_memoria, proceso->metricas.lecturas_de_memoria, \
    proceso->metricas.escrituras_de_memoria);
}

 void leer_pagina_completa() {}

 void actualizar_pagina_completa() {}

 void memory_dump() {}

 void manejar_swap() {}
