typedef enum {
    NOOP,
    WRITE,
    READ,
    GOTO,
    IO,
    INIT_PROC,
    DUMP_MEMORY,
    EXIT,
    DESCONOCIDA
} instruccion_t;

typedef struct {
    const char* nombre;
    instruccion_t cod_op;
} OperacionMap;


OperacionMap operaciones[] = {
    {"NOOP", NOOP},
    {"WRITE", WRITE},
    {"READ", READ},
    {"GOTO", GOTO},
    {"IO", IO},
    {"INIT_PROC", INIT_PROC},
    {"DUMP_MEMORY", DUMP_MEMORY},
    {"EXIT", EXIT},
};

#define NUM_INSTRUCCIONES (sizeof(operaciones) / sizeof(operaciones[0]))

