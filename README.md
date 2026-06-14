# Tarea 2 — Árboles AVL vs Splay Trees

**CC4102 Diseño y Análisis de Algoritmos — Universidad de Chile**

### Integrantes del grupo
- Agustín Mancilla
- Lucas Brule
- Julián Proboste

## Requisitos

Se necesita un compilador con soporte C99 (gcc o clang) y GNU Make. Para la generación de gráficos se requiere Python 3 con Jupyter Notebook, matplotlib y numpy.

## Compilación

Ejecute `make` en la raíz del proyecto para compilar. Esto genera el ejecutable `tarea2`. Para limpiar los archivos objeto use `make clean`.

## Ejecución de experimentos

Los experimentos se lanzan con el ejecutable `tarea2` usando flags de línea de comandos:

- `./tarea2 --base` ejecuta los 4 escenarios base para N ∈ {2^10, ..., 2^14} con inserción y búsqueda aleatoria y ordenada, tanto uniforme como sesgada.
- `./tarea2 --sequential` ejecuta el experimento del Sequential Access Theorem con N = 2^25, construyendo un AVL y un Splay Tree con los mismos datos y midiendo el tiempo de búsqueda para m ∈ {N/100, 2N/100, ..., N/10} claves estrictamente crecientes.
- `./tarea2 --working-set` ejecuta el experimento del Working Set Theorem con N = 2^25, probando M = 10^c · N búsquedas dentro de subconjuntos W de tamaño {10, 10^2, ..., 10^6}.
- `./tarea2 --traversal` ejecuta el experimento bonus de la Traversal Conjecture con N = 2^25: construye dos Splay Trees T1 y T2 con los mismos elementos insertados en permutaciones distintas, recorre T1 en preorden y busca esa secuencia en T2, midiendo el costo acumulado.
- `./tarea2 --all` ejecuta los cuatro experimentos en secuencia.

Todos los resultados numéricos se guardan en archivos CSV dentro del directorio `resultados/`.

## Generación de gráficos

Los gráficos se producen desde el notebook `analisis.ipynb`. Cada celda del notebook lee los CSV correspondientes, genera las curvas con ajustes por regresión lineal y guarda los gráficos en `graficos/*.pdf`.

## Parámetros experimentales

Los experimentos usan c = 1 para el factor de búsquedas (M = 10^c · N) y λ = 0.05 para la función de probabilidad sesgada P(i) = e^{-λ i} · (1 - e^{-λ}) / (1 - e^{-λ N}). La semilla del generador aleatorio está fijada en 42. Los datasets no se incluyen en la entrega, pues se generan desde cero en cada ejecución.

## Estructura del proyecto

El código fuente está en `src/`. El archivo `main.c` orquesta todos los experimentos, mientras que `avl.h` y `avl.c` implementan el árbol AVL con sus operaciones de inserción, búsqueda y rebalanceo. De forma análoga, `splay.h` y `splay.c` implementan el Splay Tree con inserción (ABB + splay) y búsqueda (ABB + splay del último nodo visitado). Las seis rotaciones primitivas (zig, zag, zig_zig, zig_zag, zag_zig, zag_zag) están definidas como funciones `static inline` en `rotaciones.h` y son compartidas por ambas estructuras. El archivo `types.h` define el `struct Node` base con los campos `key`, `height`, `left` y `right`.

## Experimentos

**Escenarios Base.** Para cada N ∈ {2^10, ..., 2^14} y cada una de las cuatro configuraciones (inserción aleatoria u ordenada combinada con búsqueda uniforme o sesgada), se insertan N elementos y se realizan M = 10c · N búsquedas. Se mide el tiempo total de inserción y de búsqueda por separado, y se grafica tiempo versus N para ambas estructuras.

**Sequential Access Theorem.** Se construyen un AVL y un Splay Tree con N = 2^25 claves aleatorias insertadas en el mismo orden. Luego se ejecutan m búsquedas de claves estrictamente crecientes para m ∈ {N/100, ..., N/10}. Se mide el tiempo acumulado y se comparan las cotas teóricas O(m log n) para el AVL y O(m log(n/m)) para el Splay Tree.

**Working Set Theorem.** Sobre árboles de tamaño N = 2^25, se selecciona un subconjunto aleatorio W de tamaño variable (10, 10^2, ..., 10^6) y se realizan M = 10 · N búsquedas exclusivamente dentro de W. Se mide el tiempo total y se verifica que el Splay Tree escala como O(log W) mientras el AVL permanece en O(log n).

**Traversal Conjecture (bonus).** Se construyen dos Splay Trees T1 y T2 de tamaño N = 2^25 con los mismos elementos pero insertados en dos permutaciones aleatorias distintas (Fisher-Yates). Se recorre T1 en preorden de forma iterativa para obtener la secuencia S y luego se busca S completa en T2. Se mide el costo acumulado en 200 puntos de muestreo y se evalúa empíricamente si el costo total escala como O(n), como postula la conjetura.


