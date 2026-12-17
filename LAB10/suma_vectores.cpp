#include <iostream>
#include <vector>
#include <thread>
#include <ctime>
#include <cstdlib>
using namespace std;

struct ThreadInfo{

    int id;
    int start;
    int end;
    const vector<float>* v1;
    const vector<float>* v2;
    vector<float>* v3;
    double seconds;
};

double calcular_segundos(timespec ti, timespec tf)
{
    return (tf.tv_sec - ti.tv_sec) +
           (tf.tv_nsec - ti.tv_nsec) / 1000000000.0;
}


// el argumento a pasar sera v1 o v2 para poder asi llenar el vector
void inicializar_vector (vector<float>& v){
    for (int i = 0; i < (int)v.size(); i++)
    {
        v[i] = (float)i;
    }
}

void suma_secuencial(const vector<float>& v1,
                     const vector<float>& v2,
                     vector<float>& v3)
{
    for (int i = 0; i < (int)v1.size(); i++)
    {
        v3[i] = v1[i] + v2[i];
    }
}


void sumar_parte(ThreadInfo* info)
{
    timespec ti, tf;
    clock_gettime(CLOCK_REALTIME, &ti);

    for (int i = info->start; i < info->end; i++)
    {
        (*info->v3)[i] = (*info->v1)[i] + (*info->v2)[i];
    }

    clock_gettime(CLOCK_REALTIME, &tf);

    info->seconds = calcular_segundos(ti, tf);

    cout << "Hilo " << info->id
         << " rango [" << info->start << ", " << info->end << ")"
         << " terminó en " << info->seconds << " segundos" << endl;
}



void suma_paralela(const vector<float>& v1,
                   const vector<float>& v2,
                   vector<float>& v3,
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
        info[i].v3 = &v3;
        info[i].seconds = 0.0;

        hilos.push_back(thread(sumar_parte, &info[i]));
    }

    for (int i = 0; i < num_hilos; i++)
    {
        hilos[i].join();
    }
}

bool verificar_resultado(const vector<float>& a,
                         const vector<float>& b)
{
    for (int i = 0; i < (int)a.size(); i++)
    {
        if (a[i] != b[i])
        {
            return false;
        }
    }

    return true;
}

int main(int argc, char* argv[])
{
    int N = 50000000;
    int num_hilos = 4;

    if (argc >= 2)
    {
        N = atoi(argv[1]);
    }

    if (argc >= 3)
    {
        num_hilos = atoi(argv[2]);
    }


    // seguridad

    if (N < 1 || num_hilos < 1)
    {
        cout << "Uso: " << argv[0] << " <N> <num_hilos>" << endl;
        return 1;
    }

    if (num_hilos > N)
    {
        num_hilos = N;
    }

    vector<float> v1(N);
    vector<float> v2(N);
    vector<float> v3_sec(N);
    vector<float> v3_par(N);

    inicializar_vector(v1);
    inicializar_vector(v2);

    timespec ti, tf;

    clock_gettime(CLOCK_REALTIME, &ti);
    suma_secuencial(v1, v2, v3_sec);
    clock_gettime(CLOCK_REALTIME, &tf);
    double tiempo_sec = calcular_segundos(ti, tf);
    
    clock_gettime(CLOCK_REALTIME, &ti);
    suma_paralela(v1, v2, v3_par, num_hilos);
    clock_gettime(CLOCK_REALTIME, &tf);
    double tiempo_par = calcular_segundos(ti, tf);


    cout << endl;
    cout << "N: " << N << endl;
    cout << "Hilos: " << num_hilos << endl;
    cout << "Resultado secuencial v3[N-1]: " << v3_sec[N - 1] << endl;
    cout << "Resultado paralelo v3[N-1]: " << v3_par[N - 1] << endl;
    cout << "Resultados equivalentes: "
         << (verificar_resultado(v3_sec, v3_par) ? "sí" : "no") << endl;
    cout << "Tiempo secuencial: " << tiempo_sec << " segundos" << endl;
    cout << "Tiempo paralelo: " << tiempo_par << " segundos" << endl;
    cout << "Speedup: " << tiempo_sec / tiempo_par << endl;

    return 0;

}
