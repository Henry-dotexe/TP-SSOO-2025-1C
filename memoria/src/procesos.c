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
    asignar_memoria(proceso);
    
    list_add_sorted(lista_procesos, proceso, (void*)comparar_pids); // Agregar el proceso a la lista de procesos ordenada por PID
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

void asignar_memoria (t_proceso* proceso) {
    int marcos_necesarios = (proceso->tamanio + valores_memoria.tam_pagina - 1) / valores_memoria.tam_pagina;
    for (int i = 0; i < marcos_necesarios; i++) {
        for (int j = 0; j < valores_memoria.tam_memoria / valores_memoria.tam_pagina; j++) {
            if (bitarray_test_bit(bitmap_marcos, j) == 0) {
                asignar_marco(proceso, tabla_paginacion, j);
                bitarray_set_bit(bitmap_marcos, j);
                
            }
        }
    }
}   

void asignar_marco(t_proceso* proceso, t_list* tabla, int marco) {
    for (int i = 0; i < valores_memoria.entradas_por_tabla; i++) {
        t_entrada* tabla_a_evaluar = list_get(tabla, i);
        if (tabla_a_evaluar->nivel == valores_memoria.cantidad_niveles && tabla_a_evaluar->marco == -1) {

            tabla_a_evaluar->marco = marco;
            list_add(proceso->marcos_ocupados, (void*)(intptr_t)marco);    
            cambiar_memoria_disponible(-1);
            break;
            
        }
        else if (tabla_a_evaluar->nivel < valores_memoria.cantidad_niveles) {
            asignar_marco(proceso, (t_list*)tabla_a_evaluar->entrada_siguiente, marco);
        }
    }
    
    //TODO: implementar error ante que no tenga marcos para asignar?

}

void liberar_memoria(t_proceso* proceso, t_list* tabla){
    while (!list_is_empty(proceso->marcos_ocupados)) {

    
        for(int i = 0; i < valores_memoria.entradas_por_tabla; i++)
            {

            t_entrada* tabla_a_evaluar = list_get(tabla, i);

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
                        bitarray_clean_bit(bitmap_marcos, tabla_a_evaluar->marco);
                        tabla_a_evaluar->marco = -1; // Desasignar el marco
                        cambiar_memoria_disponible(1);
                    }
                }
                else if (tabla_a_evaluar->nivel < valores_memoria.cantidad_niveles) {
                    liberar_memoria(proceso, (t_list*)tabla_a_evaluar->entrada_siguiente);
                }   //  si no es la última tabla, sigo buscando en las tablas de páginas

            }
    }
}

int acceso_tabla_paginas(t_proceso* proceso, t_list* tabla, int* direccion_logica) {
    for (int i = 0; i < valores_memoria.entradas_por_tabla; i++) {

        t_entrada* tabla_a_evaluar = list_get(tabla, i);

        if (i == direccion_logica[tabla_a_evaluar->nivel - 1]){

            proceso->metricas.accesos_a_tabla ++;
            //TODO: incorporar retardo de acceso.

            if (tabla_a_evaluar->nivel == valores_memoria.cantidad_niveles) {
                return tabla_a_evaluar->marco;
            }

            return acceso_tabla_paginas(proceso, (t_list*)tabla_a_evaluar->entrada_siguiente, direccion_logica);

        }
    }
}

char* lectura_memoria(t_proceso* proceso, void* direccion_fisica, int tamanio) { // una función que llama a leer_pagina_completa debe luego hacer free y apuntar pagina a null.
    void* pagina = malloc(tamanio);
    if (!pagina) return NULL; // Si falla la memoria, retorna NULL
    memcpy(pagina, direccion_fisica, tamanio);
    log_info(logger, "## PID: <%d> - <Lectura> - Dir. Física: <%d> - Tamaño: <%d>", 
             proceso->pid, (int)(intptr_t)direccion_fisica, tamanio);
    proceso->metricas.lecturas_de_memoria++;
    return pagina;
}

