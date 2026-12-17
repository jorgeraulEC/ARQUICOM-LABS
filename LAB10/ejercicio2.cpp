#include <iostream>
#include <vector>
#include <thread>
#include <ctime>
#include <cstdlib>
#include <math.h>

using namespace std;

struct ThreadInfo
{
    int id;
    int start;
    int end;
    const vector<double>* v1;
    vector<double>* v2;
};

double calcular_segundos(timespec ti, timespec tf)
{
    return (tf.tv_sec - ti.tv_sec) +
           (tf.tv_nsec - ti.tv_nsec) / 1000000000.0;
}

void inicializar_vector(vector<double>& v)
{
    for (long long i = 0; i < (int)v.size(); i++)
    {
        v[i] = (double)i;
    }
}

void suma_secuencial(const vector<double>& v1,
                     vector<double>& v2)
{
    for (long long i = 0; i < (int)v1.size(); i++)
    {
       v2[i] = sin(v1[i]) + cos(v1[i]) + sqrt(v1[i]);
    }
}


void sumar_parte(ThreadInfo* info)
{
    for (int i = info->start; i < info->end; i++)
    {
        (*info->v2)[i] = sin((*info->v1)[i]) + cos((*info->v1)[i]) + sqrt((*info->v1)[i]);
    }

}

void suma_paralela(const vector<double>& v1,
                   vector<double>& v2,
                   int num_hilos)
{
    vector<thread> hilos;
    vector<ThreadInfo> info(num_hilos);

    hilos.reserve(num_hilos);

    int N = (int)v1.size();
    int bloque = N / num_hilos;

    for (int i = 0; i < num_hilos; i++)
    {
        info[i].id = i;
        info[i].start = i * bloque;

        if (i == num_hilos - 1)
        {
            info[i].end = N;
        }
        else
        {
            info[i].end = (i + 1) * bloque;
        }

        info[i].v1 = &v1;
        info[i].v2 = &v2;

        hilos.push_back(thread(sumar_parte, &info[i]));
    }

    for (int i = 0; i < num_hilos; i++)
    {
        hilos[i].join();
    }
}


int main(int argc, char* argv[]){

    long long  N = 5000000;
    int num_hilos = 4;

    if (argc >= 2)
    {
        N = atoi(argv[1]);
    }

    if (argc >= 3)
    {
        num_hilos = atoi(argv[2]);
    }


    if (N < 1 || num_hilos < 1)
    {
        cout << "Uso: " << argv[0] << " <N> <num_hilos>" << endl;
        return 1;
    }

    if (num_hilos > N)
    {
        num_hilos = N;
    }

    vector<double> v1(N);
    vector<double> v2_sec(N);
    vector<double> v2_par(N);

    inicializar_vector(v1);
    timespec ti, tf;


    clock_gettime(CLOCK_REALTIME, &ti);     
    suma_secuencial(v1,v2_sec);
    clock_gettime(CLOCK_REALTIME, &tf);
    double tiempo_sec = calcular_segundos(ti, tf);


    clock_gettime(CLOCK_REALTIME, &ti);
    suma_paralela(v1, v2_par, num_hilos);
    clock_gettime(CLOCK_REALTIME, &tf);
    double tiempo_par = calcular_segundos(ti, tf);

    cout << endl;
    cout << "N: " << N << endl;
    cout << "Hilos: " << num_hilos << endl;
    cout << "Resultado secuencial v2: " << v2_sec[N-1] << endl;
    cout << "Resultado paralelo v2: " << v2_par[N-1] << endl;
    cout << "Tiempo secuencial: " << tiempo_sec << " segundos" << endl;
    cout << "Tiempo paralelo: " << tiempo_par << " segundos" << endl;
    cout << "Speedup: " << tiempo_sec / tiempo_par << endl;

    return 0;

}

