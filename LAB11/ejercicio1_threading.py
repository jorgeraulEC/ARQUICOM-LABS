import time
import asyncio
import threading
import requests
import multiprocessing as mp



def trabajo_cpu(n):
    acc = 0
    for i in range(n):
        acc = acc + ((i * i + 3 * i + 7) % 97)
        acc = acc ^ ((acc << 3) & 0xFFFFFFFF)
        acc = acc & 0xFFFFFFFF
    return acc

# version serial
def serial(tareas):
    resultados = []     #Se guarda en una lista pq paralelo usa varios trabajos a la vez , no solo unico
    for d in tareas:
        resultados.append(trabajo_cpu(d))    # se crea una lista con la cantidad de tareas
    return  resultados


# version multiprocesing (solamente es un bloque de codigo) y es el que realmente tiene un buen speedup en CPU-BOUND en py
def multiprocessing(tareas):       
    # con el comando siguiente usamos los procesos respecto a los nucleos del CPU
    with mp.Pool(processes= mp.cpu_count()) as pool:
        resultados = pool.map(trabajo_cpu, tareas)
    return resultados


# version threading  (2 bloques de codigo)
def thread_cpu(tareas , resultados , indice):
    resultados[indice] = trabajo_cpu(tareas[indice])

def ejecutar_thr(tareas):
    hilos = []
    resultados = [None]*len(tareas)
    for i in range(len(tareas)):
        hilo = threading.Thread(target = thread_cpu , args=(tareas, resultados,i))
        hilos .append(hilo)
        hilo.start()
    for hilo in hilos:
        hilo.join()
    return resultados

# version con asyncio (3 bloques)

async def trabajo_cpu_async(n):
    return trabajo_cpu(n)

async def main_async(tareas):
    lista_tareas=[]
    for tarea in tareas:
        lista_tareas.append(trabajo_cpu_async(tarea))
    resultado = await asyncio.gather(*lista_tareas)
    return resultado

def ejecutar_asyncio_main(tareas):
    return asyncio.run(main_async(tareas))


# funcion para medir el tiempo de manera instantenea
def medir(nombre, funcion, *args):
    inicio = time.perf_counter()
    resultado = funcion(*args)
    fin = time.perf_counter()
    tiempo = fin - inicio
    print(f"{nombre}: {tiempo:.4f}s")
    return resultado, tiempo


if __name__ == '__main__':
    workers = mp.cpu_count()
    n= 1_000_000
    tareas=[]
    for i in range(workers):
        tareas.append(n)

    r0,t0 = medir("Serial", serial, tareas)
    r1,t1 = medir("Threading",ejecutar_thr,tareas)
    r2,t2 = medir("Multiprocessing", multiprocessing,tareas)
    r3,t3 = medir("AsyncIO", ejecutar_asyncio_main, tareas)





    
















