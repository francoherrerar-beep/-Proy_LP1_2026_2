#include "reportes.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "raylib.h"

/* ------------------------------------------------------------------ */
/*  Exportación a CSV                                                   */
/* ------------------------------------------------------------------ */

/*
 * Escribe una fila por día y, al final, el resumen de indicadores como
 * líneas de comentario (prefijo '#') para no romper la lectura del CSV.
 * Retorna 0 en éxito, -1 argumentos inválidos, -2 error al abrir,
 * -3 error de escritura.
 */
int exportar_resultados_csv(const char *ruta_salida,
                            const EstadoDia *historial,
                            int total_dias,
                            const ResumenIndicadores *indicadores) {
    FILE *f = NULL;

    if (ruta_salida == NULL || historial == NULL || total_dias <= 0 || indicadores == NULL) {
        return -1;
    }

    f = fopen(ruta_salida, "w");
    if (f == NULL) {
        printf("Error al crear el archivo '%s'.\n", ruta_salida);
        return -2;
    }

    fprintf(f, "dia,humedad_inicial,precipitacion,riego,evapotranspiracion,"
               "drenaje,humedad_final,alerta_estres\n");

    for (int i = 0; i < total_dias; i++) {
        const EstadoDia *e = &historial[i];
        fprintf(f, "%d,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%d\n",
                e->dia, e->humedad_inicial, e->precipitacion, e->riego,
                e->evapotranspiracion, e->drenaje, e->humedad_final,
                e->alerta_estres);
    }

    fprintf(f, "\n# Resumen de indicadores\n");
    fprintf(f, "# consumo_total_riego_mm,%.4f\n", indicadores->consumo_total_riego);
    fprintf(f, "# drenaje_total_mm,%.4f\n", indicadores->drenaje_total);
    fprintf(f, "# dias_deficit_hidrico,%d\n", indicadores->dias_deficit_hidrico);
    fprintf(f, "# dias_alerta_umbral,%d\n", indicadores->dias_alerta_umbral);

    if (ferror(f)) {
        printf("Error al escribir en '%s'.\n", ruta_salida);
        fclose(f);
        return -3;
    }

    if (fclose(f) != 0) {
        printf("Error al cerrar '%s'.\n", ruta_salida);
        return -3;
    }

    return 0;
}

/* ------------------------------------------------------------------ */
/*  Comparación en consola                                              */
/* ------------------------------------------------------------------ */

void mostrar_comparacion_consola(const ResumenIndicadores *res_fijo,
                                 const ResumenIndicadores *res_umbral) {
    if (res_fijo == NULL || res_umbral == NULL) {
        printf("Error: indicadores nulos, no se puede mostrar la comparacion.\n");
        return;
    }

    printf("\n==============================================================\n");
    printf("      COMPARACION DE ESTRATEGIAS DE RIEGO\n");
    printf("==============================================================\n");
    printf("%-28s | %12s | %12s | %10s\n", "Indicador", "Fija", "Umbral", "Dif.(U-F)");
    printf("--------------------------------------------------------------\n");
    printf("%-28s | %12.2f | %12.2f | %+10.2f\n", "Riego total (mm)",
           res_fijo->consumo_total_riego, res_umbral->consumo_total_riego,
           res_umbral->consumo_total_riego - res_fijo->consumo_total_riego);
    printf("%-28s | %12.2f | %12.2f | %+10.2f\n", "Drenaje total (mm)",
           res_fijo->drenaje_total, res_umbral->drenaje_total,
           res_umbral->drenaje_total - res_fijo->drenaje_total);
    printf("%-28s | %12d | %12d | %+10d\n", "Dias con deficit (< PMP)",
           res_fijo->dias_deficit_hidrico, res_umbral->dias_deficit_hidrico,
           res_umbral->dias_deficit_hidrico - res_fijo->dias_deficit_hidrico);
    printf("%-28s | %12d | %12d | %+10d\n", "Dias en alerta (<= CC-RAW)",
           res_fijo->dias_alerta_umbral, res_umbral->dias_alerta_umbral,
           res_umbral->dias_alerta_umbral - res_fijo->dias_alerta_umbral);
    printf("==============================================================\n");

    if (res_fijo->consumo_total_riego > 0.0) {
        double ahorro = 100.0 * (res_fijo->consumo_total_riego - res_umbral->consumo_total_riego)
                        / res_fijo->consumo_total_riego;
        printf("Variacion de agua aplicada (umbral vs fija): %+.1f%%\n", -ahorro);
    }
    printf("\n");
}

