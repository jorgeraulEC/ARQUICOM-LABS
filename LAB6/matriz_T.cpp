#include <iostream>
#include <cstdlib> 
#include <time.h>

void transponerMatriz(int** matriz, int** matriz_T, int N) {
    for (int i = 0; i < N; ++i) {
        for (int j = 0; j < N; ++j) {
            matriz_T[j][i] = matriz[i][j];
        }
    }
}

void transponerLineal(int* arreglo, int* arreglo_T, int N) {
    for (int i = 0; i < N; ++i) {
        for (int j = 0; j < N; ++j) {
            // Mapeo: [fila * N + columna]
            arreglo_T[j * N + i] = arreglo[i * N + j];
        }
    }
}

int main() {

    timespec ti1, tf1, ti2,tf2;
    int N = 4096*2; 
    
    int** matriz = (int**)calloc(N, sizeof(int*));
    int** matriz_T = (int**)calloc(N, sizeof(int*));
    for (int i = 0; i < N; ++i) {
        matriz[i] = (int*)calloc(N, sizeof(int));
        matriz_T[i] = (int*)calloc(N, sizeof(int));

    }

    int contador = 1;
    for (int i = 0; i < N; ++i) {
        for (int j = 0; j < N; ++j) {
            matriz[i][j] = contador++;
        }
    }

    // Acá se hace la operación de transpuesta matricialmente
    clock_gettime(CLOCK_REALTIME, &ti1);
    transponerMatriz(matriz,matriz_T,N);
    clock_gettime(CLOCK_REALTIME, &tf1);
    double elapsed;
    elapsed = (tf1.tv_sec - ti1.tv_sec)* 1e9 + (tf1.tv_nsec - ti1.tv_nsec) ;
    std::cout << "el tiempo en nanosegundos bidimensional es " << elapsed << "\n";
    /*
    for (int i = 0; i < N; ++i) {
        for (int j = 0; j < N; ++j) {
            std::cout << matriz_T[i][j] << std::endl;
        }
    }
    */
    int* flatten = (int*)calloc(N * N, sizeof(int));
    int* flatten_T = (int*)calloc(N * N, sizeof(int));

    int indice = 0;
    for (int i = 0; i < N; ++i) {
        for (int j = 0; j < N; ++j) {
            flatten[indice++] = matriz[i][j];
        }
    }
    
    clock_gettime(CLOCK_REALTIME, &ti2);
    transponerLineal(flatten,flatten_T,N);
    clock_gettime(CLOCK_REALTIME, &tf2);
    double elapsedd;
    elapsedd = (tf2.tv_sec - ti2.tv_sec)* 1e9 + (tf2.tv_nsec - ti2.tv_nsec) ;
    std::cout << "el tiempo en nanosegundos unidimensional es " << elapsedd << "\n";
    /*
    for (int i = 0; i < N; ++i) {
        for (int j = 0; j < N; ++j) {
            std::cout << flatten_T[i*N+j] << std::endl;
        }
    }
        */
    /*
    for (int i = 0; i < N * N; ++i) {
        std::cout << flatten[i] << " ";
    }
    std::cout << std::endl;
    */
    free(flatten); 
    for (int i = 0; i < N; ++i) {
        free(matriz[i]);
    }
    free(matriz);

    return 0;
}