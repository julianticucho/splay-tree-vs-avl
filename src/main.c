#define _GNU_SOURCE

#include "avl.h"
#include "splay.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>
#include <sys/resource.h>

// CONSTANTES
// constantes para escenarios base
#define N_VALUES 5
static const int NS[N_VALUES] = {1024, 2048, 4096, 8192, 16384}; 
#define LAMBDA 0.05
#define C 1

// constantes para teoremas
#define N_THEOREM 33554432
// sequential access theorem
#define M_VALUES 10
static const int M_FRACS[M_VALUES] = {1,2,3,4,5,6,7,8,9,10};
#define M_MAX_DIV 10
// working set theorem
#define W_VALUES 6
static const long WS[W_VALUES] = {10, 100, 1000, 10000, 100000, 1000000};
// traversal conjecture (bonus): numero de puntos de muestreo
// en los que se registra el costo acumulado de la secuencia de
// busquedas (graficar 2^25 puntos individuales es impracticable)
#define TRAVERSAL_SAMPLES 200

#define RESULTADOS_DIR "resultados"

// UTILIDADES
// genera numeros aleatorios de 32 bits combinando
// 2 numeros aleatorios de 16 bits
static unsigned int rand32(void) {
    return ((unsigned int)rand() & 0xFFFF)
         | ((unsigned int)rand() << 16);
}

// compara dos enteros, retorna 0 si son iguales
// -1 si el primero es menor y 1 si el primero es mayor
static int cmp_int(const void *a, const void *b) {
    int x = *(const int *)a;
    int y = *(const int *)b;
    if (x < y) return -1;
    if (x > y) return 1;
    return 0;
}

// calcula el tiempo transcurrido entre dos
// bloques de codigo en nanosegundos
static double timediff(struct timespec a, struct timespec b) {
    return (b.tv_sec - a.tv_sec) + (b.tv_nsec - a.tv_nsec) / 1e9;
}

// toma un arreglo cdf y lo rellena con una funcion de
// distribucion acumulada basada en e**(-lambda * i)
// vamos guardando la suma y al final dividimos para normalizar
static void fill_skewed_cdf(double *cdf, int n, double lambda) {
    double *w = malloc(n * sizeof(double));
    double sum = 0.0;
    for (int i = 0; i < n; i++) {
        w[i] = exp(-lambda * i);
        sum += w[i];
    }
    double acc = 0.0;
    for (int i = 0; i < n; i++) {
        acc += w[i] / sum;
        cdf[i] = acc;
    }
    cdf[n - 1] = 1.0;
    free(w);
}

// funcion para tomar una muestra aleatoria de un cdf
// primero tomamos una muestra de una uniforme en [0,1]
// luego se hace una busqueda binaria en el cdf
static int sample_cdf(const double *cdf, int n) {
    double r = (double)rand32() / 4294967296.0;
    int lo = 0, hi = n - 1;
    while (lo < hi) {
        int mid = lo + (hi - lo) / 2;
        if (cdf[mid] < r)
            lo = mid + 1;
        else
            hi = mid;
    }
    return lo;
}

// mezcla aleatoria de un arreglo de enteros usando el
// algoritmo de Fisher-Yates: recorre el arreglo desde
// el final intercambiando cada elemento con uno previo
// elegido al azar. Se usa para generar permutaciones
// distintas de un mismo conjunto de claves
static void shuffle(int *a, long n) {
    for (long i = n - 1; i > 0; i--) {
        long j = rand() % (i + 1);
        int tmp = a[i];
        a[i] = a[j];
        a[j] = tmp;
    }
}

// recorre un arbol en preorden (raiz, izquierdo, derecho)
// de forma iterativa con una pila explicita (para evitar
// desbordar la pila de llamadas con arboles muy profundos)
// y guarda las claves visitadas en out. Retorna la cantidad
// de nodos visitados
static long preorder_collect(SplayNode *root, int *out) {
    long count = 0;
    if (root == NULL) return 0;
    long cap = 1024;
    SplayNode **stack = malloc(cap * sizeof(SplayNode *));
    long top = 0;
    stack[top++] = root;
    while (top > 0) {
        SplayNode *node = stack[--top];
        out[count++] = node->key;
        // se apila primero el hijo derecho y luego el izquierdo
        // para que al desapilar se procese antes el izquierdo
        if (node->right) {
            if (top >= cap) { cap *= 2; stack = realloc(stack, cap * sizeof(SplayNode *)); }
            stack[top++] = node->right;
        }
        if (node->left) {
            if (top >= cap) { cap *= 2; stack = realloc(stack, cap * sizeof(SplayNode *)); }
            stack[top++] = node->left;
        }
    }
    free(stack);
    return count;
}