/* ------------------------------------------------------------------ */
/*  Gráfica con raylib                                                  */
/* ------------------------------------------------------------------ */

#define VENTANA_ANCHO 1100
#define VENTANA_ALTO  720

#define MARGEN_IZQ 80
#define MARGEN_DER 30

#define P1_TOP    70   /* panel superior: humedad del suelo */
#define P1_BOTTOM 400
#define P2_TOP    450  /* panel inferior: flujos diarios   */
#define P2_BOTTOM 650

static const Color COL_FONDO   = {250, 250, 250, 255};
static const Color COL_GRID    = {225, 225, 225, 255};
static const Color COL_SEPARADOR_DIA = {238, 238, 238, 255};
static const Color COL_EJE     = {60, 60, 60, 255};
static const Color COL_HUMEDAD = {20, 90, 170, 255};
static const Color COL_CC      = {30, 140, 60, 255};
static const Color COL_UMBRAL  = {230, 140, 20, 255};
static const Color COL_PMP     = {190, 30, 30, 255};
static const Color COL_LLUVIA  = {90, 160, 230, 255};
static const Color COL_RIEGO   = {40, 170, 90, 255};
static const Color COL_DRENAJE = {235, 150, 50, 255};
static const Color COL_ET      = {150, 50, 160, 255};

/* Paso "bonito" (1, 2, 5 x 10^k) para las marcas del eje Y */
static double paso_bonito(double rango, int marcas) {
    if (rango <= 0.0) {
        return 1.0;
    }
    double bruto = rango / marcas;
    double mag = pow(10.0, floor(log10(bruto)));
    double norm = bruto / mag;
    double f = (norm < 1.5) ? 1.0 : (norm < 3.5) ? 2.0 : (norm < 7.5) ? 5.0 : 10.0;
    return f * mag;
}

static float mapear_y(double v, double vmin, double vmax, float top, float bottom) {
    if (vmax <= vmin) {
        return bottom;
    }
    return (float)(bottom - (v - vmin) / (vmax - vmin) * (bottom - top));
}

/* Ubica cada observación en el centro del intervalo que representa su día. */
static float mapear_x(int i, int n, float izq, float der) {
    if (n <= 0) {
        return (izq + der) * 0.5f;
    }
    float slot = (der - izq) / (float)n;
    return izq + slot * ((float)i + 0.5f);
}

/* Determina los decimales necesarios para distinguir las marcas del eje. */
static int decimales_para_paso(double paso) {
    for (int decimales = 0; decimales <= 6; decimales++) {
        double escala = pow(10.0, decimales);
        double valor_escalado = paso * escala;
        double tolerancia = 1e-7 * fmax(1.0, fabs(valor_escalado));

        if (fabs(valor_escalado - round(valor_escalado)) <= tolerancia) {
            return decimales;
        }
    }

    return 6;
}

static void dibujar_eje_y(double vmin, double vmax, float izq, float der,
                          float top, float bottom, const char *titulo) {
    double paso = paso_bonito(vmax - vmin, 5);
    int decimales = decimales_para_paso(paso);

    for (double v = ceil(vmin / paso) * paso; v <= vmax + 1e-9; v += paso) {
        float y = mapear_y(v, vmin, vmax, top, bottom);
        DrawLineEx((Vector2){izq, y}, (Vector2){der, y}, 1.0f, COL_GRID);
        const char *txt = TextFormat("%.*f", decimales, v);
        DrawText(txt, (int)izq - MeasureText(txt, 12) - 8, (int)y - 6, 12, COL_EJE);
    }

    DrawLineEx((Vector2){izq, top}, (Vector2){izq, bottom}, 2.0f, COL_EJE);
    DrawLineEx((Vector2){izq, bottom}, (Vector2){der, bottom}, 2.0f, COL_EJE);
    DrawText(titulo, (int)izq, (int)top - 20, 14, COL_EJE);
}

/*
 * Dibuja separadores verticales entre los grupos de barras de cada día.
 * Se trazan antes de las barras para que queden detrás de ellas.
 */
static void dibujar_separadores_dias(int n, float izq, float der,
                                    float top, float bottom) {
    if (n <= 1) {
        return;
    }

    float slot = (der - izq) / (float)n;

    for (int i = 1; i < n; i++) {
        float x = izq + slot * (float)i;
        DrawLineEx((Vector2){x, top}, (Vector2){x, bottom},
                   1.0f, COL_SEPARADOR_DIA);
    }
}

