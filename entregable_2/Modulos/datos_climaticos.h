#ifndef DATOS_CLIMATICOS_H
#define DATOS_CLIMATICOS_H

typedef struct {
    int dia;
    double precipitacion;       // P_t (mm)
    double evapotranspiracion;  // ET_t (mm)
} RegistroClima;

// Lee y valida (P_t >= 0, ET_t >= 0) los registros diarios desde el CSV.
// Retorna 0 en éxito o un código distinto de 0 en caso de error.
int cargar_datos_climaticos(const char *ruta_csv, RegistroClima **registros, int *total_dias);

// Libera la memoria dinámica reservada por cargar_datos_climaticos.
void liberar_datos_climaticos(RegistroClima *registros);

#endif // DATOS_CLIMATICOS_H