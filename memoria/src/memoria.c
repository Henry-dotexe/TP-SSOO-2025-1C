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

    //valores que me facilitan la vida si tengo declarados en algún lado y tengo que ver a donde mover:
    int total_frames    =  valores_memoria.tam_memoria / valores_memoria.tam_pagina
    int memoria_libre = valores_memoria.tam_memoria
                        

    char*           memoria_usuario = malloc(valores_memoria.tam_memoria);
    t_bitarray      *marcos         = inicializar_bitmap();
    tabla_paginas   *tabla          = crear_tabla_paginacion(1);

    //VARIABLES UTILES
    memoria_disponible = valores_memoria.tam_memoria;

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

    /*
    TODO: Faltaria un while o un contador?
    
    Sin un while solo se crearia la tabla de nivel 1, y no se crearian las tablas de los niveles siguientes. 
    */  
    
    if(nivel_actual < cantidad_niveles) {
        for (int i = 0; i < cantidad_entradas; i++){
            tabla->entrada[i] = crear_tabla_paginacion(nivel_actual + 1);
        }
    }
    else
    {
        for (int i = 0; i < cantidad_entradas; i++){
            tabla->entrada[i] = entrada_final* entrada;
        } 
    }

    return tabla;
}

t_bitarray *inicializar_bitmap() {
    int cantidad_marcos = total_frames;
    int espacio_total_bitmap = (cantidad_marcos + 7) / 8;
    char* bitmap_marcos         =   malloc(espacio_total_bitmap);
    char* bitmap_marcos         =   memset(bitmap_marcos, 0, espacio_total_bitmap); 
    return bitarray_create_with_mode(bitmap_marcos, cantidad_marcos, LSB_FIRST);
}

void crear_hilo_escucha_cpu(){
    pthread_t hilo_cpu;
    pthread_create(&hilo_cpu, NULL, (void*) aceptar_cpu, NULL);
    pthread_detach(hilo_cpu);
    log_debug(logger, "Hilo de escucha de CPU creado");
}

/* 
    - Por cada PID, leer las instrucciones y guardarlas de forma estructurada para poder devolverlas a CPU 
(cómo las guardo y se las mando?)
    - Inicializar swapfile.bin
    - Inicializar listado de métricas por proceso

*/
// ----------------------------------------------------------------------------------------------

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

operador_t obtener_codigo_operacion(const char* nombre) {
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
void procesar_archivo(const char* nombre_archivo, t_list lista_instrucciones) {
    FILE* archivo = fopen(nombre_archivo, "r");
    char linea[256]; // buffer para cada línea
    int cantidad = 0; // contador de instrucciones leídas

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

        operador_t cod_op = obtener_codigo_operacion(operador);

        instruccion->operador   = cod_op;
        instruccion->arg1       = arg1;
        instruccion->arg2       = arg2;

        list_add(lista_instrucciones, instruccion);
    }

    fclose(archivo);
}

