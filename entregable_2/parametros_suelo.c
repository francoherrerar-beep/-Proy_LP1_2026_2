#include "parametros_suelo.h"

#include <math.h>
#include <stddef.h>

ParametrosSuelo inicializar_suelo(double cc, double pmp, double raw, double h_inicial) {
    ParametrosSuelo suelo;
    suelo.capacidad_campo = cc;
    suelo.punto_marchitez = pmp;
    suelo.agua_aprovechable = raw;
    suelo.humedad_inicial = h_inicial;
    return suelo;
}

int validar_parametros_suelo(const ParametrosSuelo *suelo) {
    if (suelo == NULL) {
        return 0;
    }

    double cc = suelo->capacidad_campo;
    double pmp = suelo->punto_marchitez;
    double raw = suelo->agua_aprovechable;
    double h1 = suelo->humedad_inicial;

    if (!isfinite(cc) || !isfinite(pmp) || !isfinite(raw) || !isfinite(h1)) {
        return 0;
    }

    if (pmp < 0.0 || cc <= pmp) {
        return 0;
    }

    if (raw <= 0.0 || raw > (cc - pmp)) {
        return 0;
    }

    if (h1 < 0.0 || h1 > cc) {
        return 0;
    }

    return 1;
}
