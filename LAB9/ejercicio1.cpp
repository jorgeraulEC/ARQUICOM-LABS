#include <iostream>
#include <cstdlib> // Para rand() y srand()
#include<time.h>
#include<math.h>
#include <chrono>
#include <iomanip>
#include <immintrin.h>
using namespace std;


float serial(float *a , float *b , long N ){
    float resultado = 0;
    for(long i = 0;i<N ; i++){
        resultado = a[i] * b[i] + resultado;
    }
    return resultado;
}



void SIMD (float *a , float *b ,float *resultado, long N){

    __m128 acumulador = _mm_setzero_ps(); // arreglo lleno de 0s

for (long i = 0; i+3<N ; i = i+4){

    __m128 v1 =  _mm_loadu_ps(a + i);
    __m128 v2 = _mm_loadu_ps(b +i );
    __m128 producto = _mm_mul_ps(v1,v2);

    acumulador = _mm_add_ps(acumulador, producto);  
}

// Como en 128 son 4 float

float temporal[4];

_mm_storeu_ps(temporal, acumulador);

*resultado = temporal[0] +temporal[1] + temporal[2] + temporal[3];  
 }



void SIMD_256 (float *a , float *b ,float *resultado2, long N){

    __m256 acumulador2 = _mm256_setzero_ps(); // arreglo lleno de 0s

for (long i = 0; i+7<N ; i = i+8){

    __m256 v1 =  _mm256_loadu_ps(a + i);
    __m256 v2 = _mm256_loadu_ps(b +i );
    __m256 producto = _mm256_mul_ps(v1,v2);

    acumulador2 = _mm256_add_ps(acumulador2, producto);  
}

// Como en 128 son 4 float

float temporal[8];

_mm256_storeu_ps(temporal, acumulador2);

*resultado2 = temporal[0] +temporal[1] + temporal[2] + temporal[3] + temporal[4] +temporal[5] + temporal[6] + temporal[7];  


}

int main(){

    // asignar arreglos vacios y N

    const long N = 1 << 24;
    float *a = new float[N];
    float *b = new float[N];
    float resultado_final = 0.0f;
    float resultado_final2 = 0.0f;
    const float umbral = 1.0e8f;
    
    for (long i = 0; i<N ; i++){
        a[i] = i*1.0f;
        b[i] = i*1.0f; }

    auto inicio = std::chrono::high_resolution_clock::now();
    float rpta = serial(a , b , N );   
    auto fin = std::chrono::high_resolution_clock::now();
    double tiempoCpp = std::chrono::duration<double, std::milli>(fin - inicio).count();

    auto inicio2 = std::chrono::high_resolution_clock::now();
    SIMD (a , b ,&resultado_final, N);
    auto fin2 = std::chrono::high_resolution_clock::now();
    double tiempoSIMD = std::chrono::duration<double, std::milli>(fin2 - inicio2).count();


    auto inicio3 = std::chrono::high_resolution_clock::now();
    SIMD_256 (a , b ,&resultado_final2, N);
    auto fin3 = std::chrono::high_resolution_clock::now();
    double tiempoSIMD_256 = std::chrono::duration<double, std::milli>(fin3 - inicio3).count();


    if (std::fabs(rpta - resultado_final) < 1e-5f){
        cout << "Son iguales"<<endl; }
        else{
            cout << "no Son iguales"<<endl;
        }   
    
    
    std::cout << "XMM: "
                  << tiempoCpp << " ms | speedup = "
                  << tiempoCpp / tiempoSIMD << "x"
                  << "\n";


     if (resultado_final2 >= umbral && resultado_final >= umbral ){
        cout << "ESTA CORRECTO"<<endl; }
        else{
            cout << "no ESTA CORRECTO"<<endl;
        }   

    delete[] a;
    delete[] b;

return 0;
    
}
