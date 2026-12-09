
#include "balance_hidrico.h"

#include <stdio.h>
#include <stdlib.h>


EstadoDia simular_dia(int dia,
                      double h_actual,
                      RegistroClima clima,
                      const ParametrosSuelo *suelo,
                      const ConfiguracionRiego *riego) {

    EstadoDia estado = {0};

    if (suelo == NULL || riego == NULL) {
        return estado;
    }

    // Registrar los datos iniciales
    estado.dia = dia;
    estado.humedad_inicial = h_actual;
    estado.precipitacion = clima.precipitacion;
    estado.evapotranspiracion = clima.evapotranspiracion;

    // Calcular el riego del dia
    estado.riego = calcular_riego_diario(
        riego,
        suelo,
        h_actual,
        dia
    );

    // H_t* = H_t + P_t + I_t - ET_t
    double humedad_provisional =
        h_actual +
        clima.precipitacion +
        estado.riego -
        clima.evapotranspiracion;

    // D_t = max(0, H_t* - CC)
    estado.drenaje =
        humedad_provisional - suelo->capacidad_campo;

    if (estado.drenaje < 0.0) {
        estado.drenaje = 0.0;
    }

    // H_(t+1) = max(0, H_t* - D_t)
    estado.humedad_final =
        humedad_provisional - estado.drenaje;

    if (estado.humedad_final < 0.0) {
        estado.humedad_final = 0.0;
    }

    // Verificar alerta de estres hidrico
    double umbral =
        suelo->capacidad_campo - suelo->agua_aprovechable;

    estado.alerta_estres =
        (estado.humedad_final <= umbral) ? 1 : 0;

    return estado;
}


EstadoDia* ejecutar_simulacion_completa(
    const RegistroClima *clima,
    int total_dias,
    const ParametrosSuelo *suelo,
    const ConfiguracionRiego *riego) {

    if (clima == NULL || suelo == NULL ||
        riego == NULL || total_dias <= 0) {
        return NULL;
    }

    if (!validar_configuracion_riego(riego)) {
        return NULL;
    }

    // Reservar memoria para el historial
    EstadoDia *historial =
        malloc(total_dias * sizeof(EstadoDia));

    if (historial == NULL) {
        return NULL;
    }

    // Humedad inicial H_1
    double humedad_actual = suelo->humedad_inicial;

    // Recorrer todos los dias
    for (int i = 0; i < total_dias; i++) {

        historial[i] = simular_dia(
            clima[i].dia,
            humedad_actual,
            clima[i],
            suelo,
            riego
        );

        // Actualizar humedad para el siguiente dia
        humedad_actual = historial[i].humedad_final;
    }

    return historial;
}
