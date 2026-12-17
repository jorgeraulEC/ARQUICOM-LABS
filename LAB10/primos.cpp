#include <iostream>
#include <vector>
#include <thread>
#include <ctime>
#include <cstdlib>
using namespace std;

struct ThreadInfo   // todos los parametros que tendra el hilo , tanto inicio , fin , contador y segundos
{
    int id;
    long long start;
    long long end;
    long long count;
    double seconds;
};


// calcular los segundos

double calcular_segundos(timespec ti , timespec tf){
    
    return (tf.tv_sec - ti.tv_sec) +
           (tf.tv_nsec - ti.tv_nsec) / 1000000000.0;
}


// funcion para verificar si es primo 

bool es_primo (long long n){

    //estos 3 casos devolveran falso ya que no seran primos

    if(n<2){
        return false;
    }

    if (n==2){
        return false;
    }

    if(n%2==0){
        return false;
    }

    for(long long d = 3 ; d <= n/d ; d+=2){
        if (n % d == 0)
        {
            return false;
        }
    }
    return true;
}


// contar los primos secuencial 

long long contar_primos_secuencial(long long N){
    long long total = 0;

    for(long long i = 1; i<=N; i++){
        if(es_primo(i)){
           total++; 
        }
    }

    return total;
}


// Instrucciones de los hilos 

void contar_primos_parte(ThreadInfo* info){

    // definir los tiempos
    timespec ti, tf;
    clock_gettime(CLOCK_REALTIME, &ti);

    long long total = 0;

    for(long long i = info->start ; i<= info-> end ; i++){

        if (es_primo(i)){
            total++;
        }
    }

    clock_gettime(CLOCK_REALTIME, &tf);

    info->count = total;
    info-> seconds = calcular_segundos(ti, tf);

     cout << "Hilo " << info->id
         << " rango [" << info->start << ", " << info->end << "]"
         << " terminó en " << info->seconds << " segundos" << endl;

}


// hilos paralelo

long long contar_primos_paralelo(long long N , int num_hilos){

    vector<thread> hilos;
    vector<ThreadInfo> info(num_hilos);

    hilos.reserve(num_hilos);

    long long bloque = N / num_hilos;

    for (int i = 0; i < num_hilos; i++)
    {
        info[i].id = i;
        info[i].start = i * bloque + 1;

        if (i == num_hilos - 1)
        {
            info[i].end = N;
        }
        else
        {
            info[i].end = (i + 1) * bloque;
        }

        info[i].count = 0;
        info[i].seconds = 0.0;

        hilos.push_back(thread(contar_primos_parte, &info[i]));
    }

    for (int i = 0; i < num_hilos; i++)
    {
        hilos[i].join();
    }

    long long total = 0;

    for (int i = 0; i < num_hilos; i++)
    {
        total += info[i].count;
    }

    return total;
}



int main(int argc, char* argv[]){

    long long N = 5000000;
    int num_hilos = 4;


    // argumentos

     if (argc >= 2)
    {
        N = atoll(argv[1]);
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
        num_hilos = (int)N;
    }

    timespec ti, tf;

     clock_gettime(CLOCK_REALTIME, &ti);
    long long total_sec = contar_primos_secuencial(N);
    clock_gettime(CLOCK_REALTIME, &tf);
    double tiempo_sec = calcular_segundos(ti, tf);

    clock_gettime(CLOCK_REALTIME, &ti);
    long long total_par = contar_primos_paralelo(N, num_hilos);
    clock_gettime(CLOCK_REALTIME, &tf);
    double tiempo_par = calcular_segundos(ti, tf);

    cout << endl;
    cout << "N: " << N << endl;
    cout << "Hilos: " << num_hilos << endl;
    cout << "Primos secuencial: " << total_sec << endl;
    cout << "Tiempo secuencial: " << tiempo_sec << " segundos" << endl;
    cout << "Primos paralelo: " << total_par << endl;
    cout << "Tiempo paralelo: " << tiempo_par << " segundos" << endl;
    cout << "Speedup: " << tiempo_sec / tiempo_par << endl;

    return 0;


}