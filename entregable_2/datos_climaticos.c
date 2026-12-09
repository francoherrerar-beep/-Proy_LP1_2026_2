#include "datos_climaticos.h"

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CAPACIDAD_INICIAL 32
#define TAM_LINEA 256

static int linea_es_vacia(const char *linea) {
    for (size_t i = 0; linea[i] != '\0'; i++) {
        if (!isspace((unsigned char)linea[i])) {
            return 0;
        }
    }
    return 1;
}

static int parsear_fila_csv(const char *linea, RegistroClima *out) {
    char copia[TAM_LINEA];
    int dia_val = 0;
    double p_val = 0.0;
    double et_val = 0.0;
    int caracteres_leidos = 0;

    strncpy(copia, linea, TAM_LINEA - 1);
    copia[TAM_LINEA - 1] = '\0';

    // Permite coma o punto y coma como separador
    for (size_t i = 0; copia[i] != '\0'; i++) {
        if (copia[i] == ';') {
            copia[i] = ',';
        }
    }

    if (sscanf(copia, " %d , %lf , %lf %n", &dia_val, &p_val, &et_val, &caracteres_leidos) != 3) {
        return 0;
    }

    if (copia[caracteres_leidos] != '\0') {
        return 0;
    }

    if (dia_val <= 0 || !isfinite(p_val) || !isfinite(et_val) || p_val < 0.0 || et_val < 0.0) {
        return 0;
    }

    out->dia = dia_val;
    out->precipitacion = p_val;
    out->evapotranspiracion = et_val;
    return 1;
}

int cargar_datos_climaticos(const char *ruta_csv, RegistroClima **registros, int *total_dias) {
    FILE *archivo = NULL;
    char linea[TAM_LINEA];
    RegistroClima *arreglo = NULL;
    size_t capacidad = CAPACIDAD_INICIAL;
    size_t cantidad = 0;
    int num_linea = 0;
    int primera_no_vacia = 1;

    if (ruta_csv == NULL || registros == NULL || total_dias == NULL) {
        return -1;
    }

    *registros = NULL;
    *total_dias = 0;

    archivo = fopen(ruta_csv, "r");
    if (archivo == NULL) {
        printf("Error al abrir el archivo '%s'.\n", ruta_csv);
        return -2;
    }

    arreglo = malloc(capacidad * sizeof(RegistroClima));
    if (arreglo == NULL) {
        printf("Error al reservar memoria.\n");
        fclose(archivo);
        return -3;
    }

    while (fgets(linea, sizeof(linea), archivo) != NULL) {
        num_linea++;

        size_t len = strlen(linea);
        if (len == TAM_LINEA - 1 && linea[len - 1] != '\n') {
            printf("Error: la linea %d excede el tamano maximo permitido.\n", num_linea);
            free(arreglo);
            fclose(archivo);
            return -4;
        }

        if (linea_es_vacia(linea)) {
            continue;
        }

        RegistroClima reg = {0};
        if (!parsear_fila_csv(linea, &reg)) {
            if (primera_no_vacia) {
                const char *p = linea;
                while (*p != '\0' && isspace((unsigned char)*p)) {
                    p++;
                }
                if (isalpha((unsigned char)*p)) {
                    primera_no_vacia = 0;
                    continue;
                }
            }

            printf("Error: datos invalidos o negativos en la linea %d.\n", num_linea);
            free(arreglo);
            fclose(archivo);
            return -5;
        }

        primera_no_vacia = 0;

        if (cantidad == capacidad) {
            size_t nueva_cap = capacidad * 2;
            RegistroClima *temp = realloc(arreglo, nueva_cap * sizeof(RegistroClima));
            if (temp == NULL) {
                printf("Error al redimensionar memoria.\n");
                free(arreglo);
                fclose(archivo);
                return -3;
            }
            arreglo = temp;
            capacidad = nueva_cap;
        }

        arreglo[cantidad] = reg;
        cantidad++;
    }

    if (ferror(archivo)) {
        printf("Ocurrio un error durante la lectura del archivo.\n");
        free(arreglo);
        fclose(archivo);
        return -6;
    }

    fclose(archivo);

    if (cantidad == 0) {
        printf("Error: el archivo CSV no contiene registros validos.\n");
        free(arreglo);
        return -7;
    }

    
    RegistroClima *ajustado = realloc(arreglo, cantidad * sizeof(RegistroClima));
    if (ajustado != NULL) {
        arreglo = ajustado;
    }

    *registros = arreglo;
    *total_dias = (int)cantidad;
    return 0;
}

void liberar_datos_climaticos(RegistroClima *registros) {
    free(registros);
}