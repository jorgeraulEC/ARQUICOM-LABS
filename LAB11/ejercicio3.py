import requests
import multiprocessing as mp
import time
import math
import threading
import asyncio


def descargar_url(tareas):
    url, host, ruta, puerto, usar_ssl = tareas
    respuesta = requests.get(url, timeout=10)
    return len(respuesta.content)

# version serial
def ejecutar_serial(lista_tareas):
    resultados = []
    for tarea in lista_tareas:
        resultados.append(descargar_url(tarea))
    return resultados

# version multiprocessing
def multiprocessing(lista_tareas):       
    with mp.Pool(processes= mp.cpu_count()) as pool:
        resultados = pool.map(descargar_url, lista_tareas)
    return resultados



# version threading 
def thread_cpu(lista_tareas,resultados, indice):
    resultados[indice]= descargar_url(lista_tareas[indice])

def ejecutar_threading(lista_tareas):
    hilos = []
    resultados = [None]*len(lista_tareas)
    for i in range(len(lista_tareas)):
        hilo = threading.Thread(target=thread_cpu,args=(lista_tareas,resultados,i))
        hilos.append(hilo)
        hilo.start()
    for hilo in hilos:
        hilo.join()
    return resultados

# version en synIO
async def descargar_url_async(tarea):
    url, host, ruta, puerto, usar_ssl = tarea
    try:
        # Requerimiento explícito: asyncio.open_connection(host, puerto, ssl=usar_ssl)
        lector, escritor = await asyncio.open_connection(host, puerto, ssl=usar_ssl)

        # Construcción manual de la solicitud HTTP/1.1
        peticion = (
            f"GET {ruta} HTTP/1.1\r\n"
            f"Host: {host}\r\n"
            f"User-Agent: Mozilla/5.0\r\n"
            f"Connection: close\r\n\r\n"
        )
        escritor.write(peticion.encode("utf-8"))
        await escritor.drain()

        # Lectura asíncrona no bloqueante de todos los bytes recibidos
        contenido = await lector.read()
        escritor.close()
        await escritor.wait_closed()
        return len(contenido)
    except Exception:
        return 0

    

async def ejecutar_asyncio(lista_tareas):
    lista_tareas1 = []
    for tarea in lista_tareas:
        lista_tareas1.append(descargar_url_async(tarea))
    resultado = await asyncio.gather(*lista_tareas1)
    return resultado


def ejecutar_asyncio_main(lista_tareas):
    return asyncio.run(ejecutar_asyncio(lista_tareas))


def medir(nombre, funcion, *args):
    inicio = time.perf_counter()
    resultado = funcion(*args)
    fin = time.perf_counter()
    tiempo = fin - inicio
    print(f"{nombre}: {tiempo:.4f}s")
    return resultado, tiempo

if __name__ == "__main__":
    # Inciso 3: Lista de tareas
    tareas = [
        ("https://example.com/", "example.com", "/", 443, True),
        ("https://www.python.org/", "www.python.org", "/", 443, True),
        ("https://www.wikipedia.org/", "www.wikipedia.org", "/", 443, True),
        ("https://www.iana.org/domains/reserved", "www.iana.org", "/domains/reserved", 443, True)
    ] * 10

    print(f"Iniciando evaluación de {len(tareas)} descargas HTTP...\n")

    r_sec, t_sec = medir("Serial", ejecutar_serial, tareas)
    r_th,  t_th  = medir("Threading", ejecutar_threading, tareas)
    r_asy, t_asy = medir("AsyncIO", ejecutar_asyncio_main, tareas)
    r_mp,  t_mp  = medir("Multiprocessing", multiprocessing, tareas)

    print("\n" + "=" * 60)
    print(f"{'Modalidad':<18} {'Tiempo (s)':<12} {'Speedup':<12}")
    print("=" * 60)
    print(f"{'Serial':<18} {t_sec:<12.4f} {'1.00x':<12}")
    print(f"{'Threading':<18} {t_th:<12.4f} {f'{t_sec/t_th:.2f}x':<12}")
    print(f"{'AsyncIO':<18} {t_asy:<12.4f} {f'{t_sec/t_asy:.2f}x':<12}")
    print(f"{'Multiprocessing':<18} {t_mp:<12.4f} {f'{t_sec/t_mp:.2f}x':<12}")
    print("=" * 60)