#ifndef INDICADORES_H
#define INDICADORES_H

#include "parametros_suelo.h"
#include "balance_hidrico.h"

typedef struct {
    double consumo_total_riego;  // I_total (mm)
    double drenaje_total;        // D_total = suma de D_t (mm)
    int dias_deficit_hidrico;    // N_deficit: días con H_(t+1) < PMP
    int dias_alerta_umbral;      // N_alerta: días con H_(t+1) <= CC - RAW
} ResumenIndicadores;

// Retorna 1 si humedad_final <= CC - RAW (alerta de estrés), 0 en caso contrario
int verificar_alerta_humedad(double humedad_final, const ParametrosSuelo *suelo);

ResumenIndicadores calcular_indicadores(const EstadoDia *historial,
                                        int total_dias,
                                        const ParametrosSuelo *suelo);

#endif 