// EXPERIMENTOS BASE
static void base_experiments(void) {
    printf("[Base] Ejecutando escenarios base...\n");
    fflush(stdout);

    // para cada prueba se anotara el tamaño del arbol N,
    // la configuración (aleatoria/sorteada × uniforme/sesgada),
    // los tiempos de insercion ins y busqueda bus de cada estructura 
    char path[256];
    snprintf(path, sizeof(path), "%s/base.csv", RESULTADOS_DIR);
    FILE *f = fopen(path, "w");
    if (!f) { perror("fopen base.csv"); return; }
    fprintf(f, "# Escenarios Base  c=%d  lambda=%.3f\n", C, LAMBDA);
    fprintf(f, "# N,config,ins_avl,bus_avl,ins_splay,bus_splay\n");

    // ci = 0: aleat_unif -> sorted=0 skewed=0
    // ci = 1: aleat_sesg -> sorted=0 skewed=1
    // ci = 2: ord_unif   -> sorted=1 skewed=0
    // ci = 3: ord_sesg   -> sorted=1 skewed=1
    int sorted[4] = {0,0,1,1};
    int skewed[4]  = {0,1,0,1};
    const char *name[] = {"aleat_unif","aleat_sesg","ord_unif","ord_sesg"};
    for (int ci = 0; ci < 4; ci++) {
        // para cada escenario recorremos los 5 valores de N
        for (int ni = 0; ni < N_VALUES; ni++) {
            int n = NS[ni];
            long m = 10L * C * n;
            if (m < 1) m = 1;
            // se reserva memoria en el heap para las llaves
            // que viviran dentro del arbol, se llena con 
            // numero aleatorios, en el caso ord
            // el ordenamiento se realizara mas adelante
            int *keys = malloc(n * sizeof(int));
            for (int i = 0; i < n; i++)
                keys[i] = (int)rand32();

            // si el escenario actual exige busqueda sesgada
            // las llaves de busqueda deben mapearse ordenadamente
            int *search_keys = NULL;
            double *cdf = NULL; // arreglo auxiliar para cdf
            int *sorted_keys = NULL; // arreglo auxiliar para llaves ordenadas
            if (skewed[ci]) {
                sorted_keys = malloc(n * sizeof(int));
                memcpy(sorted_keys, keys, n * sizeof(int));
                qsort(sorted_keys, n, sizeof(int), cmp_int);
                cdf = malloc(n * sizeof(double));
                fill_skewed_cdf(cdf, n, LAMBDA);
            }
            // se crea el arreglo de tamaño M que contiene
            // la lista exacta de llaves que se van a buscar
            // secuencialmente en los experimentos
            search_keys = malloc(m * sizeof(int));
            for (long i = 0; i < m; i++) {
                if (skewed[ci]) {
                    int idx = sample_cdf(cdf, n);
                    search_keys[i] = sorted_keys[idx];
                } else {
                    search_keys[i] = keys[rand() % n];
                }
            }
            free(cdf);
            free(sorted_keys);

            // AVL
            AVLNode *avl = NULL;
            struct timespec t1, t2;
            // insercion 
            if (sorted[ci]) {
                int *tmp = malloc(n * sizeof(int));
                memcpy(tmp, keys, n * sizeof(int));
                qsort(tmp, n, sizeof(int), cmp_int);
                clock_gettime(CLOCK_MONOTONIC, &t1); 
                for (int i = 0; i < n; i++) avl_insert(&avl, tmp[i]); 
                clock_gettime(CLOCK_MONOTONIC, &t2); 
                free(tmp);
            } else {
                clock_gettime(CLOCK_MONOTONIC, &t1); 
                for (int i = 0; i < n; i++) avl_insert(&avl, keys[i]);
                clock_gettime(CLOCK_MONOTONIC, &t2); 
            }
            double avl_ins = timediff(t1, t2);

            // busqueda
            clock_gettime(CLOCK_MONOTONIC, &t1); 
            for (long i = 0; i < m; i++) avl_search(avl, search_keys[i]);
            clock_gettime(CLOCK_MONOTONIC, &t2); 
            double avl_sea = timediff(t1, t2);
            avl_destroy(avl);

            // splay
            SplayNode *spl = NULL;
            // insercion
            if (sorted[ci]) {
                int *tmp = malloc(n * sizeof(int));
                memcpy(tmp, keys, n * sizeof(int));
                qsort(tmp, n, sizeof(int), cmp_int);
                clock_gettime(CLOCK_MONOTONIC, &t1);
                for (int i = 0; i < n; i++) splay_insert(&spl, tmp[i]);
                clock_gettime(CLOCK_MONOTONIC, &t2);
                free(tmp);
            } else {
                clock_gettime(CLOCK_MONOTONIC, &t1);
                for (int i = 0; i < n; i++) splay_insert(&spl, keys[i]);
                clock_gettime(CLOCK_MONOTONIC, &t2);
            }
            double spl_ins = timediff(t1, t2);

            // busqueda
            clock_gettime(CLOCK_MONOTONIC, &t1);
            for (long i = 0; i < m; i++) splay_search(&spl, search_keys[i]);
            clock_gettime(CLOCK_MONOTONIC, &t2);
            double spl_sea = timediff(t1, t2);
            splay_destroy(spl);

            free(search_keys);
            free(keys);

            fprintf(f, "%d,%s,%.9f,%.9f,%.9f,%.9f\n",
                    n, name[ci], avl_ins, avl_sea, spl_ins, spl_sea);
            printf("  N=%d %s: AVL %.4f/%.4f  Splay %.4f/%.4f\n",
                   n, name[ci], avl_ins, avl_sea, spl_ins, spl_sea);
            fflush(stdout);
        }
    }
    fclose(f);
    printf("[Base] Resultados guardados en %s\n", path);
}

