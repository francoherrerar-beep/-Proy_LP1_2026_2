# Proyecto 08: Simulador de Riego y Balance Hídrico del Suelo

**Curso:** SW303 – Lenguajes de Programación I (Imperativo)  
**Docente:** Mag. Juan Luis Herencia Guerra  
**Ciclo:** 2026-2  

---

## 1. Descripción del Proyecto
Aplicación de consola desarrollada en lenguaje C estándar que simula la evolución diaria de la humedad del suelo para un cultivo a partir de registros climáticos diarios (precipitación y evapotranspiración) y parámetros físicos configurables (capacidad de campo, punto de marchitez permanente y agua fácilmente aprovechable).

El simulador calcula el balance hídrico día a día, estima las pérdidas de agua por drenaje cuando se supera la capacidad máxima del suelo, emite alertas preventivas ante escasez de humedad y permite comparar dos estrategias de riego: **riego periódico fijo** frente a **riego activado por umbrales**.

---

## 2. Beneficios de la Aplicación
* **Optimización del uso del agua:** Permite evaluar cuánto volumen de agua se ahorra al aplicar riego por umbrales frente a un calendario fijo.
* **Prevención de estrés hídrico:** Identifica oportunamente los días en que el suelo cae por debajo del umbral crítico y contabiliza los días con déficit hídrico.
* **Análisis reproducible y configurable:** Facilita probar distintos tipos de suelo y series meteorológicas mediante archivos CSV sin modificar el código fuente.
* **Visualización clara de resultados:** Exporta reportes detallados en formato CSV y presenta gráficas de evolución diaria de humedad, lluvia y riego.

---

## 3. Integrantes del Equipo

| Código | Apellidos y Nombres | Rol en el Proyecto |
| :--- | :--- | :--- |
| `20250225D` | Herrera Rios, Franco | Diseñador de Flujos, Datos y Documentación |
| `20250134I` | Riquez Chacon, Samuel Abraham | Especialista en Lógica y Modelado Matemático |
| `20241156C` | Yllanes Quispe, Bryan Miguel | Arquitecto de Software / Líder Técnico |
| `20250159A` | Cornejo Gómez, Giovanni Rafael | Analista de Requerimientos y Calidad (QA) |

---

## 4. Estructura del Repositorio (`Proy_LP1_2026_2`)

* `README.md` – Información general del proyecto, integrantes, compilación, ejecución y escenarios de prueba.
* `Documentos/` – Documentación de Análisis y Diseño (Entregable 1):
  * `01_requerimientos.md` – Requerimientos funcionales, no funcionales y escenarios de prueba.
  * `02_modelo_matematico.md` – Ecuaciones del balance hídrico, drenaje, estrategias e indicadores.
  * `03_diagramas.md` – Diagrama de casos de uso y diagrama de flujo del simulador.
  * [`04_modulos.md`](Documentos/04_modulos.md) – Documento de arquitectura modular, estructuras de datos y prototipos en C (`.h` / `.c`).
  * `Proyecto_08_Simulador_de_Riego.pptx` – Presentación del Entregable 1.
* `entregable_2/` – Implementación en C y archivos de prueba (Entregable 2):
  * `main.c` – Flujo principal en consola, validaciones de entrada y coordinación de módulos.
  * `datos_climaticos.h` / `datos_climaticos.c` – Lectura y validación de series climáticas en CSV.
  * `parametros_suelo.h` / `parametros_suelo.c` – Inicialización y validación física de `CC`, `PMP`, `RAW` y `H_1`.
  * `control_riego.h` / `control_riego.c` – Reglas y validación de riego periódico fijo y riego por umbral.
  * `balance_hidrico.h` / `balance_hidrico.c` – Motor diario de balance hídrico, drenaje y marca de alerta.
  * `indicadores.h` / `indicadores.c` – Verificación de alertas y cálculo de `I_total`, `D_total`, `N_alerta` y `N_deficit`.
  * `reportes.h` / `reportes.c` – Exportación a CSV, tabla comparativa en consola y gráfica de evolución con Raylib.
  * `test_balance.c` – Programa independiente de pruebas unitarias para el motor de balance hídrico y control de riego.
  * `clima_sequia.csv`, `clima_lluvia_intensa.csv`, `clima_comparacion.csv` – Archivos de datos climáticos para pruebas QA.

