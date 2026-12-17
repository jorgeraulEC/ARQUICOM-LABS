#include <immintrin.h>
#include <iostream>
#include <chrono>


// mezclado de vectores por operaciones ALU 

void separarSecuencia(float *datos , float *x , float *y , int N){

    for (int i = 0 ; i<N ; i++){
        x[i] = datos[2*i];
        y[i] = datos[2*i + 1];
    }

}

void separarSecuenciasSIMD(float *datos , float *x , float *y , int N){

for (int i = 0; i+3 < N ; i= i+4){

    __m128 a = _mm_loadu_ps (datos + 2*i);
    __m128 b = _mm_loadu_ps (datos + 2*i + 4);  // se le suma +4 a esto porque tiene que agarrar un bloque nuevo , y como en 128 bits hay 4 floats tiene que ser +4
    __m128 vx = _mm_shuffle_ps(a,b,_MM_SHUFFLE(2,0,2,0));   // orden : 10 00 10 00
    __m128 vy = _mm_shuffle_ps(a,b,_MM_SHUFFLE(3,1,3,1));   // orden : 11 01 11 01

    _mm_storeu_ps(x+i , vx);
    _mm_storeu_ps(y+i , vy);
}
}

int main(){

    int N = 1<<20;
    float *datos = new float[2*N];
    float *x1_basico = new float[N];
    float *y1_basico = new float[N];
    float *x2_SIMD = new float[N];
    float *y2_SIMD = new float[N];
    
    for(int i=0 ; i<N ; i++){
        
        datos[2*i] = i*0.5f;
        datos[2*i + 1] = i*2.0f;
        
    }

    auto inicio1 = std::chrono::high_resolution_clock::now();
    separarSecuencia(datos,x1_basico,y1_basico,N);
    auto fin1 = std::chrono::high_resolution_clock::now();
 
    auto inicio2 = std::chrono::high_resolution_clock::now();
    separarSecuenciasSIMD(datos,x2_SIMD,y2_SIMD,N);
    auto fin2 = std::chrono::high_resolution_clock::now();



    double tiempo1 = std::chrono::duration<double, std::milli>(fin1-inicio1).count();
    double tiempo2 = std::chrono::duration<double, std::milli>(fin2-inicio2).count();
    std::cout << "Tiempo 1 (Secuencial): " << tiempo1 << std::endl;
    std::cout << "Tiempo 2 (SIMD):       " << tiempo2 << std::endl;


    return 0;
}