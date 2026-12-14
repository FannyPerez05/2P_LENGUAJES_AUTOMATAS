
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_ERRORES 500
#define MAX_IDENTIFICADORES 1000

/* ==========================================
   ESTRUCTURAS
   ========================================== */

/* Estructura para guardar los errores */
typedef struct {
    int linea;
    int columna;
    char tipo[30];
    char descripcion[200];
} Error;

/* Estructura para guardar delimitadores */
typedef struct {
    char simbolo;
    int linea;
    int columna;
} Delimitador;

/* ==========================================
   VARIABLES GLOBALES
   ========================================== */

Error errores[MAX_ERRORES];
int totalErrores = 0;

/* Palabras reservadas del lenguaje C */
const char *palabrasReservadas[] = {
    "auto", "break", "case", "char", "const",
    "continue", "default", "do", "double", "else",
    "enum", "extern", "float", "for", "goto",
    "if", "inline", "int", "long", "register",
    "restrict", "return", "short", "signed", "sizeof",
    "static", "struct", "switch", "typedef", "union",
    "unsigned", "void", "volatile", "while",
    "_Bool", "_Complex", "_Imaginary"
};

#define TOTAL_RESERVADAS \
    (sizeof(palabrasReservadas) / sizeof(palabrasReservadas[0]))

/* Operadores del lenguaje C */
const char *operadores[] = {
    "+", "-", "*", "/", "%",
    "=", "==", "!=", "<", ">",
    "<=", ">=", "++", "--",
    "+=", "-=", "*=", "/=", "%=",
    "&&", "||", "!", "&", "|",
    "^", "~", "<<", ">>",
    "<<=", ">>=", "&=", "|=", "^=",
    "->", "?", ":"
};

#define TOTAL_OPERADORES \
    (sizeof(operadores) / sizeof(operadores[0]))

/* ==========================================
   FUNCIONES PARA GUARDAR ERRORES
   ========================================== */

/* Guarda un error con su categoría */
void agregarErrorTipo(int linea, int columna,
                      const char *tipo,
                      const char *descripcion) {

    if (totalErrores < MAX_ERRORES) {
        errores[totalErrores].linea = linea;
        errores[totalErrores].columna = columna;

        snprintf(errores[totalErrores].tipo,
                 sizeof(errores[totalErrores].tipo),
                 "%s", tipo);

        snprintf(errores[totalErrores].descripcion,
                 sizeof(errores[totalErrores].descripcion),
                 "%s", descripcion);

        totalErrores++;
    }
}

/* Conserva compatibilidad con las funciones anteriores */
void agregarError(int linea, int columna,
                  const char *descripcion) {
    agregarErrorTipo(linea, columna,
                     "SINTACTICO", descripcion);
}

/* ==========================================
   FUNCIONES DE RECONOCIMIENTO
   ========================================== */

/* Comprueba si una palabra es reservada */
int esPalabraReservada(const char *palabra) {
    for (int i = 0; i < TOTAL_RESERVADAS; i++) {
        if (strcmp(palabra, palabrasReservadas[i]) == 0) {
            return 1;
        }
    }

    return 0;
}

/* Comprueba si un símbolo es un operador */
int esOperador(const char *simbolo) {
    for (int i = 0; i < TOTAL_OPERADORES; i++) {
        if (strcmp(simbolo, operadores[i]) == 0) {
            return 1;
        }
    }

    return 0;
}

/* Comprueba si un carácter es un separador */
int esSeparador(char caracter) {
    switch (caracter) {
        case ';':
        case ',':
        case '(':
        case ')':
        case '{':
        case '}':
        case '[':
        case ']':
        case '.':
            return 1;

        default:
            return 0;
    }
}

/* Comprueba si un identificador tiene formato válido */
int esIdentificadorValido(const char *nombre) {
    if (nombre == NULL || nombre[0] == '\0') {
        return 0;
    }

    if (!isalpha((unsigned char)nombre[0]) &&
        nombre[0] != '_') {
        return 0;
    }

    for (int i = 1; nombre[i] != '\0'; i++) {
        if (!isalnum((unsigned char)nombre[i]) &&
            nombre[i] != '_') {
            return 0;
        }
    }

    return 1;
}

