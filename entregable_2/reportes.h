#ifndef REPORTES_H
#define REPORTES_H

#include "balance_hidrico.h"
#include "indicadores.h"
#include "parametros_suelo.h"

int exportar_resultados_csv(const char *ruta_salida,
                            const EstadoDia *historial,
                            int total_dias,
                            const ResumenIndicadores *indicadores);

void mostrar_comparacion_consola(const ResumenIndicadores *res_fijo,
                                 const ResumenIndicadores *res_umbral);

void graficar_evolucion_ascii(const EstadoDia *historial,
                              int total_dias,
                              const ParametrosSuelo *suelo);

#endif // REPORTES_H