> **Documento de arquitectura:** El detalle de responsabilidades de cada módulo, estructuras de datos y manejo de memoria dinámica se encuentra en [`Documentos/04_modulos.md`](Documentos/04_modulos.md).

---

## 5. Compilación y Ejecución

El programa se ejecuta desde la terminal de **Windows** o **Linux** compilado con GCC en estándar C11 y utiliza la librería **Raylib** para la visualización gráfica de humedad, precipitación y riego.

### 5.1 Requisitos previos
* Compilador **GCC** (en Windows mediante MSYS2 / MinGW).
* Librería **Raylib** instalada en el entorno de compilación:
  * **Windows (MSYS2 UCRT64):** `pacman -S mingw-w64-ucrt-x86_64-raylib`
  * **Linux (Ubuntu/Debian):** `sudo apt install libraylib-dev` (o compilación local de Raylib).

### 5.2 Simulador principal

**En Linux:**
```bash
cd entregable_2
gcc -std=c11 -Wall -Wextra main.c datos_climaticos.c parametros_suelo.c control_riego.c balance_hidrico.c indicadores.c reportes.c -o simulador -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
./simulador
```

**En Windows (MSYS2 / MinGW):**
```bash
cd entregable_2
gcc -std=c11 -Wall -Wextra main.c datos_climaticos.c parametros_suelo.c control_riego.c balance_hidrico.c indicadores.c reportes.c -o simulador.exe -lraylib -lopengl32 -lgdi32 -lwinmm
.\simulador.exe
```

### 5.3 Pruebas unitarias del motor (`test_balance.c`)
`test_balance.c` cuenta con su propia función `main()` para verificar de forma aislada el riego por umbral, el drenaje, el límite inferior no negativo y la continuidad entre días (no requiere Raylib):

**En Linux:**
```bash
cd entregable_2
gcc -std=c11 -Wall -Wextra test_balance.c balance_hidrico.c control_riego.c indicadores.c parametros_suelo.c -o test_balance -lm
./test_balance
```

**En Windows (MSYS2 / MinGW):**
```bash
cd entregable_2
gcc -std=c11 -Wall -Wextra test_balance.c balance_hidrico.c control_riego.c indicadores.c parametros_suelo.c -o test_balance.exe
.\test_balance.exe
```

### 5.4 Flujo de uso en consola
Al ejecutar el simulador principal, se solicitarán paso a paso:
1. La ruta del archivo CSV climático (por ejemplo, `clima_comparacion.csv`).
2. Los parámetros del suelo en milímetros (`CC`, `PMP`, `RAW` y humedad inicial `H_1`).
3. La estrategia a simular (`1` Fija, `2` Umbral o `3` Comparar ambas) junto con su intervalo y/o dosis de riego.
4. El nombre del archivo CSV de salida (o presionar `Enter` para usar `resultados_fijo.csv` / `resultados_umbral.csv`).

---

## 6. Casos de Prueba Incluidos (QA)

Los archivos CSV dentro de `entregable_2/` cubren los tres escenarios de prueba del Proyecto 08:

| Archivo CSV | Escenario | Objetivo de Validación |
| :--- | :--- | :--- |
| `clima_sequia.csv` | Días secos (sequía prolongada) | 10 días con precipitación `0.0` mm para verificar caída de humedad, activación de alertas (`H_(t+1) <= CC - RAW`) y conteo de déficit (`H_(t+1) < PMP`). |
| `clima_lluvia_intensa.csv` | Lluvia intensa | 6 días con precipitaciones fuertes (hasta `50.0` mm) para comprobar el cálculo de drenaje (`D_t`) y el límite superior `H_(t+1) <= CC`. |
| `clima_comparacion.csv` | Estrategias diferentes | Serie mixta de 10 días para contrastar riego periódico fijo frente a riego por umbral (`I_total`, `D_total`, `N_alerta` y `N_deficit`). |

### Ejemplo rápido de prueba
* **Archivo CSV:** `clima_comparacion.csv`
* **Suelo (mm):** `CC = 100`, `PMP = 40`, `RAW = 30`, `H_1 = 80` (umbral crítico `CC - RAW = 70` mm)
* **Opción:** `3` (Comparar ambas estrategias)
* **Riego fijo:** intervalo `3` días, dosis `25` mm
* **Riego por umbral:** dosis `25` mm
