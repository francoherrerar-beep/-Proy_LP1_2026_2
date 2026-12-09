
#include <stdio.h>
#include <stdlib.h>

#include "balance_hidrico.h"

int main() {

    ParametrosSuelo suelo = {
        100.0,
        30.0,
        40.0,
        80.0
    };

    // PRUEBA 1: Riego por umbral

    printf("\n--- PRUEBA 1: Riego por umbral ---\n");

    ConfiguracionRiego umbral = {
        ESTRATEGIA_UMBRAL,
        0,
        0.0,
        25.0
    };

    RegistroClima clima1 = {1, 0.0, 5.0};

    EstadoDia resultado1 = simular_dia(
        1, 55.0, clima1, &suelo, &umbral
    );

    printf("Riego aplicado: %.2f mm\n", resultado1.riego);
    printf("Humedad final: %.2f mm\n", resultado1.humedad_final);

    if (resultado1.riego == 25.0 &&
        resultado1.humedad_final == 75.0) {
        printf("PRUEBA 1 CORRECTA\n");
    } else {
        printf("PRUEBA 1 INCORRECTA\n");
    }


    // PRUEBA 2: Drenaje

    printf("\n--- PRUEBA 2: Drenaje ---\n");

    ConfiguracionRiego fijo = {
        ESTRATEGIA_FIJA,
        1,
        0.0,
        0.0
    };

    RegistroClima clima2 = {1, 20.0, 0.0};

    EstadoDia resultado2 = simular_dia(
        1, 90.0, clima2, &suelo, &fijo
    );

    printf("Drenaje: %.2f mm\n", resultado2.drenaje);
    printf("Humedad final: %.2f mm\n", resultado2.humedad_final);

    if (resultado2.drenaje == 10.0 &&
        resultado2.humedad_final == 100.0) {
        printf("PRUEBA 2 CORRECTA\n");
    } else {
        printf("PRUEBA 2 INCORRECTA\n");
    }


    // PRUEBA 3: Humedad no negativa

    printf("\n--- PRUEBA 3: Limite inferior ---\n");

    RegistroClima clima3 = {1, 0.0, 12.0};

    EstadoDia resultado3 = simular_dia(
        1, 5.0, clima3, &suelo, &fijo
    );

    printf("Humedad final: %.2f mm\n", resultado3.humedad_final);

    if (resultado3.humedad_final == 0.0) {
        printf("PRUEBA 3 CORRECTA\n");
    } else {
        printf("PRUEBA 3 INCORRECTA\n");
    }


    // PRUEBA 4: Simulacion de dos dias

    printf("\n--- PRUEBA 4: Simulacion completa ---\n");

    RegistroClima datos[2] = {
        {1, 0.0, 10.0},
        {2, 0.0, 20.0}
    };

    EstadoDia *historial = ejecutar_simulacion_completa(
        datos, 2, &suelo, &fijo
    );

    if (historial != NULL) {

        printf("Dia 1 - Humedad final: %.2f mm\n",
               historial[0].humedad_final);

        printf("Dia 2 - Humedad inicial: %.2f mm\n",
               historial[1].humedad_inicial);

        printf("Dia 2 - Humedad final: %.2f mm\n",
               historial[1].humedad_final);

        if (historial[0].humedad_final == 70.0 &&
            historial[1].humedad_inicial == 70.0 &&
            historial[1].humedad_final == 50.0) {
            printf("PRUEBA 4 CORRECTA\n");
        } else {
            printf("PRUEBA 4 INCORRECTA\n");
        }

        free(historial);

    } else {
        printf("ERROR EN LA SIMULACION\n");
    }


    printf("\n--- FIN DE LAS PRUEBAS ---\n");

    return 0;
}