void enviar_configuracion_mmu(int fd_cpu) {
    int tam_pagina = valores_memoria.tam_pagina;
    int cant_niveles = valores_memoria.cantidad_niveles;
    int entradas_por_tabla = valores_memoria.entradas_por_tabla;

    send(fd_cpu, &tam_pagina, sizeof(int), 0);
    send(fd_cpu, &cant_niveles, sizeof(int), 0);
    send(fd_cpu, &entradas_por_tabla, sizeof(int), 0);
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


void leer_instrucciones(t_proceso proceso) {
    FILE* pseudocodigo = abrir_archivo(proceso.nombre_archivo);
    proceso.instrucciones = list_create();
    procesar_archivo(proceso.nombre_archivo, proceso.instrucciones);    
}



t_proceso* inicializar_proceso(int pid. int tamanio, const char* nombre_archivo) {
    if (validar_tamanio == false) {
        //TODO: agregar error y break acá
    }
    t_proceso* proceso;
    proceso.pid             = pid;
    proceso.tamanio         = tamanio; //hacer que la función chequee tamanio, maybe con bitarray_get_max_bit (t_bitarray *)
    proceso.nombre_archivo   = nombre_archivo;
    proceso.instrucciones   = leer_instrucciones(proceso);

    asignar_memoria(proceso);

    log_info(logger, “## PID: <%d> - Proceso Creado - Tamaño: <%d>”, pid, tamanio);
}

void asignar_memoria (t_proceso* proceso, t_bitarray* marcos, tabla_paginas* tabla) {
    int frames_necesarios = (proceso.tamanio + valores_memoria.tam_pagina - 1) / valores_memoria.tam_pagina
    for (int i = 0; i < frames_necesarios; i++) {
        for (int j = 0; j < total_frames; j++) {
            if (bitarray_test_bit(marcos, j) == 0) {
                asignar_marco(proceso, tabla, j);
                bitarray_set_bit(marcos, j);
                //TODO: función que asigna marcos a páginas de la tabla, y agrega las métricas de cada acceso de tabla.
                // Con qué criterio voy llenando las tablas de páginas y cómo las mantengo a mano? las anoto con mi proceso?
            }
        }
    }
}   

void asignar_marco(t_proceso* proceso, tabla_paginas* tabla, int marco) {
    for (int i = 0; i < valores_memoria.entradas_por_tabla; i++) {
        
        if (tabla.nivel != valores_memoria.cantidad_niveles) {
            asignar_marco(proceso, tabla.entrada[i], marco);
        }        
        
        if (tabla.nivel == valores_memoria.cantidad_niveles && tabla.entrada[i].marco == NULL){
            tabla.entrada[i].marco  = marco;
            tabla.entrada[i].pid    = proceso.pid;
            list_add(proceso.marcos_ocupados, marco);    
            memoria_disponible -= valores_memoria.tam_pagina;
            break;
        }
    }
    //TODO: implementar error ante que no tenga marcos para asignar?
}


//TODO: esta función está acá hasta que sepa cómo medir la cantidad de memoria libre restante de forma efectiva.
bool validar_tamanio(int tamanio) {
    return (memoria_disponible >= tamanio);
}


TODO: todas estas funciones
void suspender_proceso(t_proceso proceso) {
    escribir_swap(valores_memoria.path_swapfile, );
    liberar_memoria(proceso);
}

void liberar_memoria(t_proceso* proceso, tabla_paginas* tabla){
    for(int i = 0; i < valores_memoria.cantidad_niveles; i++){
        for(int j = 0; j < valores_memoria.entradas_tabla: j++){
            
            if( tabla.entrada[j].nivel  == valores_memoria.cantidad_niveles && 
                tabla.entrada[j].pid    == proceso.pid) {
                tabla.entrada[j].marco  = NULL;
                tabla.entrada[j].pid    = NULL;
                memoria_disponible += valores_memoria.tam_pagina;
            }
            liberar_memoria(proceso, tabla.entrada[j]);

        }
    }
    
}

int escribir_swap(t_proceso* proceso) {
    while (!list_is_empty(proceso.marcos_ocupados)){
        int marco_a_desocupar = list_remove(proceso.marcos_ocupados, 0);
        int puntero = memoria_usuario + marco_a_desocupar * valores_memoria.tam_pagina
        escribir_marco_swap(valores_memoria.path_swapfile, )
    }

}

int escribir_marco_swap(const char path_swapfile, const void *puntero_memoria, size_ tamanio_escritura) {
    FILE *fp = fopen(path_swapfile, "wb");  // Abrir en modo escritura binaria
    if (!fp) {
        perror("Error abriendo el archivo de swap");
        return -1;
    }

    size_t escritos = fwrite(puntero_memoria, 1, tamanio_escritura, fp);
    if (escritos ! tamanio_escritura) {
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


/*

void des_suspender_proceso(t_proceso proceso) {
}

void finalizar_proceso(t_proceso proceso) {

    log_info(logger, “## PID: <%d> - Proceso Destruido - Métricas - 
    Acc.T.Pag: <%d>; Inst.Sol.: <%d>; SWAP: <%d>; Mem.Prin.: <%d>;
    Lec.Mem.: <%d>; Esc.Mem.: <%d>”, proceso.pid, proceso.metricas.accesos_a_tabla,
    proceso.metricas.instrucciones_solicitadas, proceso.metricas.bajadas_a_swap,
    proceso.metricas.subidas_a_memoria, proceso.metricas.lecturas_de_memoria,
    proceso.metricas.escrituras_de_memoria);
}
*/
int acceso_tabla_paginas(t_proceso* proceso, tabla_paginas* tabla, int[valores_memoria.cantidad_niveles + 1]* direccion_logica) {
    for (int i = 0; i < valores_memoria.entradas_por_tabla; i++) {
        if (tabla.entrada[i] == direccion_logica[tabla.nivel]){

                proceso.metricas.accesos_a_tabla ++;
                //TODO: incorporar retardo de acceso.
                
                if (tabla.nivel == valores_memoria.cantidad_niveles) {
                    return tabla.entrada[i].marco;
                }

                return acceso_tabla_paginas(proceso, tabla.entrada[i], direccion_logica);
                
            }
    }
}

char* lectura_memoria(t_proceso* proceso, int direccion_fisica) {
    proceso.metricas.lecturas_a_memoria++;
    //implementar lectura
    // return lectura;
}

char* escritura_memoria(t_proceso* proceso, int direccion_fisica, char* escritura) {
    proceso.metricas.escrituras_a_memoria++;
    //implementar escritura
    return "OK";
}
/*
void leer_pagina_completa() {
}

void actualizar_pagina_completa() {
}

void memory_dump() {
}

void manejar_swap() {
}
*/