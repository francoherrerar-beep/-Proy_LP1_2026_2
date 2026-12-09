#ifndef CONTROL_RIEGO_H
#define CONTROL_RIEGO_H

#include "parametros_suelo.h"

typedef enum {
    ESTRATEGIA_FIJA,
    ESTRATEGIA_UMBRAL
} TipoEstrategia;

typedef struct {
    TipoEstrategia estrategia;
    int intervalo_dias;   // estrategia fija: cada cuántos días se riega
    double dosis_fija;    // I_fijo (mm)
    double dosis_umbral;  // I_umbral (mm); el umbral CC - RAW viene del suelo
} ConfiguracionRiego;

// Valida intervalo_dias > 0 y dosis >= 0. Retorna 1 si es válida, 0 si no.
int validar_configuracion_riego(const ConfiguracionRiego *config);

// humedad_actual = H_t (inicio del día)
double calcular_riego_diario(const ConfiguracionRiego *config,
                             const ParametrosSuelo *suelo,
                             double humedad_actual,
                             int dia);

#endif // CONTROL_RIEGO_H