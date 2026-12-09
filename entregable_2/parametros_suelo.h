#ifndef PARAMETROS_SUELO_H
#define PARAMETROS_SUELO_H

typedef struct {
    double capacidad_campo;    // CC (mm)
    double punto_marchitez;    // PMP (mm)
    double agua_aprovechable;  // RAW (mm); umbral crítico = CC - RAW
    double humedad_inicial;    // H_1 (mm)
} ParametrosSuelo;

ParametrosSuelo inicializar_suelo(double cc, double pmp, double raw, double h_inicial);


int validar_parametros_suelo(const ParametrosSuelo *suelo);

#endif // PARAMETROS_SUELO_H