// EXPERIMENTOS DE ACCESO SECUENCIAL
static void sequential_access(void) {
    printf("\n[Sequential] N=%d  generando dataset...\n", N_THEOREM);
    fflush(stdout);
    // se reserva memoria en el heap para los enteros 
    // y los llena con valores aleatorios
    int *keys = malloc(N_THEOREM * sizeof(int));
    for (int i = 0; i < N_THEOREM; i++)
        keys[i] = (int)rand32();

    // construye el arbol AVL insertando los enteros
    printf("[Sequential] Insertando en AVL...\n"); fflush(stdout);
    AVLNode *avl = NULL;
    struct timespec t1, t2;
    clock_gettime(CLOCK_MONOTONIC, &t1);
    for (int i = 0; i < N_THEOREM; i++)
        avl_insert(&avl, keys[i]);
    clock_gettime(CLOCK_MONOTONIC, &t2);
    double avl_build = timediff(t1, t2);
    printf("AVL construido en %.3f s\n", avl_build);

    // se reserva memoria en el heap para los enteros
    // pero ahora ordenados con qsort
    int *sorted = malloc(N_THEOREM * sizeof(int));
    memcpy(sorted, keys, N_THEOREM * sizeof(int));
    qsort(sorted, N_THEOREM, sizeof(int), cmp_int);
    int max_m = N_THEOREM / M_MAX_DIV;  // N/10 

    // se realizan las busquedas secuenciales en el ALV
    double avl_times[M_VALUES];
    int mi = 0;
    clock_gettime(CLOCK_MONOTONIC, &t1);
    for (int k = 0; k < max_m && mi < M_VALUES; k++) {
        avl_search(avl, sorted[k]);
        if (k + 1 == N_THEOREM * M_FRACS[mi] / 100) {
            clock_gettime(CLOCK_MONOTONIC, &t2);
            avl_times[mi] = timediff(t1, t2);
            mi++;
        }
    }
    avl_destroy(avl);

    // el proceso se repite pero para un splay tree
    printf("[Sequential] Insertando en Splay...\n"); fflush(stdout);
    SplayNode *spl = NULL;
    clock_gettime(CLOCK_MONOTONIC, &t1);
    for (int i = 0; i < N_THEOREM; i++)
        splay_insert(&spl, keys[i]);
    clock_gettime(CLOCK_MONOTONIC, &t2);
    double spl_build = timediff(t1, t2);
    printf("  Splay construido en %.3f s\n", spl_build);
    fflush(stdout);

    // se realizan las busquedas secuenciales en el splay
    printf("[Sequential] Buscando en Splay...\n"); fflush(stdout);
    double spl_times[M_VALUES];
    mi = 0;
    clock_gettime(CLOCK_MONOTONIC, &t1);
    for (int k = 0; k < max_m && mi < M_VALUES; k++) {
        splay_search(&spl, sorted[k]);
        if (k + 1 == N_THEOREM * M_FRACS[mi] / 100) {
            clock_gettime(CLOCK_MONOTONIC, &t2);
            spl_times[mi] = timediff(t1, t2);
            mi++;
        }
    }
    splay_destroy(spl);
    free(sorted);
    free(keys);

    // se guardan los resultados en sequential.csv
    char path[256];
    snprintf(path, sizeof(path), "%s/sequential.csv", RESULTADOS_DIR);
    FILE *f = fopen(path, "w");
    if (!f) { perror("fopen sequential.csv"); return; }
    fprintf(f, "# Sequential Access Theorem  N=%d  c=%d\n", N_THEOREM, C);
    fprintf(f, "# build_tree_avl_s=%.9f  build_tree_splay_s=%.9f\n",
            avl_build, spl_build);
    fprintf(f, "# m,avl_cumul_s,splay_cumul_s\n");
    for (int i = 0; i < M_VALUES; i++) {
        long m = (long)N_THEOREM * M_FRACS[i] / 100;
        fprintf(f, "%ld,%.9f,%.9f\n", m, avl_times[i], spl_times[i]);
    }
    fclose(f);
    printf("[Sequential] Resultados guardados en %s\n", path);
}

