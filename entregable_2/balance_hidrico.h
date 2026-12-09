#ifndef BALANCE_HIDRICO_H
#define BALANCE_HIDRICO_H

#include "datos_climaticos.h"
#include "parametros_suelo.h"
#include "control_riego.h"

typedef struct {
    int dia;
    double humedad_inicial;       // H_t (mm)
    double precipitacion;         // P_t (mm)
    double riego;                 // I_t (mm)
    double evapotranspiracion;    // ET_t (mm)
    double drenaje;               // D_t (mm)
    double humedad_final;         // H_(t+1) (mm), acotada a [0, CC]
    int alerta_estres;            // 1 si H_(t+1) <= CC - RAW, 0 en caso contrario
} EstadoDia;

// h_actual = H_t (inicio del día); la humedad_final devuelta es H_(t+1)
EstadoDia simular_dia(int dia,
                      double h_actual,
                      RegistroClima clima,
                      const ParametrosSuelo *suelo,
                      const ConfiguracionRiego *riego);

// Parte de H_1 = suelo->humedad_inicial. Devuelve un arreglo dinámico de total_dias
EstadoDia* ejecutar_simulacion_completa(const RegistroClima *clima,
                                        int total_dias,
                                        const ParametrosSuelo *suelo,
                                        const ConfiguracionRiego *riego);

#endif 