char* escritura_memoria(t_proceso* proceso, void* direccion_fisica, void* pagina_actualizada, int tamanio) {
    if (direccion_fisica == NULL || pagina_actualizada == NULL) {
        perror("Error: dirección física o página actualizada es NULL");
        return NULL;
    }
    memcpy(direccion_fisica, pagina_actualizada, tamanio);
    free(pagina_actualizada); // Liberar la memoria de la página actualizada
    pagina_actualizada = NULL; // Asegurarse de que el puntero no apunte a memoria liberada
    log_info(logger, "## PID: <%d> - <Escritura> - Dir. Física: <%d> - Tamaño: <%d>", 
             proceso->pid, (int)(intptr_t)direccion_fisica, tamanio);
    proceso->metricas.escrituras_de_memoria++;
    return "OK";
}

char* leer_pagina_completa(t_proceso* proceso, void* direccion_fisica) {
   lectura_memoria(proceso, direccion_fisica, valores_memoria.tam_pagina);
}

char* actualizar_pagina_completa(t_proceso* proceso, void* direccion_fisica, void* pagina_actualizada) {
   escritura_memoria(proceso, direccion_fisica, pagina_actualizada, valores_memoria.tam_pagina);
}

void finalizar_proceso(t_proceso* proceso) {

    liberar_memoria(proceso, tabla_paginacion);

    list_destroy_and_destroy_elements(proceso->instrucciones, free);
    list_destroy_and_destroy_elements(proceso->marcos_ocupados, free);
    
    log_info(logger, "## PID: <%d> - Proceso Destruido - Métricas - \
    Acc.T.Pag: <%d>; Inst.Sol.: <%d>; SWAP: <%d>; Mem.Prin.: <%d>; \
    Lec.Mem.: <%d>; Esc.Mem.: <%d>", proceso->pid, proceso->metricas.accesos_a_tabla, \
    proceso->metricas.instrucciones_solicitadas, proceso->metricas.bajadas_a_swap, \
    proceso->metricas.subidas_a_memoria, proceso->metricas.lecturas_de_memoria, \
    proceso->metricas.escrituras_de_memoria);

    free((void*)proceso); //se deberían borrar/liberar las métricas primero?

}

// AUXILIARES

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

bool comparar_pids(const void* a, const void* b) {
    t_proceso* proceso_a = (t_proceso*)a;
    t_proceso* proceso_b = (t_proceso*)b;
    return proceso_a->pid < proceso_b->pid; // Ordenar por PID ascendente
}


//TODO: FUNCIONES A DESARROLLAR

int escribir_swap(t_proceso* proceso) {
    while (!list_is_empty(proceso->marcos_ocupados)){
        int marco_a_desocupar = (int)(intptr_t)list_remove(proceso->marcos_ocupados, 0);
        const char* base_char = (const char*)memoria_usuario;
        const char* puntero = base_char + marco_a_desocupar * valores_memoria.tam_pagina;
        escribir_marco_swap((const void*)puntero);
    }

}

int escribir_marco_swap(const void *puntero_memoria) {
    FILE *fp = fopen(valores_memoria.path_swapfile, "wb");  // Abrir en modo escritura binaria
    if (!fp) {
        perror("Error abriendo el archivo de swap");
        return -1;
    }

    size_t escritos = fwrite(puntero_memoria, 1, valores_memoria.tam_pagina, fp);
    if (escritos != valores_memoria.tam_pagina) {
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

int leer_swap(t_proceso* proceso) {}

int leer_marco_swap(const void* puntero_memoria) {}

void suspender_proceso(t_proceso* proceso) {
    escribir_swap(proceso);
    liberar_memoria(proceso, tabla_paginacion);
    proceso->metricas.bajadas_a_swap++;
}

void des_suspender_proceso(t_proceso* proceso) {}

 void memory_dump() {}

 void manejar_swap() {}
