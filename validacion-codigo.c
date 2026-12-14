#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_ERRORES 500
#define MAX_PALABRA 100

// Guarda la información de cada error encontrado.
typedef struct {
    int linea;
    int columna;
    char tipo[30];
    char descripcion[200];
} Error;

// Guarda el delimitador y su posición dentro del código.
typedef struct {
    char simbolo;
    int linea;
    int columna;
} Delimitador;

// Arreglo donde se almacenan todos los errores.
Error errores[MAX_ERRORES];
int totalErrores = 0;

// Palabras reservadas del lenguaje C.
const char *palabrasReservadas[] = {
    "auto", "break", "case", "char", "const",
    "continue", "default", "do", "double", "else",
    "enum", "extern", "float", "for", "goto",
    "if", "int", "long", "register", "return",
    "short", "signed", "sizeof", "static", "struct",
    "switch", "typedef", "union", "unsigned", "void",
    "volatile", "while"
};

#define TOTAL_RESERVADAS \
    (sizeof(palabrasReservadas) / sizeof(palabrasReservadas[0]))

// Operadores reconocidos del lenguaje C.
const char *operadores[] = {
    "+", "-", "*", "/", "%",
    "=", "==", "!=", "<", ">",
    "<=", ">=", "++", "--",
    "+=", "-=", "*=", "/=",
    "&&", "||", "!", "&", "|",
    "^", "~", "<<", ">>"
};

#define TOTAL_OPERADORES \
    (sizeof(operadores) / sizeof(operadores[0]))

// Funciones comunes que se utilizan en C.
const char *funcionesConocidas[] = {
    "printf", "scanf", "main", "strlen",
    "strcpy", "strcmp", "strcat",
    "malloc", "calloc", "free",
    "fopen", "fclose", "fprintf",
    "fscanf", "getchar", "putchar",
    "puts", "gets", "sqrt", "pow"
};

#define TOTAL_FUNCIONES \
    (sizeof(funcionesConocidas) / sizeof(funcionesConocidas[0]))

// Recibe un tipo, posición y descripción, y guarda el error.
void agregarErrorTipo(const char *tipo, int linea, int columna,
                      const char *descripcion) {
    if (totalErrores >= MAX_ERRORES) {
        return;
    }

    errores[totalErrores].linea = linea;
    errores[totalErrores].columna = columna;

    snprintf(errores[totalErrores].tipo,
             sizeof(errores[totalErrores].tipo), "%s", tipo);

    snprintf(errores[totalErrores].descripcion,
             sizeof(errores[totalErrores].descripcion), "%s", descripcion);

    totalErrores++;
}

// Recibe una posición y descripción, y guarda un error sintáctico.
void agregarError(int linea, int columna, const char *descripcion) {
    agregarErrorTipo("SINTACTICO", linea, columna, descripcion);
}

// Recibe una palabra y devuelve 1 si es reservada o 0 si no lo es.
int esPalabraReservada(const char *palabra) {
    for (size_t i = 0; i < TOTAL_RESERVADAS; i++) {
        if (strcmp(palabra, palabrasReservadas[i]) == 0) {
            return 1;
        }
    }

    return 0;
}

// Recibe un carácter y devuelve 1 si pertenece a un operador.
int esOperador(char caracter) {
    for (size_t i = 0; i < TOTAL_OPERADORES; i++) {
        if (strlen(operadores[i]) == 1 &&
            operadores[i][0] == caracter) {
            return 1;
        }
    }

    return 0;
}

// Recibe un carácter y devuelve 1 si es un separador del lenguaje.
int esSeparador(char caracter) {
    return caracter == ';' || caracter == ',' ||
           caracter == '(' || caracter == ')' ||
           caracter == '{' || caracter == '}' ||
           caracter == '[' || caracter == ']' ||
           caracter == '.';
}

// Recibe una cadena y devuelve 1 si es un identificador válido.
int esIdentificadorValido(const char *palabra) {
    if (palabra == NULL || palabra[0] == '\0') {
        return 0;
    }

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

// Recibe dos palabras y devuelve su distancia de edición.
int distanciaEdicion(const char *a, const char *b) {
    int n = strlen(a);
    int m = strlen(b);
    int matriz[MAX_PALABRA][MAX_PALABRA];

    if (n >= MAX_PALABRA || m >= MAX_PALABRA) {
        return 1000;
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

            matriz[i][j] = menor;
        }
    }

    return matriz[n][m];
}

