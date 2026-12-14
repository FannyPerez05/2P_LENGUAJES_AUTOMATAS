
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_ERRORES 500
#define MAX_IDENTIFICADORES 100

/* Estructura para guardar los errores */
typedef struct {
    int linea;
    int columna;
    char tipo[30];
    char descripcion[200];
} Error;

/* Estructura para guardar los delimitadores */
typedef struct {
    char simbolo;
    int linea;
    int columna;
} Delimitador;

/* Variables globales */
Error errores[MAX_ERRORES];
int totalErrores = 0;

/* Palabras reservadas del lenguaje C */
const char *palabrasReservadas[] = {
    "auto", "break", "case", "char", "const",
    "continue", "default", "do", "double",
    "else", "enum", "extern", "float", "for",
    "goto", "if", "int", "long", "register",
    "return", "short", "signed", "sizeof",
    "static", "struct", "switch", "typedef",
    "union", "unsigned", "void", "volatile",
    "while"
};

#define TOTAL_RESERVADAS \
    (sizeof(palabrasReservadas) / sizeof(palabrasReservadas[0]))

/* Operadores */
const char *operadores[] = {
    "+", "-", "*", "/", "%",
    "=", "==", "!=", "<", ">",
    "<=", ">=", "&&", "||", "!",
    "++", "--", "+=", "-=", "*=",
    "/=", "&", "|", "^", "~",
    "<<", ">>", "<<=", ">>=", "->"
};

#define TOTAL_OPERADORES \
    (sizeof(operadores) / sizeof(operadores[0]))

/* =========================================
   FUNCION PARA GUARDAR ERRORES
   ========================================= */