/*
 * Las marcas se colocan en el centro de cada grupo diario de barras,
 * usando la misma distribución que se utiliza para dibujar las barras.
 */
static void dibujar_eje_x(const EstadoDia *h, int n, float izq, float der, float bottom) {
    int marcas = (n < 10) ? n : 10;

    for (int k = 0; k < marcas; k++) {
        int i = (marcas == 1)
                    ? 0
                    : (int)(((long long)k * (n - 1)) / (marcas - 1));
        float x = mapear_x(i, n, izq, der);

        /* Marca centrada debajo de las tres barras correspondientes al día. */
        DrawLineEx((Vector2){x, bottom}, (Vector2){x, bottom + 7},
                   2.0f, COL_EJE);

        const char *txt = TextFormat("%d", h[i].dia);
        DrawText(txt, (int)x - MeasureText(txt, 12) / 2,
                 (int)bottom + 9, 12, COL_EJE);
    }

    DrawText("Dia", (int)der - 20, (int)bottom + 24, 14, COL_EJE);
}

static void leyenda_item(int x, int y, Color c, const char *texto) {
    DrawRectangle(x, y + 2, 14, 10, c);
    DrawText(texto, x + 20, y, 12, COL_EJE);
}

/*
 * Muestra una ventana raylib con:
 *   - Panel superior: H_(t+1) junto a CC, CC-RAW (umbral) y PMP; los dias
 *     con alerta se marcan con un punto rojo.
 *   - Panel inferior: P_t, I_t y D_t como barras y ET_t como linea.
 * Bloquea hasta que el usuario cierre la ventana o pulse ESC.
 */
