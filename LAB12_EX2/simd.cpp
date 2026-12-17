#include <immintrin.h>
#include <cstdint>
#include <cmath>


extern "C" void sumaCuadradosSIMD(float * A, float* B, float* R,long long N, long long K) {
    
    long long i;     
    for (i = 0; i <= N - 8; i += 8) {
        __m256 a = _mm256_loadu_ps(&A[i]);
        __m256 b = _mm256_loadu_ps(&B[i]);
        __m256 suma = _mm256_setzero_ps();

        for (long long k = 0; k < K; k++) {
            __m256 cte1 = _mm256_set1_ps(0.5f);
            __m256 cte2 = _mm256_set1_ps(0.25f);

            __m256 resta = _mm256_sub_ps(a, b);     
            __m256 termino1 = _mm256_mul_ps(cte1, resta);
            __m256 termino2 = _mm256_mul_ps(cte2, a);
            
            a = _mm256_add_ps(termino1, termino2);
            }
    _mm256_storeu_ps(&R[i], a);
            }

for (; i < N; i++) {
     float x = A[i]; 
     float b = B[i]; 
     for (int j = 0; j< K; j++) 
     {
         x = 0.5f * std::fabs(x - b) + 0.25f * x; 
        }
         R[i] = x; 
        } 
    }