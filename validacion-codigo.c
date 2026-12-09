#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_ERRORES 500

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

/* Estructura para guardar los errores encontrados */
typedef struct {
    int linea;
    int columna;
    char tipo[30];
    char descripcion[200];
} Error;

/* Estructura para guardar un delimitador abierto */
typedef struct {
    char simbolo;
    int linea;
    int columna;
} Delimitador;

/* Variables globales */
Error errores[MAX_ERRORES];
int totalErrores = 0;

/* Agrega un error indicando su tipo */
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

/* Por ahora, los errores existentes se consideran sintácticos */
void agregarError(int linea, int columna,
                  const char *descripcion) {
    agregarErrorTipo(linea, columna,
                     "SINTACTICO", descripcion);
}

/* Avanza la posición de lectura */
void avanzarPosicion(char caracter, int *linea, int *columna) {
    if (caracter == '\n') {
        (*linea)++;
        *columna = 1;
    } else {
        (*columna)++;
    }
}

/* Indica qué símbolo debe cerrar cada delimitador */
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

/* Analiza el contenido del archivo */
void analizarCodigo(const char *codigo) {
    Delimitador pila[1000];
    int cima = -1;

    int linea = 1;
    int columna = 1;
    int i = 0;

    while (codigo[i] != '\0') {
        char actual = codigo[i];
        char siguiente = codigo[i + 1];

        /* Ignorar espacios, tabulaciones y saltos de línea */
        if (actual == ' ' || actual == '\t' ||
            actual == '\r' || actual == '\n') {
            avanzarPosicion(actual, &linea, &columna);
            i++;
            continue;
        }

        /* Ignorar comentarios de una línea: // */
        if (actual == '/' && siguiente == '/') {
            while (codigo[i] != '\0' && codigo[i] != '\n') {
                avanzarPosicion(codigo[i], &linea, &columna);
                i++;
            }
            continue;
        }

        /* Ignorar comentarios de bloque: /* ... */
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
                agregarError(lineaInicio, columnaInicio,
                             "Comentario de bloque sin cerrar. Se esperaba */.");
            }

            continue;
        }

        /* Analizar cadenas de texto */
        if (actual == '"') {
            int lineaInicio = linea;
            int columnaInicio = columna;
            int cerrado = 0;

            avanzarPosicion(actual, &linea, &columna);
            i++;

            while (codigo[i] != '\0') {
                if (codigo[i] == '\\') {
                    /* Ignorar el carácter escapado */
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
                agregarError(lineaInicio, columnaInicio,
                             "Cadena de texto sin cerrar. Se esperaba comilla doble.");
            }

            continue;
        }

        /* Analizar caracteres: 'a', '\n', etc. */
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
                agregarError(lineaInicio, columnaInicio,
                             "Caracter sin cerrar. Se esperaba comilla simple.");
            }

            continue;
        }

        /* Guardar delimitadores de apertura */
        if (actual == '(' || actual == '{' || actual == '[') {
            if (cima < 999) {
                cima++;
                pila[cima].simbolo = actual;
                pila[cima].linea = linea;
                pila[cima].columna = columna;
            } else {
                agregarError(linea, columna,
                             "Se excedio la capacidad de delimitadores.");
            }
        }

        /* Revisar delimitadores de cierre */
        else if (actual == ')' || actual == '}' || actual == ']') {
            if (cima == -1) {
                agregarError(linea, columna,
                             "Se encontro un cierre sin apertura correspondiente.");
            } else if (obtenerCierre(pila[cima].simbolo) != actual) {
                agregarError(linea, columna,
                             "Delimitadores cerrados en un orden incorrecto.");
            } else {
                cima--;
            }
        }

        avanzarPosicion(actual, &linea, &columna);
        i++;
    }

    /* Reportar delimitadores que quedaron abiertos */
    while (cima >= 0) {
        char mensaje[200];

        snprintf(mensaje, sizeof(mensaje),
                 "El delimitador '%c' no tiene su cierre correspondiente '%c'.",
                 pila[cima].simbolo,
                 obtenerCierre(pila[cima].simbolo));

        agregarError(pila[cima].linea,
                     pila[cima].columna,
                     mensaje);

        cima--;
    }
}

/* Abre y lee el archivo codigo.txt */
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
        printf("Error al leer el contenido completo del archivo.\n");
        free(contenido);
        fclose(archivo);
        return NULL;
    }

    contenido[leidos] = '\0';

    fclose(archivo);
    return contenido;
}

/* Muestra el reporte de errores */
void mostrarErrores(void) {
    printf("\n========== REPORTE DE ANALISIS ==========\n");

    if (totalErrores == 0) {
        printf("No se encontraron errores en esta revision.\n");
    } else {
        for (int i = 0; i < totalErrores; i++) {
            printf("\nERROR %d\n", i + 1);
            printf("Linea: %d\n", errores[i].linea);
            printf("Columna: %d\n", errores[i].columna);
            printf("Descripcion: %s\n", errores[i].descripcion);
        }
    }

    printf("\n=========================================\n");
    printf("Total de errores: %d\n", totalErrores);
}

/* Funcion principal */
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
