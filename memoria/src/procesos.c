#include "../include/procesos.h"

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
        tabla_paginas* tabla_a_evaluar = &tabla[i];
        if (tabla_a_evaluar->nivel == valores_memoria.cantidad_niveles && tabla_a_evaluar->marco == -1) {

            tabla_a_evaluar->marco = marco;
            list_add(proceso->marcos_ocupados, (void*)(intptr_t)marco);    
            cambiar_memoria_disponible(-1);
            break;
            
        }
        else if (tabla_a_evaluar->nivel < valores_memoria.cantidad_niveles) {
            asignar_marco(proceso, (tabla_paginas*)tabla_a_evaluar->entrada_siguiente, marco);
        }
    }
    
    //TODO: implementar error ante que no tenga marcos para asignar?

}

void suspender_proceso(t_proceso* proceso, t_bitarray* bitmap) {
    escribir_swap(proceso);
    liberar_memoria(proceso, tabla, bitmap);
    proceso->metricas.bajadas_a_swap++;
}

void des_suspender_proceso(t_proceso* proceso) {
    
}

void liberar_memoria(t_proceso* proceso, tabla_paginas* tabla, t_bitarray* marcos){
    while (!list_is_empty(proceso->marcos_ocupados)) {

    
        for(int i = 0; i < valores_memoria.entradas_por_tabla; i++)
            {

            tabla_paginas* tabla_a_evaluar = &tabla[i];

                if( tabla_a_evaluar->nivel  == valores_memoria.cantidad_niveles) {
                    
                    bool es_el_marco_evaluado(void* marco_ptr) {
                        int marco = (int)(intptr_t)marco_ptr;
                        return (marco == tabla_a_evaluar->marco);
                    }
                    
                    if (list_find(proceso->marcos_ocupados, es_el_marco_evaluado) != NULL) {
                        void destruir_marco_enlazado(void* marco_enlazado) {
                            free(marco_enlazado);
                        }
                        list_remove_and_destroy_element(proceso->marcos_ocupados, tabla_a_evaluar->marco, destruir_marco_enlazado); // Eliminar el marco de la lista de marcos ocupados por el proceso
                        bitarray_clean_bit(marcos, tabla_a_evaluar->marco);
                        tabla_a_evaluar->marco = -1; // Desasignar el marco
                        cambiar_memoria_disponible(1);
                    }
                }
                else if (tabla->nivel < valores_memoria.cantidad_niveles) {
                    liberar_memoria(proceso, (tabla_paginas*)tabla_a_evaluar->entrada_siguiente, marcos);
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

        tabla_paginas* tabla_a_evaluar = &tabla[i];

        if (i == direccion_logica[tabla_a_evaluar->nivel]){

            proceso->metricas.accesos_a_tabla ++;
            //TODO: incorporar retardo de acceso.

            if (tabla_a_evaluar->nivel == valores_memoria.cantidad_niveles) {
                return tabla_a_evaluar->marco;
            }

            return acceso_tabla_paginas(proceso, tabla_a_evaluar, direccion_logica);

        }
    }
}

// AUXILIARES




// FUNCIONES A DESARROLLAR

char* lectura_memoria(t_proceso* proceso, int direccion_fisica) {
    proceso->metricas.lecturas_de_memoria++;
    char* lectura = malloc(valores_memoria.tam_pagina);
    
    //TODO: implementar lectura
    // return lectura;
}

char* escritura_memoria(t_proceso* proceso, int direccion_fisica, char* escritura) {
    proceso->metricas.escrituras_de_memoria++;
    //TODO: implementar escritura
    return "OK";
}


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
