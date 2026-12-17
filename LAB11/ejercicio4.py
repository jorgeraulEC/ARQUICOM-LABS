import hashlib
import os
import multiprocessing as mp
import threading
import asyncio
import time


def calcular_hash(datos: bytes) -> str:
    x = hashlib.md5(datos).hexdigest()
    return x


def generar_bloques(cantidad, tamano_mb):
    tamano_bytes = tamano_mb * 1024 * 1024
    # Crea una lista con los 16 bloques independientes de bytes
    bloques = []
    for i in range(cantidad):
        bloque = bytes([i % 256]) * tamano_bytes
        bloques.append(bloque)
    return bloques

# version serial
def ejecutar_serial(bloques):
    resultados = []
    for b in bloques:
        resultados.append(calcular_hash(b))
    t1 = time.perf_counter()
    return resultados

#version multiprocessing 
def ejecutar_multiprocessing(bloques):
    pool = mp.Pool(processes=mp.cpu_count())
    resultados = pool.map(calcular_hash,bloques)
    pool.close()
    pool.join()
    return resultados

# version threading
def thread_cpu(bloques,resultados, indice):
    resultados[indice]= calcular_hash(bloques[indice])

def ejecutar_threading(bloques):
    hilos = []
    resultados = [None]*len(bloques)
    for i in range(len(bloques)):
        hilo = threading.Thread(target=thread_cpu,args=(bloques,resultados,i))
        hilos.append(hilo)
        hilo.start()
    for hilo in hilos:
        hilo.join()
    return resultados

# version asincio
async def calcular_hash_async(n):
    return calcular_hash(n)


async def ejecutar_asyncio(bloques):
    lista_tareas = []
    for tarea in bloques:
        lista_tareas.append(calcular_hash_async(tarea))
    resultado = await asyncio.gather(*lista_tareas)
    return resultado


def ejecutar_asyncio_main(bloques):
    return asyncio.run(ejecutar_asyncio(bloques))


def medir(nombre, funcion, *args):
    inicio = time.perf_counter()
    resultado = funcion(*args)
    fin = time.perf_counter()
    tiempo = fin - inicio
    print(f"{nombre}: {tiempo:.4f}s")
    return resultado, tiempo

if __name__ == '__main__':
    cantidad = 16
    tmñ = 8
    tareas = generar_bloques(cantidad, tmñ)

    r0,t0 = medir("Serial", ejecutar_serial, tareas)
    r1,t1 = medir("Threading",ejecutar_threading,tareas)
    r2,t2 = medir("Multiprocessing", ejecutar_multiprocessing,tareas)
    r3,t3 = medir("AsyncIO", ejecutar_asyncio_main, tareas)



