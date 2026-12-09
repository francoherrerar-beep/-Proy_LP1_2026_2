#include "indicadores.h"

#include <stddef.h>

int verificar_alerta_humedad(double humedad_final, const ParametrosSuelo *suelo) {
    if (suelo == NULL) {
        return 0;
    }

    double umbral_critico = suelo->capacidad_campo - suelo->agua_aprovechable;
    return (humedad_final <= umbral_critico) ? 1 : 0;
}

ResumenIndicadores calcular_indicadores(const EstadoDia *historial,
                                        int total_dias,
                                        const ParametrosSuelo *suelo) {
    ResumenIndicadores resumen = {0.0, 0.0, 0, 0};

    if (historial == NULL || suelo == NULL || total_dias <= 0) {
        return resumen;
    }

    for (int i = 0; i < total_dias; i++) {
        resumen.consumo_total_riego += historial[i].riego;
        resumen.drenaje_total += historial[i].drenaje;

        if (historial[i].humedad_final < suelo->punto_marchitez) {
            resumen.dias_deficit_hidrico++;
        }

        if (verificar_alerta_humedad(historial[i].humedad_final, suelo)) {
            resumen.dias_alerta_umbral++;
        }
    }

    return resumen;
}
