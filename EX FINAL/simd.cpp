#include <immintrin.h>
#include <cstdint>

extern "C" void sumaCuadradosSIMD(int64_t *x, int64_t *y, long long N , long long R) {
  // tiene que ser long long debido a que son 8 bytes con signos 

    long i = 0;
    for (; i + 3 < N; i += 4)
    {
        __m256i a = _mm256_loadu_si256((__m256i*)&x[i]);    // es la forma de poner el argumento cuando es un entero
        __m256i suma = _mm256_setzero_si256();  // definir arreglo en 0
        long k = 0;

        for (; k< R; k +=1){ 
        __m256i factor = _mm256_set1_epi64x(k);         // definir la constante K
        __m256i b = _mm256_add_epi64(a, factor);        // se suma x[i] + k  
        __m256i c = _mm256_mul_epu32(b, b);            // se opera el cuadrado
        suma = _mm256_add_epi64(suma, c);
         }
         _mm256_storeu_si256((__m256i*)&y[i], suma);
    }

    // por si no es multiplo de 4
    for (; i<N ; i++){
        int64_t suma = 0;
        for (long long k = 0; k<R ; k++){
            int64_t valor = x[i] + k;
            suma = suma + valor*valor;
        }
        y[i] = suma;
    

     }  }