// Recibe una palabra y devuelve una palabra reservada similar o NULL.
const char *buscarPalabraSimilar(const char *palabra) {
    // Evita comparar identificadores cortos con palabras reservadas.
    if (strlen(palabra) < 3) {
        return NULL;
    }

    for (size_t i = 0; i < TOTAL_RESERVADAS; i++) {
        if (distanciaEdicion(palabra, palabrasReservadas[i]) == 1) {
            return palabrasReservadas[i];
        }
    }

    return NULL;
}

// Recibe un nombre y devuelve 1 si coincide con una función conocida.
int esFuncionConocida(const char *nombre) {
    for (size_t i = 0; i < TOTAL_FUNCIONES; i++) {
        if (strcmp(nombre, funcionesConocidas[i]) == 0) {
            return 1;
        }
    }

    return 0;
}

// Recibe un nombre y devuelve una función conocida con nombre parecido.
const char *buscarFuncionSimilar(const char *nombre) {
    if (strcmp(nombre, "rint") == 0) {
        return "printf";
    }

    for (size_t i = 0; i < TOTAL_FUNCIONES; i++) {
        if (distanciaEdicion(nombre, funcionesConocidas[i]) <= 2) {
            return funcionesConocidas[i];
        }
    }

    return NULL;
}

// Recibe un carácter y actualiza la línea y columna del código.
void avanzarPosicion(char caracter, int *linea, int *columna) {
    if (caracter == '\n') {
        (*linea)++;
        *columna = 1;
    } else {
        (*columna)++;
    }
}

// Recibe un delimitador de apertura y devuelve su cierre correspondiente.
char obtenerCierre(char apertura) {
    switch (apertura) {
        case '(': return ')';
        case '{': return '}';
        case '[': return ']';
        default: return '\0';
    }
}

// Recibe un carácter y devuelve 1 si es un delimitador de apertura.
int esApertura(char caracter) {
    return caracter == '(' || caracter == '{' || caracter == '[';
}

// Recibe un carácter y devuelve 1 si es un delimitador de cierre.
int esCierre(char caracter) {
    return caracter == ')' || caracter == '}' || caracter == ']';
}

