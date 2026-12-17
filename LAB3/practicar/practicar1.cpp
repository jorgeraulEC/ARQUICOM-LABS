// generar codigo para transladarlo a py

extern "C"
{
    long long funcion(int a, int b, int c)
    {
        return (long long)a*(long long)b+(long long)c;  // tiene que castearse long long porque sobre pasa la cantidad de bits cuando probamos en py
    }

}