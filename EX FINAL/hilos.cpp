#include <thread>
#include <vector>
#include <cstdint>
using namespace std;

// funcion trabajador  (el que hace el calculo)

void sumarCuadrado(int64_t* x,int64_t* y,int inicio,int fin,int R){

    for (long i = inicio; i<fin ; i++){
        int64_t suma = 0;
        for(long k = 0 ; k<R ; k++){
            int64_t valor = x[i] + k;
            suma = suma + valor*valor;
        }
        y[i] = suma;
    }
}

// funcion thread  (sin struct)
extern "C" void suma_paralela(int64_t* x,int64_t* y, int R , int N , int num_hilos )
{
    vector<thread> hilos;
    int bloque = N / num_hilos;

    for (int i = 0; i < num_hilos; i++)
    {
        int inicio = i * bloque;
        int fin;
        if (i == num_hilos - 1)
        {
             fin = N;
        }
        else
        {
             fin = (i + 1) * bloque;
        }

        hilos.push_back(thread(sumarCuadrado , x , y , inicio , fin , R));    
    }

    for (int i = 0; i < num_hilos; i++)
    {
        hilos[i].join();
    }
}