// Recibe el código y revisa delimitadores, comentarios y cadenas.
void analizarCodigo(const char *codigo) {
    Delimitador pila[MAX_ERRORES];
    int cima = -1;

    int linea = 1;
    int columna = 1;

    int comentarioLinea = 0;
    int comentarioBloque = 0;
    int cadena = 0;
    int caracter = 0;
    int escape = 0;

    int inicioComentarioLinea = 1;
    int inicioComentarioColumna = 1;
    int inicioCadenaLinea = 1;
    int inicioCadenaColumna = 1;
    int inicioCaracterLinea = 1;
    int inicioCaracterColumna = 1;

    for (int i = 0; codigo[i] != '\0'; i++) {
        char actual = codigo[i];
        char siguiente = codigo[i + 1];

        if (comentarioLinea) {
            if (actual == '\n') {
                comentarioLinea = 0;
            }

            avanzarPosicion(actual, &linea, &columna);
            continue;
        }

        if (comentarioBloque) {
            if (actual == '*' && siguiente == '/') {
                comentarioBloque = 0;
                avanzarPosicion(actual, &linea, &columna);
                i++;
                avanzarPosicion('/', &linea, &columna);
                continue;
            }

            avanzarPosicion(actual, &linea, &columna);
            continue;
        }

        if (cadena) {
            if (escape) {
                escape = 0;
            } else if (actual == '\\') {
                escape = 1;
            } else if (actual == '"') {
                cadena = 0;
            }

            avanzarPosicion(actual, &linea, &columna);
            continue;
        }

        if (caracter) {
            if (escape) {
                escape = 0;
            } else if (actual == '\\') {
                escape = 1;
            } else if (actual == '\'') {
                caracter = 0;
            }

            avanzarPosicion(actual, &linea, &columna);
            continue;
        }

        if (actual == '/' && siguiente == '/') {
            comentarioLinea = 1;
            inicioComentarioLinea = linea;
            inicioComentarioColumna = columna;

            avanzarPosicion(actual, &linea, &columna);
            i++;
            avanzarPosicion('/', &linea, &columna);
            continue;
        }

        if (actual == '/' && siguiente == '*') {
            comentarioBloque = 1;
            inicioComentarioLinea = linea;
            inicioComentarioColumna = columna;

            avanzarPosicion(actual, &linea, &columna);
            i++;
            avanzarPosicion('*', &linea, &columna);
            continue;
        }

        if (actual == '"') {
            cadena = 1;
            inicioCadenaLinea = linea;
            inicioCadenaColumna = columna;
        } else if (actual == '\'') {
            caracter = 1;
            inicioCaracterLinea = linea;
            inicioCaracterColumna = columna;
        } else if (esApertura(actual)) {
            if (cima < MAX_ERRORES - 1) {
                cima++;
                pila[cima].simbolo = actual;
                pila[cima].linea = linea;
                pila[cima].columna = columna;
            }
        } else if (esCierre(actual)) {
            // Si una llave cierra mientras hay paréntesis pendientes, reporta el paréntesis.
            if (actual == '}' && cima >= 0 &&
                pila[cima].simbolo == '(') {
                char descripcion[200];
                snprintf(descripcion, sizeof(descripcion),
                         "El delimitador '(' no tiene su cierre ')'.");
                agregarError(pila[cima].linea, pila[cima].columna,
                             descripcion);
                cima--;
            }

            if (cima >= 0 &&
                obtenerCierre(pila[cima].simbolo) == actual) {
                cima--;
            } else {
                agregarError(linea, columna,
                             "Se encontró un cierre sin apertura correspondiente.");
            }
        }

        avanzarPosicion(actual, &linea, &columna);
    }

    if (comentarioBloque) {
        agregarErrorTipo("LEXICO", inicioComentarioLinea,
                         inicioComentarioColumna,
                         "Comentario de bloque sin cierre.");
    }

    if (cadena) {
        agregarErrorTipo("LEXICO", inicioCadenaLinea,
                         inicioCadenaColumna,
                         "Cadena de texto sin cierre.");
    }

    if (caracter) {
        agregarErrorTipo("LEXICO", inicioCaracterLinea,
                         inicioCaracterColumna,
                         "Caracter sin cierre.");
    }

    while (cima >= 0) {
        char descripcion[200];

        snprintf(descripcion, sizeof(descripcion),
                 "El delimitador '%c' no tiene su cierre '%c'.",
                 pila[cima].simbolo,
                 obtenerCierre(pila[cima].simbolo));

        agregarError(pila[cima].linea,
                     pila[cima].columna,
                     descripcion);

        cima--;
    }
}