// EXPERIMENTOS WORKING SET
static void working_set(void) {
    printf("\n[WorkingSet] N=%d  generando dataset...\n", N_THEOREM);
    fflush(stdout);

    // se reserva memoria en el heap para los enteros 
    // y los llena con valores aleatorios
    int *keys = malloc(N_THEOREM * sizeof(int));
    for (int i = 0; i < N_THEOREM; i++)
        keys[i] = (int)rand32();

    // se calcula el numero total de busquedas basado en la constante C
    long M = (long)pow(10, C) * N_THEOREM;

    // AVL
    // construye el arbol AVL insertando los enteros
    printf("[WorkingSet] Insertando en AVL...\n"); fflush(stdout);
    AVLNode *avl = NULL;
    struct timespec t1, t2;
    clock_gettime(CLOCK_MONOTONIC, &t1);
    for (int i = 0; i < N_THEOREM; i++)
        avl_insert(&avl, keys[i]);
    clock_gettime(CLOCK_MONOTONIC, &t2);
    printf("  AVL construido en %.3f s\n", timediff(t1, t2));

    // se realizan las busquedas en el AVL para cada tamaño de ventana W
    double avl_times[W_VALUES];
    for (int wi = 0; wi < W_VALUES; wi++) {
        int w = (int)WS[wi];
        
        // se reserva memoria para el subconjunto activo (Working Set)
        // y se eligen llaves al azar del dataset original
        int *ws_keys = malloc(w * sizeof(int));
        for (int i = 0; i < w; i++)
            ws_keys[i] = keys[rand() % N_THEOREM];

        // se cronometran las M busquedas limitadas al Working Set
        clock_gettime(CLOCK_MONOTONIC, &t1);
        for (long i = 0; i < M; i++)
            avl_search(avl, ws_keys[rand() % w]);
        clock_gettime(CLOCK_MONOTONIC, &t2);
        avl_times[wi] = timediff(t1, t2);

        free(ws_keys);
        printf("  AVL W=%d: %.6f s\n", w, avl_times[wi]);
        fflush(stdout);
    }
    avl_destroy(avl);

    // splay
    // el proceso se repite pero para un splay tree
    printf("[WorkingSet] Insertando en Splay...\n"); fflush(stdout);
    SplayNode *spl = NULL;
    clock_gettime(CLOCK_MONOTONIC, &t1);
    for (int i = 0; i < N_THEOREM; i++)
        splay_insert(&spl, keys[i]);
    clock_gettime(CLOCK_MONOTONIC, &t2);
    printf("  Splay construido en %.3f s\n", timediff(t1, t2));

    // se realizan las busquedas en el splay para cada tamaño de ventana W
    double spl_times[W_VALUES];
    for (int wi = 0; wi < W_VALUES; wi++) {
        int w = (int)WS[wi];
        
        // se reserva memoria para el subconjunto activo (Working Set)
        // y se eligen llaves al azar del dataset original
        int *ws_keys = malloc(w * sizeof(int));
        for (int i = 0; i < w; i++)
            ws_keys[i] = keys[rand() % N_THEOREM];

        // se cronometran las M busquedas limitadas al Working Set
        clock_gettime(CLOCK_MONOTONIC, &t1);
        for (long i = 0; i < M; i++)
            splay_search(&spl, ws_keys[rand() % w]);
        clock_gettime(CLOCK_MONOTONIC, &t2);
        spl_times[wi] = timediff(t1, t2);

        free(ws_keys);
        printf("  Splay W=%d: %.6f s\n", w, spl_times[wi]);
        fflush(stdout);
    }
    splay_destroy(spl);
    free(keys);

    // se guardan los resultados en working_set.csv
    char path[256];
    snprintf(path, sizeof(path), "%s/working_set.csv", RESULTADOS_DIR);
    FILE *f = fopen(path, "w");
    if (!f) { perror("fopen working_set.csv"); return; }
    fprintf(f, "# Working Set Theorem  N=%d  M=%ld  c=%d\n",
            N_THEOREM, M, C);
    fprintf(f, "# W,avl_time_s,splay_time_s\n");
    for (int i = 0; i < W_VALUES; i++)
        fprintf(f, "%ld,%.9f,%.9f\n", WS[i], avl_times[i], spl_times[i]);
    fclose(f);
    printf("[WorkingSet] Resultados guardados en %s\n", path);
}