void agregarErrorTipo(const char *tipo, int linea,
                      int columna, const char *descripcion) {

    if (totalErrores >= MAX_ERRORES) {
        return;
    }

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

/* Error sintactico por defecto */
void agregarError(int linea, int columna,
                  const char *descripcion) {

    agregarErrorTipo("SINTACTICO", linea,
                     columna, descripcion);
}

/* =========================================
   FUNCIONES DE RECONOCIMIENTO
   ========================================= */

/* Comprobar si es una palabra reservada */
int esPalabraReservada(const char *palabra) {

    for (int i = 0; i < TOTAL_RESERVADAS; i++) {
        if (strcmp(palabra, palabrasReservadas[i]) == 0) {
            return 1;
        }
    }

    return 0;
}

/* Comprobar si es un operador */
int esOperador(const char *texto) {

    for (int i = 0; i < TOTAL_OPERADORES; i++) {
        if (strcmp(texto, operadores[i]) == 0) {
            return 1;
        }
    }

    return 0;
}

/* Comprobar si es un separador */
int esSeparador(char caracter) {

    return caracter == '(' || caracter == ')' ||
           caracter == '{' || caracter == '}' ||
           caracter == '[' || caracter == ']' ||
           caracter == ';' || caracter == ',' ||
           caracter == '.';
}

/* Comprobar si un identificador tiene formato valido */
int esIdentificadorValido(const char *palabra) {

    if (!isalpha((unsigned char)palabra[0]) &&
        palabra[0] != '_') {
        return 0;
    }

    for (int i = 1; palabra[i] != '\0'; i++) {
        if (!isalnum((unsigned char)palabra[i]) &&
            palabra[i] != '_') {
            return 0;
        }
    }

    return 1;
}

/* =========================================
   COMPARACION DE PALABRAS
   Distancia de edicion con transposiciones
   ========================================= */

int distanciaEdicion(const char *a, const char *b) {

    int n = strlen(a);
    int m = strlen(b);
    int matriz[100][100];

    if (n >= 100 || m >= 100) {
        return 100;
    }

    for (int i = 0; i <= n; i++) {
        matriz[i][0] = i;
    }

    for (int j = 0; j <= m; j++) {
        matriz[0][j] = j;
    }

    for (int i = 1; i <= n; i++) {
        for (int j = 1; j <= m; j++) {

            int costo = (a[i - 1] == b[j - 1]) ? 0 : 1;

            int eliminar = matriz[i - 1][j] + 1;
            int insertar = matriz[i][j - 1] + 1;
            int sustituir = matriz[i - 1][j - 1] + costo;

            int menor = eliminar;

            if (insertar < menor) menor = insertar;
            if (sustituir < menor) menor = sustituir;

            /* Detectar letras intercambiadas */
            if (i > 1 && j > 1 &&
                a[i - 1] == b[j - 2] &&
                a[i - 2] == b[j - 1]) {

                int intercambio = matriz[i - 2][j - 2] + 1;

                if (intercambio < menor) {
                    menor = intercambio;
                }
            }

            matriz[i][j] = menor;
        }
    }

    return matriz[n][m];
}

/* =========================================
   BUSCAR PALABRAS RESERVADAS MAL ESCRITAS
   ========================================= */

void buscarPalabraSimilar(const char *palabra,
                          int linea, int columna) {

    int menorDistancia = 100;
    const char *sugerencia = NULL;

    for (int i = 0; i < TOTAL_RESERVADAS; i++) {

        int distancia =
            distanciaEdicion(palabra, palabrasReservadas[i]);

        if (distancia < menorDistancia) {
            menorDistancia = distancia;
            sugerencia = palabrasReservadas[i];
        }
    }

    /* Solo aceptar una diferencia de una edicion */
    if (menorDistancia == 1 && sugerencia != NULL) {

        char descripcion[200];

        snprintf(descripcion, sizeof(descripcion),
                 "La palabra '%s' posiblemente esta mal escrita. "
                 "Quisiste decir '%s'?",
                 palabra, sugerencia);

        agregarErrorTipo("PALABRA_RESERVADA",
                         linea, columna, descripcion);
    }
}

/* =========================================
   ACTUALIZAR POSICION DEL CODIGO
   ========================================= */

void avanzarPosicion(char caracter,
                     int *linea, int *columna) {

    if (caracter == '\n') {
        (*linea)++;
        *columna = 1;
    } else {
        (*columna)++;
    }
}

/* Obtener el cierre correspondiente */
char obtenerCierre(char apertura) {

    switch (apertura) {
        case '(': return ')';
        case '{': return '}';
        case '[': return ']';
        default: return '\0';
    }
}

/* =========================================
   ANALISIS DE DELIMITADORES
   ========================================= */

void analizarCodigo(const char *codigo) {

    Delimitador pila[1000];
    int tope = -1;

    int linea = 1;
    int columna = 1;
    int i = 0;

    while (codigo[i] != '\0') {

        /* Ignorar comentarios de una linea */
        if (codigo[i] == '/' && codigo[i + 1] == '/') {

            while (codigo[i] != '\n' && codigo[i] != '\0') {
                avanzarPosicion(codigo[i], &linea, &columna);
                i++;
            }

            continue;
        }

        /* Ignorar comentarios de varias lineas */
        if (codigo[i] == '/' && codigo[i + 1] == '*') {

            avanzarPosicion(codigo[i], &linea, &columna);
            i++;

            avanzarPosicion(codigo[i], &linea, &columna);
            i++;

            int cerrado = 0;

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
                agregarErrorTipo("LEXICO", linea, columna,
                                 "Comentario de bloque sin cerrar.");
            }

            continue;
        }

        /* Ignorar cadenas y caracteres */
        if (codigo[i] == '"' || codigo[i] == '\'') {

            char comilla = codigo[i];

            avanzarPosicion(codigo[i], &linea, &columna);
            i++;

            int cerrado = 0;

            while (codigo[i] != '\0') {

                if (codigo[i] == '\\' && codigo[i + 1] != '\0') {

                    avanzarPosicion(codigo[i], &linea, &columna);
                    i++;

                    avanzarPosicion(codigo[i], &linea, &columna);
                    i++;

                    continue;
                }

                if (codigo[i] == comilla) {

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
                agregarErrorTipo("LEXICO", linea, columna,
                                 "Cadena o caracter sin cerrar.");
            }

            continue;
        }

        /* Detectar delimitadores de apertura */
        if (codigo[i] == '(' ||
            codigo[i] == '{' ||
            codigo[i] == '[') {

            if (tope < 999) {
                tope++;

                pila[tope].simbolo = codigo[i];
                pila[tope].linea = linea;
                pila[tope].columna = columna;
            }

            avanzarPosicion(codigo[i], &linea, &columna);
            i++;
            continue;
        }

        /* Detectar delimitadores de cierre */
        if (codigo[i] == ')' ||
            codigo[i] == '}' ||
            codigo[i] == ']') {

            if (tope == -1) {

                agregarError(linea, columna,
                             "Delimitador de cierre sin apertura.");

            } else if (obtenerCierre(pila[tope].simbolo)
                       != codigo[i]) {

                agregarError(linea, columna,
                             "Delimitadores cerrados en orden incorrecto.");

            } else {
                tope--;
            }

            avanzarPosicion(codigo[i], &linea, &columna);
            i++;
            continue;
        }

        avanzarPosicion(codigo[i], &linea, &columna);
        i++;
    }

    /* Revisar delimitadores que quedaron abiertos */
    while (tope >= 0) {

        char descripcion[200];

        snprintf(descripcion, sizeof(descripcion),
                 "El delimitador '%c' no tiene su cierre '%c'.",
                 pila[tope].simbolo,
                 obtenerCierre(pila[tope].simbolo));

        agregarError(linea, pila[tope].columna, descripcion);

        tope--;
    }
}

/* =========================================
   ANALISIS DE PALABRAS RESERVADAS
   ========================================= */

void analizarPalabrasReservadas(const char *codigo) {

    int linea = 1;
    int columna = 1;
    int i = 0;

    while (codigo[i] != '\0') {

        /* Ignorar comentarios de una linea */
        if (codigo[i] == '/' && codigo[i + 1] == '/') {

            while (codigo[i] != '\n' && codigo[i] != '\0') {
                avanzarPosicion(codigo[i], &linea, &columna);
                i++;
            }

            continue;
        }

        /* Ignorar comentarios de varias lineas */
        if (codigo[i] == '/' && codigo[i + 1] == '*') {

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

                    break;
                }

                avanzarPosicion(codigo[i], &linea, &columna);
                i++;
            }

            continue;
        }

        /* Ignorar cadenas de texto y caracteres */
        if (codigo[i] == '"' || codigo[i] == '\'') {

            char comilla = codigo[i];

            avanzarPosicion(codigo[i], &linea, &columna);
            i++;

            while (codigo[i] != '\0') {

                if (codigo[i] == '\\' && codigo[i + 1] != '\0') {

                    avanzarPosicion(codigo[i], &linea, &columna);
                    i++;

                    avanzarPosicion(codigo[i], &linea, &columna);
                    i++;

                    continue;
                }

                if (codigo[i] == comilla) {

                    avanzarPosicion(codigo[i], &linea, &columna);
                    i++;

                    break;
                }

                if (codigo[i] == '\n') {
                    break;
                }

                avanzarPosicion(codigo[i], &linea, &columna);
                i++;
            }

            continue;
        }

        /* Reconocer identificadores y palabras reservadas */
        if (isalpha((unsigned char)codigo[i]) || codigo[i] == '_') {

            char palabra[100];
            int inicioColumna = columna;
            int j = 0;

            while (isalnum((unsigned char)codigo[i]) ||
                   codigo[i] == '_') {

                if (j < 99) {
                    palabra[j++] = codigo[i];
                }

                avanzarPosicion(codigo[i], &linea, &columna);
                i++;
            }

            palabra[j] = '\0';

            if (esIdentificadorValido(palabra) &&
                !esPalabraReservada(palabra)) {

                buscarPalabraSimilar(palabra,
                                     linea, inicioColumna);
            }

            continue;
        }

        /* Reconocer operadores */
        if (strchr("+-*/%=!<>&|^~", codigo[i]) != NULL) {

            char operador[4] = "";
            int longitud = 0;

            for (int k = 3; k >= 1; k--) {

                char posible[4] = "";
                strncpy(posible, codigo + i, k);
                posible[k] = '\0';

                if (esOperador(posible)) {
                    strcpy(operador, posible);
                    longitud = k;
                    break;
                }
            }

            if (longitud > 0) {
                for (int k = 0; k < longitud; k++) {
                    avanzarPosicion(codigo[i], &linea, &columna);
                    i++;
                }
                continue;
            }
        }

        /* Reconocer separadores */
        if (esSeparador(codigo[i])) {
            avanzarPosicion(codigo[i], &linea, &columna);
            i++;
            continue;
        }

        avanzarPosicion(codigo[i], &linea, &columna);
        i++;
    }
}

