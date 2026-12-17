#include <iostream>
#include <thread>
#include <chrono>
#include <ctime>
using namespace std;

double calcular_segundos(timespec ti, timespec tf)
{
    return (tf.tv_sec - ti.tv_sec) +
           (tf.tv_nsec - ti.tv_nsec) / 1000000000.0;
}


void fun1()
{
    for (int i = 0; i < 5; i++)
    {
        this_thread::sleep_for(chrono::seconds(1));
        cout << "fun1 iteración " << i << endl;
    }
}


void fun2()
{
    for (int i = 0; i < 5; i++)
    {
        this_thread::sleep_for(chrono::seconds(1));
        cout << "fun2 iteración " << i << endl;
    }
}

int main()
{
    timespec ti, tf;   // los tiempos

    clock_gettime(CLOCK_REALTIME, &ti);

    thread h1(fun1);      
    thread h2(fun2);

    h1.join();            // al final unir los hilos para que trabajen juntos 
    h2.join();

    clock_gettime(CLOCK_REALTIME, &tf);

    cout << "Tiempo total: " << calcular_segundos(ti, tf) << " segundos" << endl;

    return 0;
}
