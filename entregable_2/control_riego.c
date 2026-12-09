
#include "control_riego.h"
#include <stdio.h>

int validar_configuracion_riego(const ConfiguracionRiego *config) {

    if (config == NULL) {
        return 0;
    }

    if (config->estrategia == ESTRATEGIA_FIJA) {

        if (config->intervalo_dias <= 0 ||
            config->dosis_fija < 0.0) {
            return 0;
        }

    }
    else if (config->estrategia == ESTRATEGIA_UMBRAL) {

        if (config->dosis_umbral < 0.0) {
            return 0;
        }

    }
    else {
        return 0;
    }

    return 1;
}


double calcular_riego_diario(const ConfiguracionRiego *config,
                             const ParametrosSuelo *suelo,
                             double humedad_actual,
                             int dia) {

    if (config == NULL || suelo == NULL) {
        return 0.0;
    }

    if (config->estrategia == ESTRATEGIA_FIJA) {

        if (config->intervalo_dias <= 0) {
            return 0.0;
        }

        if (dia % config->intervalo_dias == 0) {
            return config->dosis_fija;
        }

        return 0.0;
    }

    if (config->estrategia == ESTRATEGIA_UMBRAL) {

        double umbral = suelo->capacidad_campo
                        - suelo->agua_aprovechable;

        if (humedad_actual <= umbral) {
            return config->dosis_umbral;
        }

        return 0.0;
    }

    return 0.0;
}
