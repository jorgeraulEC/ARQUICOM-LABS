#include <iostream>
#include <cstdlib> // Para rand() y srand()
#include<time.h>
#include<math.h>
#include <chrono>
#include <iomanip>
#include <immintrin.h>
using namespace std;

// crear la funcion comun 

void sumar_vectores (const double *v1 , const double *v2 , double *v3 , long N){

    for (long i = 0 ; i<N ; i++){

        v3[i] = v1[i] + v2[i];
    }
}

void sseVECSUM (const double *v1 , const double *v2 , double *v3 , long N){  // double de 256   

    for (long i = 0; i +3 < N ; i = i+4){

    __m256d a = _mm256_loadu_pd(v1 + i);
    __m256d b = _mm256_loadu_pd (v2 + i);
    __m256d c = _mm256_add_pd (a,b);
    _mm256_storeu_pd(v3 + i , c );
    }
}

bool comparar (const double *v1 , const double *v2 , long N){

    for (long i = 0 ; i<N; i++){
        if (std::fabs(v1[i] - v2[i]) > 1e-5f )
            return false;
    }
    return true;
}


int main(){
    // tenemos que asignar los arrreglos vacios 
    const long N = 1 << 24;

    double *v1 = new double[N];
    double *v2 = new double[N];
    double *vCpp = new double[N];   // el v3 para la funcion donde suma los vectore normales 
    double *vSimd = new double[N];  // el v3 para la funcion que usa SIMD

    for (long i = 0 ; i<N ; i++){

        v1[i] = (double)i;                 // casteo y llenado 
        v2[i] = (double)(i*2);              // casteo pero con 2 para que sean elemnetos diferentes tanto v1 y v2
    }

    // tomar el tiempo para la suma vectorial con formula comun 

     auto inicio = std::chrono::high_resolution_clock::now();
    sumar_vectores(v1, v2, vCpp, N);
    auto fin = std::chrono::high_resolution_clock::now();
    double tiempoCpp = std::chrono::duration<double, std::milli>(fin - inicio).count();


    // tomar el tiempo para la suma vectorial con SIMD 
    inicio = std::chrono::high_resolution_clock::now();
    sseVECSUM(v1, v2, vSimd, N);
    fin = std::chrono::high_resolution_clock::now();
    double tiempoXMM = std::chrono::duration<double, std::milli>(fin - inicio).count();

    bool correctoXMM = comparar(vCpp, vSimd, N);
    std::cout << "XMM: "
                  << tiempoXMM << " ms | speedup = "
                  << tiempoCpp / tiempoXMM << "x | "
                  << (correctoXMM ? "resultado correcto" : "resultado incorrecto")
                  << "\n";

    delete[] v1;
    delete[] v2;
    delete[] vCpp;
    delete[] vSimd;

    return 0;
}


