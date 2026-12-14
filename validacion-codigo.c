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
