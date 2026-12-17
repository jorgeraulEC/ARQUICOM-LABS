#include <immintrin.h>
#include <thread>
#include <vector>
#include <cstdint>
using namespace std;

// Funcion trabajador: cada hilo procesa su rango [inicio, fin) aplicando SIMD (AVX2)
void sumarCuadradoSIMD_bloque(int64_t* x, int64_t* y, long long inicio, long long fin, long long R)
{
    long long i = inicio;

    // Procesar de 4 en 4 enteros de 64 bits (registro AVX2 de 256 bits)
    for (; i + 3 < fin; i += 4)
    {
        __m256i a = _mm256_loadu_si256((__m256i*)&x[i]);
        __m256i suma = _mm256_setzero_si256();

        for (long long k = 0; k < R; k++)
        {
            __m256i factor = _mm256_set1_epi64x(k);       // definir la constante k en los 4 carriles
            __m256i b = _mm256_add_epi64(a, factor);      // x[i..i+3] + k
            __m256i c = _mm256_mul_epu32(b, b);           // elevar al cuadrado en 64 bits
            suma = _mm256_add_epi64(suma, c);             // acumular en suma
        }
        _mm256_storeu_si256((__m256i*)&y[i], suma);
    }

    // Cola escalar por si el bloque [inicio, fin) no es multiplo de 4
    for (; i < fin; i++)
    {
        int64_t suma = 0;
        for (long long k = 0; k < R; k++)
        {
            int64_t valor = x[i] + k;
            suma = suma + valor * valor;
        }
        y[i] = suma;
    }
}

// Funcion llamada desde Python (ctypes): reparte el arreglo en num_hilos con SIMD
extern "C" void suma_simd_paralela(int64_t* x, int64_t* y, long long N, long long R, int num_hilos)
{
    vector<thread> hilos;
    long long bloque = N / num_hilos;

    for (int i = 0; i < num_hilos; i++)
    {
        long long inicio = i * bloque;
        long long fin;
        if (i == num_hilos - 1)
        {
            fin = N;
        }
        else
        {
            fin = (i + 1) * bloque;
        }

        hilos.push_back(thread(sumarCuadradoSIMD_bloque, x, y, inicio, fin, R));
    }

    for (int i = 0; i < num_hilos; i++)
    {
        hilos[i].join();
    }
}
