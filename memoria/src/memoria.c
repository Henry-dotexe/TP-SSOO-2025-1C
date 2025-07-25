#include "../include/memoria.h"
#include "../include/conexiones.h"
#include "../include/procesos.h"




int main(int argc, char* argv[]) {
    /*TODO: IMPORTANTES: 
        -implementar servidor multihilo para cpu (y para kernel?)
        -armar las interacciones con memoria (usar bitarray.h, process.h y memory.h)
        -introducir los logs necesarios
    */
    //------------------------------ INICIO ----------------------------//
    cargar_configuracion("../memoria.config");
    logger = iniciar_logger("../log_memoria.log", "Modulo MEMORIA", valores_memoria.log_level);

    //valores que me facilitan la vida si tengo declarados en algún lado y tengo que ver a donde mover:
    int cantidad_total_marcos    =  valores_memoria.tam_memoria / valores_memoria.tam_pagina;
    int cantidad_total_bloques   =  valores_memoria.tam_memoria / valores_memoria.tam_pagina;                    

    void*           memoria_usuario     = malloc(valores_memoria.tam_memoria);
    t_bitarray      *bitmap_marcos      = inicializar_bitmap(cantidad_total_marcos);
    t_list          *tabla_paginacion   = crear_tabla_paginacion(1);
    t_list          *lista_procesos     = list_create(); // Lista de procesos que se van creando y eliminando
    FILE            *swapfile           = abrir_swapfile();
    t_bitarray      *bloques_swapfile   = inicializar_bitmap(cantidad_total_bloques);

    //VARIABLES UTILES


    memoria_disponible  = valores_memoria.tam_memoria;

    lista_cpu_activas = list_create();

    //----------------------------------- CONEXIONES -----------------------------------//
    // INICIO Memoria como servidor //
    fd_memoria = iniciar_servidor(valores_memoria.puerto_escucha, logger, "MEMORIA");
    fd_kernel = esperar_cliente(fd_memoria,logger,"KERNEL");
    recibir_handshake(fd_kernel, logger);

    fd_server_cpu = iniciar_servidor(valores_memoria.puerto_escucha_cpu, logger, "MEMORIA - CPU");
    crear_hilo_escucha_cpu();
    crear_hilo_escucha_kernel();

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


t_list* crear_tabla_paginacion(int nivel_actual) {
    int cantidad_entradas   = valores_memoria.entradas_por_tabla;
    int cantidad_niveles    = valores_memoria.cantidad_niveles;

    t_list* tabla = list_create();
    for(int i = 0; i < cantidad_entradas; i++){
        t_entrada* entrada = malloc(sizeof(t_entrada));
        entrada->nivel = nivel_actual;
        entrada->marco = -1; //-1 es que no tiene marco asignado
        
        if (nivel_actual < cantidad_niveles) {
            entrada->entrada_siguiente = list_create();
            list_add(entrada->entrada_siguiente, crear_tabla_paginacion(nivel_actual +1)); // Se inicializa la lista de entradas siguientes
        } //Se crea la lista a la que apuntaria la entrada
        else {
            entrada->entrada_siguiente = NULL; // No hay más niveles, las entradas finales no tienen siguiente. 
        }
        list_add(tabla,entrada); //Se agrega la entrada a la tabla
    }
    return tabla;
}

t_bitarray *inicializar_bitmap(int cantidad_bits) {
    int espacio_total_bitmap = (cantidad_bits + 7) / 8;
    char* bitmap         =   malloc(espacio_total_bitmap);
    memset(bitmap, 0, espacio_total_bitmap); 
    return bitarray_create_with_mode(bitmap, espacio_total_bitmap, LSB_FIRST);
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

