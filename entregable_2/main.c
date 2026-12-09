#include <ctype.h>
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "balance_hidrico.h"
#include "control_riego.h"
#include "datos_climaticos.h"
#include "indicadores.h"
#include "parametros_suelo.h"
#include "reportes.h"

#define TAM_BUFFER 256

static void quitar_salto_linea(char *cadena) {
    size_t len = strlen(cadena);
    while (len > 0 && (cadena[len - 1] == '\n' || cadena[len - 1] == '\r')) {
        cadena[len - 1] = '\0';
        len--;
    }
}

static int leer_linea(const char *mensaje, char *buffer, size_t tam) {
    printf("%s", mensaje);
    if (fgets(buffer, (int)tam, stdin) == NULL) {
        return 0;
    }

    if (strchr(buffer, '\n') == NULL) {
        int ch = 0;
        while ((ch = getchar()) != '\n' && ch != EOF) {
            // Descartar caracteres sobrantes en el buffer de entrada
        }
    }

    quitar_salto_linea(buffer);
    return 1;
}

static int leer_double(const char *mensaje, double *valor) {
    char buffer[TAM_BUFFER];
    if (!leer_linea(mensaje, buffer, sizeof(buffer))) {
        return 0;
    }

    char *fin = NULL;
    errno = 0;
    double numero = strtod(buffer, &fin);

    if (fin == buffer || errno == ERANGE || !isfinite(numero)) {
        return 0;
    }

    while (*fin != '\0') {
        if (!isspace((unsigned char)*fin)) {
            return 0;
        }
        fin++;
    }

    *valor = numero;
    return 1;
}

static int leer_entero(const char *mensaje, int *valor) {
    char buffer[TAM_BUFFER];
    if (!leer_linea(mensaje, buffer, sizeof(buffer))) {
        return 0;
    }

    char *fin = NULL;
    errno = 0;
    long numero = strtol(buffer, &fin, 10);

    if (fin == buffer || errno == ERANGE) {
        return 0;
    }

    while (*fin != '\0') {
        if (!isspace((unsigned char)*fin)) {
            return 0;
        }
        fin++;
    }

    *valor = (int)numero;
    return 1;
}

static void mostrar_resumen_estrategia(const char *nombre, const ResumenIndicadores *res) {
    printf("\n--- Resumen: %s ---\n", nombre);
    printf("Consumo total de riego (I_total): %.2f mm\n", res->consumo_total_riego);
    printf("Drenaje total (D_total):          %.2f mm\n", res->drenaje_total);
    printf("Dias en alerta (H <= CC - RAW):   %d\n", res->dias_alerta_umbral);
    printf("Dias en deficit (H < PMP):        %d\n", res->dias_deficit_hidrico);
}

static void solicitar_y_exportar_csv(const char *etiqueta,
                                     const char *nombre_defecto,
                                     const EstadoDia *historial,
                                     int total_dias,
                                     const ResumenIndicadores *indicadores) {
    char prompt[TAM_BUFFER];
    char ruta_salida[TAM_BUFFER];

    snprintf(prompt, sizeof(prompt),
             "Archivo CSV de salida para %s [Enter para '%s']: ",
             etiqueta, nombre_defecto);

    if (!leer_linea(prompt, ruta_salida, sizeof(ruta_salida)) || ruta_salida[0] == '\0') {
        strncpy(ruta_salida, nombre_defecto, sizeof(ruta_salida) - 1);
        ruta_salida[sizeof(ruta_salida) - 1] = '\0';
    }

    if (exportar_resultados_csv(ruta_salida, historial, total_dias, indicadores) == 0) {
        printf("Resultados exportados correctamente en '%s'.\n", ruta_salida);
    } else {
        printf("Error: no se pudo exportar el archivo '%s'.\n", ruta_salida);
    }
}