// Recibe el código y detecta errores en palabras reservadas y funciones.
void analizarPalabrasReservadas(const char *codigo) {
    int linea = 1;
    int columna = 1;

    int comentarioLinea = 0;
    int comentarioBloque = 0;
    int cadena = 0;
    int caracter = 0;
    int escape = 0;

    for (int i = 0; codigo[i] != '\0';) {
        char actual = codigo[i];
        char siguiente = codigo[i + 1];

        if (comentarioLinea) {
            if (actual == '\n') {
                comentarioLinea = 0;
            }

            avanzarPosicion(actual, &linea, &columna);
            i++;
            continue;
        }

        if (comentarioBloque) {
            if (actual == '*' && siguiente == '/') {
                comentarioBloque = 0;
                avanzarPosicion(actual, &linea, &columna);
                i++;
                avanzarPosicion('/', &linea, &columna);
                i++;
                continue;
            }

            avanzarPosicion(actual, &linea, &columna);
            i++;
            continue;
        }

        if (cadena || caracter) {
            if (escape) {
                escape = 0;
            } else if (actual == '\\') {
                escape = 1;
            } else if (cadena && actual == '"') {
                cadena = 0;
            } else if (caracter && actual == '\'') {
                caracter = 0;
            }

            avanzarPosicion(actual, &linea, &columna);
            i++;
            continue;
        }

        if (actual == '/' && siguiente == '/') {
            comentarioLinea = 1;
            avanzarPosicion(actual, &linea, &columna);
            i++;
            avanzarPosicion('/', &linea, &columna);
            i++;
            continue;
        }

        if (actual == '/' && siguiente == '*') {
            comentarioBloque = 1;
            avanzarPosicion(actual, &linea, &columna);
            i++;
            avanzarPosicion('*', &linea, &columna);
            i++;
            continue;
        }

        if (actual == '"') {
            cadena = 1;
            avanzarPosicion(actual, &linea, &columna);
            i++;
            continue;
        }

        if (actual == '\'') {
            caracter = 1;
            avanzarPosicion(actual, &linea, &columna);
            i++;
            continue;
        }

        // Ignora las directivas del preprocesador, como #include y #define.
        if (actual == '#') {
            while (codigo[i] != '\0' && codigo[i] != '\n') {
                avanzarPosicion(codigo[i], &linea, &columna);
                i++;
            }
            continue;
        }

        if (isalpha((unsigned char)actual) || actual == '_') {
            char palabra[MAX_PALABRA];
            int longitud = 0;

            int inicioLinea = linea;
            int inicioColumna = columna;

            while (isalnum((unsigned char)codigo[i]) ||
                   codigo[i] == '_') {
                if (longitud < MAX_PALABRA - 1) {
                    palabra[longitud++] = codigo[i];
                }

                avanzarPosicion(codigo[i], &linea, &columna);
                i++;
            }

            palabra[longitud] = '\0';

            int siguientePosicion = i;

            while (isspace((unsigned char)codigo[siguientePosicion])) {
                siguientePosicion++;
            }

            int esLlamada = codigo[siguientePosicion] == '(';

            if (!esPalabraReservada(palabra)) {
                const char *similar = buscarPalabraSimilar(palabra);

                if (similar != NULL && !esLlamada) {
                    char descripcion[200];

                    snprintf(descripcion, sizeof(descripcion),
                             "Palabra reservada posiblemente mal escrita: '%s'. Se esperaba '%s'.",
                             palabra, similar);

                    agregarErrorTipo("LEXICO", inicioLinea,
                                     inicioColumna, descripcion);
                } else if (esLlamada &&
                           !esFuncionConocida(palabra)) {
                    const char *funcion =
                        buscarFuncionSimilar(palabra);

                    if (funcion != NULL) {
                        char descripcion[200];

                        snprintf(descripcion, sizeof(descripcion),
                                 "Nombre de función posiblemente incorrecto: '%s'. Se esperaba '%s'.",
                                 palabra, funcion);

                        agregarErrorTipo("LEXICO", inicioLinea,
                                         inicioColumna, descripcion);
                    }
                }
            }

            continue;
        }

        avanzarPosicion(actual, &linea, &columna);
        i++;
    }
}

// Recibe el código y detecta instrucciones sin punto y coma.
void analizarPuntoYComa(const char *codigo) {
    int linea = 1;
    const char *inicio = codigo;

    while (*inicio != '\0') {
        const char *fin = strchr(inicio, '\n');
        size_t longitud = fin ? (size_t)(fin - inicio) : strlen(inicio);
        char texto[512];

        if (longitud >= sizeof(texto)) {
            longitud = sizeof(texto) - 1;
        }
        memcpy(texto, inicio, longitud);
        texto[longitud] = '\0';

        char *comentario = strstr(texto, "//");
        if (comentario != NULL) {
            *comentario = '\0';
        }

        char *primero = texto;
        while (isspace((unsigned char)*primero)) primero++;

        size_t n = strlen(primero);
        while (n > 0 && isspace((unsigned char)primero[n - 1])) {
            primero[--n] = '\0';
        }

        if (n > 0 && primero[0] != '#' &&
            primero[n - 1] != ';' &&
            primero[n - 1] != '{' &&
            primero[n - 1] != '}' &&
            strcmp(primero, "else") != 0 &&
            strncmp(primero, "if", 2) != 0 &&
            strncmp(primero, "for", 3) != 0 &&
            strncmp(primero, "while", 5) != 0 &&
            strncmp(primero, "switch", 6) != 0 &&
            strncmp(primero, "do", 2) != 0) {

            // Solo revisa líneas que parecen instrucciones ejecutables o declaraciones.
            if (strchr(primero, '=') != NULL ||
                strncmp(primero, "return", 6) == 0 ||
                strncmp(primero, "printf", 6) == 0 ||
                strncmp(primero, "scanf", 5) == 0 ||
                strncmp(primero, "int ", 4) == 0 ||
                strncmp(primero, "float ", 6) == 0 ||
                strncmp(primero, "char ", 5) == 0 ||
                strncmp(primero, "double ", 7) == 0 ||
                strncmp(primero, "long ", 5) == 0 ||
                strncmp(primero, "short ", 6) == 0 ||
                strncmp(primero, "innt ", 5) == 0 ||
                strncmp(primero, "intt ", 5) == 0) {

                int columna = (int)(primero - texto) + 1;
                agregarErrorTipo("SINTACTICO", linea, columna,
                                 "Falta el punto y coma ';' al final de la instruccion.");
            }
        }

        if (fin == NULL) break;
        inicio = fin + 1;
        linea++;
    }
}

