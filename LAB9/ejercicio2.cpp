#include <iostream>
#include <cstdlib> // Para rand() y srand()
#include<time.h>
#include<math.h>
#include <chrono>
#include <iomanip>
#include <immintrin.h>
using namespace std;


void serial (float *x , float *y  , long N){

    for (long i = 0; i<N-3 ; i++){
        y[i] = 0.25f*x[i] + 0.25f*x[i+1] + 0.25f*x[i+2] + 0.25f*x[i+3];
    }
}
void SIMD (float *x , float *y  , long N){
    __m128 factor = _mm_set1_ps(0.25f); 

    for (long i = 0; i+3 < N-3 ; i= i+4){

        __m128 a =  _mm_loadu_ps(x + i);
        __m128 a1 = _mm_mul_ps(a,factor);

        __m128 b =  _mm_loadu_ps(x + i + 1);
        __m128 b1 =  _mm_mul_ps(b,factor);

        __m128 c =  _mm_loadu_ps(x + i + 2 );
        __m128 c1 =  _mm_mul_ps(c,factor);

        __m128 d =  _mm_loadu_ps(x + i + 3);
        __m128 d1 =  _mm_mul_ps(d,factor);

        // sumamos los elementos
        __m128 suma_0_1 = _mm_add_ps(a1, b1);
        __m128 suma_2_3 = _mm_add_ps(c1, d1);
        __m128 total = _mm_add_ps(suma_0_1, suma_2_3);

        // Guardamos los 4 resultados en y
        _mm_storeu_ps(y + i, total);
    }}



int main(){

    const long N = 1 << 24;
    float *x = new float[N];
    float *y1= new float[N-3];
    float *y2= new float[N-3];


    for (long i = 0; i<N ; i++){
        x[i] = (float)(i % 100);
    }

    serial(x,y1,N);
    SIMD(x,y2,N);

    cout << "Primeros 5 resultados (Serial):" << endl;
    for(int i=0; i<5; i++) cout << y1[i] << " ";
    cout << endl;
    
    cout << "Primeros 5 resultados (SIMD):" << endl;
    for(int i=0; i<5; i++) cout << y2[i] << " ";
    cout << endl;

    delete[] x;
    delete[] y1;
    delete[] y2;

    return 0;
}