int main(void) {
    char ruta_csv[TAM_BUFFER];
    RegistroClima *clima = NULL;
    int total_dias = 0;

    printf("==========================================================\n");
    printf("   PROYECTO 08: SIMULADOR DE RIEGO Y BALANCE HIDRICO      \n");
    printf("==========================================================\n\n");

    // 1. Lectura de datos climaticos desde CSV (RF-01)
    if (!leer_linea("Ingrese la ruta del archivo CSV climatico (ej. clima_comparacion.csv): ",
                    ruta_csv, sizeof(ruta_csv)) || ruta_csv[0] == '\0') {
        printf("Error: debe especificar una ruta de archivo CSV valida.\n");
        return 1;
    }

    if (cargar_datos_climaticos(ruta_csv, &clima, &total_dias) != 0) {
        printf("Ejecucion detenida por error al cargar los datos climaticos.\n");
        return 1;
    }
    printf("Datos climaticos cargados correctamente: %d dias.\n\n", total_dias);

    // 2. Ingreso y validacion de parametros del suelo (RF-02, RNF-06)
    double cc = 0.0;
    double pmp = 0.0;
    double raw = 0.0;
    double h1 = 0.0;

    printf("--- Parametros del suelo (en mm) ---\n");
    if (!leer_double("Capacidad de Campo (CC): ", &cc) ||
        !leer_double("Punto de Marchitez Permanente (PMP): ", &pmp) ||
        !leer_double("Agua Facilmente Aprovechable (RAW): ", &raw) ||
        !leer_double("Humedad inicial del suelo (H_1): ", &h1)) {
        printf("Error: los parametros del suelo deben ser valores numericos validos.\n");
        liberar_datos_climaticos(clima);
        return 1;
    }

    ParametrosSuelo suelo = inicializar_suelo(cc, pmp, raw, h1);
    if (!validar_parametros_suelo(&suelo)) {
        printf("Error: parametros del suelo invalidos.\n");
        printf("Verifique que: PMP >= 0, CC > PMP, 0 < RAW <= (CC - PMP) y 0 <= H_1 <= CC.\n");
        liberar_datos_climaticos(clima);
        return 1;
    }

    // 3. Seleccion y configuracion de estrategia de riego (RF-06)
    int opcion = 0;
    printf("\n--- Estrategia de riego ---\n");
    printf("1. Riego periodico fijo\n");
    printf("2. Riego por umbral de humedad (H_t <= CC - RAW)\n");
    printf("3. Comparar ambas estrategias (Fija vs. Umbral)\n");

    if (!leer_entero("Seleccione una opcion (1-3): ", &opcion) || opcion < 1 || opcion > 3) {
        printf("Error: opcion invalida. Debe elegir 1, 2 o 3.\n");
        liberar_datos_climaticos(clima);
        return 1;
    }

    ConfiguracionRiego config_fija = {ESTRATEGIA_FIJA, 1, 0.0, 0.0};
    ConfiguracionRiego config_umbral = {ESTRATEGIA_UMBRAL, 1, 0.0, 0.0};

    if (opcion == 1 || opcion == 3) {
        printf("\n--- Configuracion de riego fijo ---\n");
        if (!leer_entero("Intervalo entre riegos (dias, entero > 0): ", &config_fija.intervalo_dias) ||
            !leer_double("Dosis de riego fijo I_fijo (mm, >= 0): ", &config_fija.dosis_fija)) {
            printf("Error: ingrese valores numericos validos para el riego fijo.\n");
            liberar_datos_climaticos(clima);
            return 1;
        }
        if (!validar_configuracion_riego(&config_fija)) {
            printf("Error: configuracion de riego fijo invalida (intervalo > 0 y dosis >= 0).\n");
            liberar_datos_climaticos(clima);
            return 1;
        }
    }

    if (opcion == 2 || opcion == 3) {
        printf("\n--- Configuracion de riego por umbral ---\n");
        printf("Umbral critico calculado (CC - RAW): %.2f mm\n",
               suelo.capacidad_campo - suelo.agua_aprovechable);
        if (!leer_double("Dosis de riego por umbral I_umbral (mm, >= 0): ",
                         &config_umbral.dosis_umbral)) {
            printf("Error: ingrese un valor numerico valido para la dosis por umbral.\n");
            liberar_datos_climaticos(clima);
            return 1;
        }
        if (!validar_configuracion_riego(&config_umbral)) {
            printf("Error: configuracion de riego por umbral invalida (dosis >= 0).\n");
            liberar_datos_climaticos(clima);
            return 1;
        }
    }

    // 4. Ejecucion de la simulacion y calculo de indicadores (RF-03, RF-04, RF-05, RF-07)
    EstadoDia *hist_fijo = NULL;
    EstadoDia *hist_umbral = NULL;
    ResumenIndicadores res_fijo = {0.0, 0.0, 0, 0};
    ResumenIndicadores res_umbral = {0.0, 0.0, 0, 0};

    if (opcion == 1 || opcion == 3) {
        hist_fijo = ejecutar_simulacion_completa(clima, total_dias, &suelo, &config_fija);
        if (hist_fijo == NULL) {
            printf("Error: no se pudo completar la simulacion de riego fijo.\n");
            liberar_datos_climaticos(clima);
            return 1;
        }
        res_fijo = calcular_indicadores(hist_fijo, total_dias, &suelo);
    }

    if (opcion == 2 || opcion == 3) {
        hist_umbral = ejecutar_simulacion_completa(clima, total_dias, &suelo, &config_umbral);
        if (hist_umbral == NULL) {
            printf("Error: no se pudo completar la simulacion de riego por umbral.\n");
            free(hist_fijo);
            liberar_datos_climaticos(clima);
            return 1;
        }
        res_umbral = calcular_indicadores(hist_umbral, total_dias, &suelo);
    }

    // 5. Reportes en consola, graficas ASCII y exportacion a CSV (RF-08)
    if (opcion == 1) {
        mostrar_resumen_estrategia("Riego Periodico Fijo", &res_fijo);
        printf("\n--- Evolucion de humedad (Riego Fijo) ---\n");
        graficar_evolucion_ascii(hist_fijo, total_dias, &suelo);
        printf("\n");
        solicitar_y_exportar_csv("Riego Fijo", "resultados_fijo.csv",
                                 hist_fijo, total_dias, &res_fijo);
    } else if (opcion == 2) {
        mostrar_resumen_estrategia("Riego por Umbral", &res_umbral);
        printf("\n--- Evolucion de humedad (Riego por Umbral) ---\n");
        graficar_evolucion_ascii(hist_umbral, total_dias, &suelo);
        printf("\n");
        solicitar_y_exportar_csv("Riego por Umbral", "resultados_umbral.csv",
                                 hist_umbral, total_dias, &res_umbral);
    } else {
        printf("\n");
        mostrar_comparacion_consola(&res_fijo, &res_umbral);

        printf("\n--- Evolucion de humedad: Riego Periodico Fijo ---\n");
        graficar_evolucion_ascii(hist_fijo, total_dias, &suelo);

        printf("\n--- Evolucion de humedad: Riego por Umbral ---\n");
        graficar_evolucion_ascii(hist_umbral, total_dias, &suelo);

        printf("\n");
        solicitar_y_exportar_csv("Riego Fijo", "resultados_fijo.csv",
                                 hist_fijo, total_dias, &res_fijo);
        solicitar_y_exportar_csv("Riego por Umbral", "resultados_umbral.csv",
                                 hist_umbral, total_dias, &res_umbral);
    }

    // 6. Liberacion de memoria dinamica
    free(hist_fijo);
    free(hist_umbral);
    liberar_datos_climaticos(clima);

    printf("\nSimulacion finalizada con exito.\n");
    return 0;
}