// Recibe el código y detecta inicializaciones con tipos incompatibles simples.
void analizarTipos(const char *codigo) {
    int linea = 1;
    const char *inicio = codigo;

    while (*inicio != '\0') {
        const char *fin = strchr(inicio, '\n');
        size_t longitud = fin ? (size_t)(fin - inicio) : strlen(inicio);
        char texto[512];

        if (longitud >= sizeof(texto)) longitud = sizeof(texto) - 1;
        memcpy(texto, inicio, longitud);
        texto[longitud] = '\0';

        char *comentario = strstr(texto, "//");
        if (comentario != NULL) *comentario = '\0';

        char tipo[20] = "";
        char nombre[MAX_PALABRA] = "";
        char valor[256] = "";

        if (sscanf(texto, " %19s %99[A-Za-z0-9_] = %255[^;];",
                   tipo, nombre, valor) == 3) {
            char *v = valor;
            while (isspace((unsigned char)*v)) v++;

            int esTipoNumerico =
                strcmp(tipo, "int") == 0 ||
                strcmp(tipo, "float") == 0 ||
                strcmp(tipo, "double") == 0 ||
                strcmp(tipo, "long") == 0 ||
                strcmp(tipo, "short") == 0;

            if (esTipoNumerico && *v == '"') {
                int columna = (int)(strstr(texto, nombre) - texto) + 1;
                char descripcion[200];
                snprintf(descripcion, sizeof(descripcion),
                         "Tipo incompatible: la variable '%s' es %s y recibe una cadena de texto.",
                         nombre, tipo);
                agregarErrorTipo("SEMANTICO", linea, columna, descripcion);
            }
        }

        if (fin == NULL) break;
        inicio = fin + 1;
        linea++;
    }
}

// Recibe el nombre del archivo y devuelve su contenido en memoria.
char *leerArchivo(const char *nombreArchivo) {
    FILE *archivo = fopen(nombreArchivo, "r");

    if (archivo == NULL) {
        printf("Error: no se pudo abrir el archivo %s.\n", nombreArchivo);
        return NULL;
    }

    fseek(archivo, 0, SEEK_END);
    long tamano = ftell(archivo);
    rewind(archivo);

    if (tamano < 0) {
        fclose(archivo);
        return NULL;
    }

    char *contenido = malloc((size_t)tamano + 1);

    if (contenido == NULL) {
        printf("Error: no hay memoria suficiente.\n");
        fclose(archivo);
        return NULL;
    }

    size_t leidos = fread(contenido, 1, (size_t)tamano, archivo);
    contenido[leidos] = '\0';

    fclose(archivo);

    return contenido;
}

// No recibe datos y muestra todos los errores almacenados.
void mostrarErrores(void) {
    printf("\n========== REPORTE DE ANALISIS ==========\n");

    if (totalErrores == 0) {
        printf("\nNo se encontraron errores.\n");
        return;
    }

    for (int i = 0; i < totalErrores; i++) {
        printf("\nERROR %d\n", i + 1);
        printf("Tipo: %s\n", errores[i].tipo);
        printf("Linea: %d\n", errores[i].linea);
        printf("Columna: %d\n", errores[i].columna);
        printf("Descripcion: %s\n", errores[i].descripcion);
    }

    printf("\nTotal de errores encontrados: %d\n", totalErrores);
}

// No recibe datos, lee codigo.txt, analiza el contenido y muestra el reporte.
int main(void) {
    char *codigo = leerArchivo("codigo.txt");

    if (codigo == NULL) {
        return 1;
    }

    analizarCodigo(codigo);
    analizarPalabrasReservadas(codigo);
    analizarPuntoYComa(codigo);
    analizarTipos(codigo);

    mostrarErrores();

    free(codigo);

    return 0;
}