/* ==========================================
   FUNCIONES DE POSICION Y DELIMITADORES
   ========================================== */

/* Actualiza línea y columna */
void avanzarPosicion(char caracter,
                     int *linea, int *columna) {

    if (caracter == '\n') {
        (*linea)++;
        *columna = 1;
    } else {
        (*columna)++;
    }
}

/* Obtiene el cierre correspondiente */
char obtenerCierre(char apertura) {
    switch (apertura) {
        case '(':
            return ')';
        case '{':
            return '}';
        case '[':
            return ']';
        default:
            return '\0';
    }
}

/* ==========================================
   ANALISIS DE DELIMITADORES
   ========================================== */

void analizarCodigo(const char *codigo) {
    Delimitador pila[1000];
    int cima = -1;

    int linea = 1;
    int columna = 1;
    int i = 0;

    while (codigo[i] != '\0') {
        char actual = codigo[i];
        char siguiente = codigo[i + 1];

        /* Ignorar espacios */
        if (actual == ' ' || actual == '\t' ||
            actual == '\r' || actual == '\n') {

            avanzarPosicion(actual, &linea, &columna);
            i++;
            continue;
        }

        /* Comentario de una línea */
        if (actual == '/' && siguiente == '/') {
            while (codigo[i] != '\0' && codigo[i] != '\n') {
                avanzarPosicion(codigo[i], &linea, &columna);
                i++;
            }
            continue;
        }

        /* Comentario de varias líneas */
        if (actual == '/' && siguiente == '*') {
            int lineaInicio = linea;
            int columnaInicio = columna;
            int cerrado = 0;

            avanzarPosicion(codigo[i], &linea, &columna);
            i++;

            avanzarPosicion(codigo[i], &linea, &columna);
            i++;

            while (codigo[i] != '\0') {
                if (codigo[i] == '*' && codigo[i + 1] == '/') {
                    avanzarPosicion(codigo[i], &linea, &columna);
                    i++;

                    avanzarPosicion(codigo[i], &linea, &columna);
                    i++;

                    cerrado = 1;
                    break;
                }

                avanzarPosicion(codigo[i], &linea, &columna);
                i++;
            }

            if (!cerrado) {
                agregarErrorTipo(lineaInicio, columnaInicio,
                    "LEXICO",
                    "Comentario de bloque sin cerrar. Se esperaba */.");
            }

            continue;
        }

        /* Cadenas de texto */
        if (actual == '"') {
            int lineaInicio = linea;
            int columnaInicio = columna;
            int cerrado = 0;

            avanzarPosicion(actual, &linea, &columna);
            i++;

            while (codigo[i] != '\0') {
                if (codigo[i] == '\\') {
                    avanzarPosicion(codigo[i], &linea, &columna);
                    i++;

                    if (codigo[i] != '\0') {
                        avanzarPosicion(codigo[i], &linea, &columna);
                        i++;
                    }
                    continue;
                }

                if (codigo[i] == '"') {
                    avanzarPosicion(codigo[i], &linea, &columna);
                    i++;
                    cerrado = 1;
                    break;
                }

                if (codigo[i] == '\n') {
                    break;
                }

                avanzarPosicion(codigo[i], &linea, &columna);
                i++;
            }

            if (!cerrado) {
                agregarErrorTipo(lineaInicio, columnaInicio,
                    "LEXICO",
                    "Cadena de texto sin cerrar.");
            }

            continue;
        }

        /* Literales de caracteres */
        if (actual == '\'') {
            int lineaInicio = linea;
            int columnaInicio = columna;
            int cerrado = 0;

            avanzarPosicion(actual, &linea, &columna);
            i++;

            while (codigo[i] != '\0') {
                if (codigo[i] == '\\') {
                    avanzarPosicion(codigo[i], &linea, &columna);
                    i++;

                    if (codigo[i] != '\0') {
                        avanzarPosicion(codigo[i], &linea, &columna);
                        i++;
                    }
                    continue;
                }

                if (codigo[i] == '\'') {
                    avanzarPosicion(codigo[i], &linea, &columna);
                    i++;
                    cerrado = 1;
                    break;
                }

                if (codigo[i] == '\n') {
                    break;
                }

                avanzarPosicion(codigo[i], &linea, &columna);
                i++;
            }

            if (!cerrado) {
                agregarErrorTipo(lineaInicio, columnaInicio,
                    "LEXICO",
                    "Caracter sin cerrar. Se esperaba comilla simple.");
            }

            continue;
        }

        /* Apertura de delimitadores */
        if (actual == '(' || actual == '{' || actual == '[') {
            if (cima < 999) {
                cima++;
                pila[cima].simbolo = actual;
                pila[cima].linea = linea;
                pila[cima].columna = columna;
            } else {
                agregarErrorTipo(linea, columna, "SINTACTICO",
                    "Se excedio la capacidad de delimitadores.");
            }
        }

        /* Cierre de delimitadores */
        else if (actual == ')' || actual == '}' || actual == ']') {
            if (cima == -1) {
                agregarErrorTipo(linea, columna, "SINTACTICO",
                    "Cierre sin apertura correspondiente.");
            } else if (obtenerCierre(pila[cima].simbolo) != actual) {
                agregarErrorTipo(linea, columna, "SINTACTICO",
                    "Delimitadores cerrados en orden incorrecto.");
            } else {
                cima--;
            }
        }

        avanzarPosicion(actual, &linea, &columna);
        i++;
    }

    /* Delimitadores que quedaron abiertos */
    while (cima >= 0) {
        char mensaje[200];

        snprintf(mensaje, sizeof(mensaje),
            "El delimitador '%c' no tiene su cierre '%c'.",
            pila[cima].simbolo,
            obtenerCierre(pila[cima].simbolo));

        agregarErrorTipo(pila[cima].linea,
                         pila[cima].columna,
                         "SINTACTICO",
                         mensaje);

        cima--;
    }
}