// EXPERIMENTO BONUS: TRAVERSAL CONJECTURE
static void traversal_conjecture(void) {
    printf("\n[Traversal] N=%d  generando dataset...\n", N_THEOREM);
    fflush(stdout);

    // dataset base de claves aleatorias
    int *keys = malloc(N_THEOREM * sizeof(int));
    for (int i = 0; i < N_THEOREM; i++)
        keys[i] = (int)rand32();

    // dos permutaciones distintas del mismo conjunto de claves:
    // T1 y T2 contendran exactamente los mismos elementos pero
    // con estructuras internas diferentes por el orden de insercion
    int *perm1 = malloc(N_THEOREM * sizeof(int));
    int *perm2 = malloc(N_THEOREM * sizeof(int));
    memcpy(perm1, keys, N_THEOREM * sizeof(int));
    memcpy(perm2, keys, N_THEOREM * sizeof(int));
    shuffle(perm1, N_THEOREM);
    shuffle(perm2, N_THEOREM);
    free(keys);

    // construir T1
    printf("[Traversal] Construyendo T1...\n"); fflush(stdout);
    SplayNode *t1 = NULL;
    struct timespec ta, tb;
    clock_gettime(CLOCK_MONOTONIC, &ta);
    for (int i = 0; i < N_THEOREM; i++)
        splay_insert(&t1, perm1[i]);
    clock_gettime(CLOCK_MONOTONIC, &tb);
    printf("  T1 construido en %.3f s\n", timediff(ta, tb));

    // construir T2
    printf("[Traversal] Construyendo T2...\n"); fflush(stdout);
    SplayNode *t2 = NULL;
    clock_gettime(CLOCK_MONOTONIC, &ta);
    for (int i = 0; i < N_THEOREM; i++)
        splay_insert(&t2, perm2[i]);
    clock_gettime(CLOCK_MONOTONIC, &tb);
    printf("  T2 construido en %.3f s\n", timediff(ta, tb));

    free(perm1);
    free(perm2);

    // recorrer T1 en preorden para obtener la secuencia S
    // (puede haber menos nodos que N_THEOREM por claves repetidas
    // en el dataset aleatorio; ambos arboles comparten ese conjunto)
    printf("[Traversal] Recorriendo T1 en preorden...\n"); fflush(stdout);
    int *S = malloc(N_THEOREM * sizeof(int));
    long s_count = preorder_collect(t1, S);
    printf("  Secuencia de %ld nodos\n", s_count);
    splay_destroy(t1);

    // buscar la secuencia S completa en T2, registrando el costo
    // acumulado en TRAVERSAL_SAMPLES puntos de muestreo
    printf("[Traversal] Buscando la secuencia en T2...\n"); fflush(stdout);
    double cumul[TRAVERSAL_SAMPLES];
    long sample_k[TRAVERSAL_SAMPLES];
    int si = 0;
    clock_gettime(CLOCK_MONOTONIC, &ta);
    for (long k = 0; k < s_count; k++) {
        splay_search(&t2, S[k]);
        if (si < TRAVERSAL_SAMPLES &&
            k + 1 == s_count * (si + 1) / TRAVERSAL_SAMPLES) {
            clock_gettime(CLOCK_MONOTONIC, &tb);
            cumul[si] = timediff(ta, tb);
            sample_k[si] = k + 1;
            si++;
        }
    }
    double total = (si > 0) ? cumul[si - 1] : 0.0;
    splay_destroy(t2);
    free(S);
    printf("  Costo total de la travesia: %.6f s\n", total);

    // guardar resultados en traversal.csv
    char path[256];
    snprintf(path, sizeof(path), "%s/traversal.csv", RESULTADOS_DIR);
    FILE *f = fopen(path, "w");
    if (!f) { perror("fopen traversal.csv"); return; }
    fprintf(f, "# Traversal Conjecture (bonus)  N=%d  nodos=%ld\n",
            N_THEOREM, s_count);
    fprintf(f, "# costo_total_s=%.9f\n", total);
    fprintf(f, "# k,cumul_s\n");
    for (int i = 0; i < si; i++)
        fprintf(f, "%ld,%.9f\n", sample_k[i], cumul[i]);
    fclose(f);
    printf("[Traversal] Resultados guardados en %s\n", path);
}