void graficar_evolucion(const EstadoDia *historial,
                        int total_dias,
                        const ParametrosSuelo *suelo) {
    if (historial == NULL || total_dias <= 0 || suelo == NULL) {
        printf("Error: datos insuficientes para graficar.\n");
        return;
    }

    const double cc = suelo->capacidad_campo;
    const double pmp = suelo->punto_marchitez;
    const double umbral = suelo->capacidad_campo - suelo->agua_aprovechable;

    /* Rangos de los ejes */
    double h_min = 0.0;
    double h_max = cc;
    double f_max = 0.0;
    for (int i = 0; i < total_dias; i++) {
        const EstadoDia *e = &historial[i];
        if (e->humedad_final > h_max) h_max = e->humedad_final;
        if (e->humedad_inicial > h_max) h_max = e->humedad_inicial;
        if (e->precipitacion > f_max) f_max = e->precipitacion;
        if (e->riego > f_max) f_max = e->riego;
        if (e->drenaje > f_max) f_max = e->drenaje;
        if (e->evapotranspiracion > f_max) f_max = e->evapotranspiracion;
    }
    h_max *= 1.08;
    f_max = (f_max > 0.0) ? f_max * 1.1 : 1.0;

    const float izq = MARGEN_IZQ;
    const float der = VENTANA_ANCHO - MARGEN_DER;

    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(VENTANA_ANCHO, VENTANA_ALTO, "Balance hidrico del suelo");
    if (!IsWindowReady()) {
        printf("Error: no se pudo crear la ventana grafica.\n");
        return;
    }
    SetTargetFPS(60);

    while (!WindowShouldClose()) {
        BeginDrawing();
        ClearBackground(COL_FONDO);

        DrawText("Evolucion de la humedad del suelo y flujos diarios", MARGEN_IZQ, 15, 22, COL_EJE);

        /* ---------------- Panel 1: humedad ---------------- */
        dibujar_eje_y(h_min, h_max, izq, der, P1_TOP, P1_BOTTOM, "Humedad del suelo (mm)");

        float y_cc = mapear_y(cc, h_min, h_max, P1_TOP, P1_BOTTOM);
        float y_um = mapear_y(umbral, h_min, h_max, P1_TOP, P1_BOTTOM);
        float y_pm = mapear_y(pmp, h_min, h_max, P1_TOP, P1_BOTTOM);
        DrawLineEx((Vector2){izq, y_cc}, (Vector2){der, y_cc}, 2.0f, COL_CC);
        DrawLineEx((Vector2){izq, y_um}, (Vector2){der, y_um}, 2.0f, COL_UMBRAL);
        DrawLineEx((Vector2){izq, y_pm}, (Vector2){der, y_pm}, 2.0f, COL_PMP);

        /* Curva de humedad */
        for (int i = 0; i + 1 < total_dias; i++) {
            Vector2 a = {mapear_x(i, total_dias, izq, der),
                         mapear_y(historial[i].humedad_final, h_min, h_max, P1_TOP, P1_BOTTOM)};
            Vector2 b = {mapear_x(i + 1, total_dias, izq, der),
                         mapear_y(historial[i + 1].humedad_final, h_min, h_max, P1_TOP, P1_BOTTOM)};
            DrawLineEx(a, b, 2.5f, COL_HUMEDAD);
        }

        /* Puntos de alerta / deficit */
        float radio = (total_dias > 120) ? 2.0f : 4.0f;
        for (int i = 0; i < total_dias; i++) {
            if (historial[i].alerta_estres || historial[i].humedad_final < pmp) {
                Vector2 p = {mapear_x(i, total_dias, izq, der),
                             mapear_y(historial[i].humedad_final, h_min, h_max, P1_TOP, P1_BOTTOM)};
                DrawCircleV(p, radio, (historial[i].humedad_final < pmp) ? COL_PMP : RED);
            }
        }

        /* Leyenda panel 1 */
        int lx = (int)izq + 260;
        leyenda_item(lx, P1_TOP - 20, COL_HUMEDAD, "H(t+1)");
        leyenda_item(lx + 80, P1_TOP - 20, COL_CC, "CC");
        leyenda_item(lx + 140, P1_TOP - 20, COL_UMBRAL, "CC - RAW");
        leyenda_item(lx + 240, P1_TOP - 20, COL_PMP, "PMP");
        DrawCircle(lx + 320, P1_TOP - 14, 4.0f, RED);
        DrawText("Alerta", lx + 330, P1_TOP - 20, 12, COL_EJE);

        /* ---------------- Panel 2: flujos ---------------- */
        dibujar_eje_y(0.0, f_max, izq, der, P2_TOP, P2_BOTTOM, "Flujos diarios (mm)");

        /* Delimita visualmente el espacio que ocupa cada día. */
        dibujar_separadores_dias(total_dias, izq, der, P2_TOP, P2_BOTTOM);

        float slot = (der - izq) / (float)total_dias;
        float ancho = slot / 3.5f;
        if (ancho < 1.0f) ancho = 1.0f;

        for (int i = 0; i < total_dias; i++) {
            const EstadoDia *e = &historial[i];
            float xc = mapear_x(i, total_dias, izq, der);
            float base = P2_BOTTOM;

            float yp = mapear_y(e->precipitacion, 0.0, f_max, P2_TOP, P2_BOTTOM);
            float yr = mapear_y(e->riego, 0.0, f_max, P2_TOP, P2_BOTTOM);
            float yd = mapear_y(e->drenaje, 0.0, f_max, P2_TOP, P2_BOTTOM);

            DrawRectangleV((Vector2){xc - 1.5f * ancho, yp}, (Vector2){ancho, base - yp}, COL_LLUVIA);
            DrawRectangleV((Vector2){xc - 0.5f * ancho, yr}, (Vector2){ancho, base - yr}, COL_RIEGO);
            DrawRectangleV((Vector2){xc + 0.5f * ancho, yd}, (Vector2){ancho, base - yd}, COL_DRENAJE);
        }

        for (int i = 0; i + 1 < total_dias; i++) {
            Vector2 a = {mapear_x(i, total_dias, izq, der),
                         mapear_y(historial[i].evapotranspiracion, 0.0, f_max, P2_TOP, P2_BOTTOM)};
            Vector2 b = {mapear_x(i + 1, total_dias, izq, der),
                         mapear_y(historial[i + 1].evapotranspiracion, 0.0, f_max, P2_TOP, P2_BOTTOM)};
            DrawLineEx(a, b, 2.0f, COL_ET);
        }

        int lx2 = (int)izq + 260;
        leyenda_item(lx2, P2_TOP - 20, COL_LLUVIA, "Precipitacion");
        leyenda_item(lx2 + 120, P2_TOP - 20, COL_RIEGO, "Riego");
        leyenda_item(lx2 + 200, P2_TOP - 20, COL_DRENAJE, "Drenaje");
        leyenda_item(lx2 + 290, P2_TOP - 20, COL_ET, "ET");

        dibujar_eje_x(historial, total_dias, izq, der, P2_BOTTOM);

        DrawText("ESC o cerrar la ventana para continuar", MARGEN_IZQ, VENTANA_ALTO - 22, 12, GRAY);

        EndDrawing();
    }

    CloseWindow();
}
