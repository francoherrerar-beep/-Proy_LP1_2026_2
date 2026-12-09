#ifndef REPORTES_H
#define REPORTES_H

#include "balance_hidrico.h"
#include "indicadores.h"
#include "parametros_suelo.h"

/*
 * Exporta los resultados diarios y el resumen de indicadores a un archivo CSV.
 *
 * Retorna:
 *   0  : Exportación exitosa.
 *  -1  : Argumentos inválidos.
 *  -2  : Error al abrir el archivo de salida.
 *  -3  : Error durante la escritura o al cerrar el archivo.
 */
int exportar_resultados_csv(const char *ruta_salida,
                            const EstadoDia *historial,
                            int total_dias,
                            const ResumenIndicadores *indicadores);

void mostrar_comparacion_consola(const ResumenIndicadores *res_fijo,
                                 const ResumenIndicadores *res_umbral);

/* Nombre recomendado para abrir la gráfica de evolución. */
void graficar_evolucion(const EstadoDia *historial,
                        int total_dias,
                        const ParametrosSuelo *suelo);

/* Alias de compatibilidad con versiones anteriores del programa. */
void graficar_evolucion_ascii(const EstadoDia *historial,
                              int total_dias,
                              const ParametrosSuelo *suelo);

#endif // REPORTES_H
