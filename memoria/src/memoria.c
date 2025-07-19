#include "../include/memoria.h"
#include "../include/conexiones.h"
#include "../include/procesos.h"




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
                        

    char*           memoria_usuario     = malloc(valores_memoria.tam_memoria);
    t_bitarray      *marcos             = inicializar_bitmap();
    tabla_paginas   *tabla_paginacion   = crear_tabla_paginacion(1);
    FILE            *swapfile           = abrir_swapfile();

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

tabla_paginas* crear_tabla_paginacion(int nivel_actual){
    int cantidad_entradas   = valores_memoria.entradas_por_tabla;
    int cantidad_niveles    = valores_memoria.cantidad_niveles;
    
    tabla_paginas* tabla = malloc(cantidad_entradas * sizeof(tabla_paginas));
    if (!tabla) return NULL;
    tabla.nivel = nivel_actual;

    if (tabla->nivel < cantidad_niveles){
        for (int i = 0; i < cantidad_entradas; i++){
            tabla[i].entrada_siguiente = (void*)crear_tabla_paginacion(nivel_actual + 1);
        }
    } 
    else {
        for (int i = 0; i < cantidad_entradas; i++){
            tabla[i].entrada_siguiente = NULL; // No hay más niveles, las entradas finales no tienen siguiente
            tabla[i].marco = -1; // Inicialmente sin marco asignado;
        } 
    }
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
// Falta inicializar el swapfile

FILE *abrir_swapfile() {
    FILE *swapfile = fopen(valores_memoria.path_swapfile, "r+b");
    if (swapfile == NULL) {
        perror("Error al abrir el archivo de swap");
        exit(EXIT_FAILURE);
    }
    return swapfile;
}

//  FINALIZACION
    
void destruir_listas(){

    void liberar_elemento(void* elemento) {
        free(elemento);
    };
    list_destroy_and_destroy_elements(lista_cpu_activas, liberar_elemento);
}