/* ==========================================
   LECTURA DEL ARCHIVO
   ========================================== */

char *leerArchivo(const char *nombre) {
    FILE *archivo = fopen(nombre, "r");

    if (archivo == NULL) {
        printf("Error: No se pudo abrir el archivo %s\n", nombre);
        return NULL;
    }

    if (fseek(archivo, 0, SEEK_END) != 0) {
        printf("Error al leer el archivo.\n");
        fclose(archivo);
        return NULL;
    }

    long tamano = ftell(archivo);

    if (tamano < 0 || fseek(archivo, 0, SEEK_SET) != 0) {
        printf("Error al obtener el contenido del archivo.\n");
        fclose(archivo);
        return NULL;
    }

    char *contenido = malloc((size_t)tamano + 1);

    if (contenido == NULL) {
        printf("Error: No hay memoria suficiente.\n");
        fclose(archivo);
        return NULL;
    }

    size_t leidos = fread(contenido, 1, (size_t)tamano, archivo);

    if (leidos != (size_t)tamano) {
        printf("Error al leer el archivo completo.\n");
        free(contenido);
        fclose(archivo);
        return NULL;
    }

    contenido[leidos] = '\0';

    fclose(archivo);
    return contenido;
}

/* ==========================================
   REPORTE DE ERRORES
   ========================================== */

void mostrarErrores(void) {
    printf("\n========== REPORTE DE ANALISIS ==========\n");

    if (totalErrores == 0) {
        printf("No se encontraron errores en esta revision.\n");
    } else {
        for (int i = 0; i < totalErrores; i++) {
            printf("\nERROR %d\n", i + 1);
            printf("Tipo: %s\n", errores[i].tipo);
            printf("Linea: %d\n", errores[i].linea);
            printf("Columna: %d\n", errores[i].columna);
            printf("Descripcion: %s\n", errores[i].descripcion);
        }
    }

    printf("\n=========================================\n");
    printf("Total de errores: %d\n", totalErrores);
}

/* ==========================================
   FUNCION PRINCIPAL
   ========================================== */

int main(void) {
    char *codigo = leerArchivo("codigo.txt");

    if (codigo == NULL) {
        return 1;
    }

    printf("\nAnalizando archivo codigo.txt...\n");

    analizarCodigo(codigo);

    mostrarErrores();

    free(codigo);

    return 0;
}