// MAIN
// fijamos el limite de pila, fijamos la semilla 
// y se ejecutamos los experimentos, los posibles argumentos
// pueden ser --base, --sequential o --working-set
int main(int argc, char *argv[]) {
    struct rlimit rl;
    if (getrlimit(RLIMIT_STACK, &rl) == 0) {
        rl.rlim_cur = rl.rlim_max;
        setrlimit(RLIMIT_STACK, &rl);
    }
    srand(42);
    if (system("mkdir -p " RESULTADOS_DIR) != 0) {
        fprintf(stderr, "Error creating %s directory\n", RESULTADOS_DIR);
        return 1;
    }
    int run_base = 0;
    int run_seq = 0;
    int run_ws = 0;
    int run_trav = 0;

    if (argc == 1) {
        run_base = 1;
        run_seq = 1;
        run_ws = 1;
    } else {
        for (int i = 1; i < argc; i++) {
            if (strcmp(argv[i], "--base") == 0) run_base = 1;
            else if (strcmp(argv[i], "--sequential") == 0) run_seq = 1;
            else if (strcmp(argv[i], "--working-set") == 0) run_ws = 1;
            else if (strcmp(argv[i], "--traversal") == 0) run_trav = 1;
            else if (strcmp(argv[i], "--all") == 0)
                run_base = run_seq = run_ws = run_trav = 1;
            else {
                fprintf(stderr, "Uso: %s [--base] [--sequential] [--working-set] [--traversal] [--all]\n", argv[0]);
                return 1;
            }
        }
    }
    if (run_base) base_experiments();
    if (run_seq) sequential_access();
    if (run_ws) working_set();
    if (run_trav) traversal_conjecture();

    return 0;
}