/* =========================================
   LEER ARCHIVO
   ========================================= */

char *leerArchivo(const char *nombre) {

    FILE *archivo = fopen(nombre, "r");

    if (archivo == NULL) {
        printf("No se pudo abrir el archivo %s\n", nombre);
        return NULL;
    }

    fseek(archivo, 0, SEEK_END);
    long tamanio = ftell(archivo);
    rewind(archivo);

    if (tamanio < 0) {
        fclose(archivo);
        return NULL;
    }

    char *contenido = malloc((size_t)tamanio + 1);

    if (contenido == NULL) {
        fclose(archivo);
        return NULL;
    }

    size_t leidos = fread(contenido, 1, (size_t)tamanio, archivo);
    contenido[leidos] = '\0';

    fclose(archivo);

    return contenido;
}

/* =========================================
   MOSTRAR REPORTE
   ========================================= */

void mostrarErrores(void) {

    printf("\n========== REPORTE DE ANALISIS ==========\n\n");

    if (totalErrores == 0) {
        printf("No se encontraron errores.\n");
        return;
    }

    for (int i = 0; i < totalErrores; i++) {

        printf("ERROR %d\n", i + 1);
        printf("Tipo: %s\n", errores[i].tipo);
        printf("Linea: %d\n", errores[i].linea);
        printf("Columna: %d\n", errores[i].columna);
        printf("Descripcion: %s\n\n",
               errores[i].descripcion);
    }

    printf("Total de errores encontrados: %d\n", totalErrores);
}

/* =========================================
   FUNCION PRINCIPAL
   ========================================= */

int main(void) {

    char *codigo = leerArchivo("codigo.txt");

    if (codigo == NULL) {
        return 1;
    }

    analizarCodigo(codigo);
    analizarPalabrasReservadas(codigo);

    mostrarErrores();

    free(codigo);

    return 0;
}
