# PokemonGrafeado
Trabajo Final de Grafos para la asignatura de AED1 de la Universidad de Murcia# PokemonGrafeado
Trabajo Final de Grafos para la asignatura de AED1 de la Universidad de Murcia.
## Especificaciones
Núcleo en **C++ 17**, por lo que no tiene librerías.

## Compilar y Ejecutar
### Linux
``` 
make
./ejecutar_todo.sh #Ejecuta TODOS los experimentos y los guarda como .txt en resultados/
./grafos [opción]
```
### Windows
Se puede hacer de dos maneras:  
**g++**
```
g++ -std=c++17 -O2 -Wall -Wextra -o grafos.exe src_cpp/main.cpp
powershell -ExecutionPolicy Bypass -File .\ejecutar_todo.ps1
```
**Visual Studio**
```
cl /std:c++17 /O2 /EHsc /Fe:grafos.exe src_cpp\main.cpp
powershell -ExecutionPolicy Bypass -File .\ejecutar_todo.ps1
```
## Datasets 
Se encuentran en la carpeta _datos_json/_ y son 4 ficheros.

### Rutas.json
Estructura: id, nombre, tipo.  
Contiene los nodos del grafo y representan las rutas, ciudades y lugares de Hoenn.  

### Aristas.json
Estructura: origen, destino, peso, bidireccional, requisito.  
Describe las aristas existentes del grafo, donde:  
- Origen y Destino son nodos.
- Peso > 0
- Bidireccional = false -> Tiene un solo sentido.
- Requisito es opcional.
  
### Apariciones.json
Estrucutra: id, tipo, ruta  
Describe los pokemons que aparecen en cada nodo.

### Legendarios.json
Estructura: nombre, nodo, requiere_capturados, requiere_en_equipo, condicion_equipo, via_intercambio.  
Da la información de cada legendario a capturar, donde:  
- Requiere_en_equipo te da la lista (si la hay) de qué pokemon debes llevar en el equipo para que aparezca ese legendario.
- Condicion_equipo te indica (si hiciera falta) a qué nivel debes llevar a al menos un miembro de tu equipo.
- via_interambio te indica qué pokemon sólo se pueden conseguir mediante intercambio (no son de Zafiro Alfa).

## Decisiones de Modelado
- Un pokemon pedido en _requiere_equipo_ (Wailord o Relicanth) que aparece en algún nodo se convierte en un **bit**-> Cuando se llega a ese nodo se concede el bit y el legendario lo exige para poder ser capturado.
- Se añade un **objeto a recoger** por cada pokemon requerido, para que así _viajante_ y _orden_ planifiquen ir a por él.
- Los pokemon requeridos que no están en ningún nodo (Reshiram) se asumen **ya conseguidos** y con _estricto_ los legendarios que los necesitan están bloqueados.
- _condicion_equipo_ no se puede modelar en el mapa, por lo que sólo se avisa de ello.
- _requiere_capturados_ y los legendarios pedidos en equipo son **dependencias** de captura.

## Modos del Programa
### Resumen
Te dice el tamaño, tipos, componenetes y requisitos detectados.

### Caminos
REQUIERE _--origen X_, OPCIONAL _--destino Y_  
Muestra los saltos y costes mínimos utilizando los algoritmos BFS y Dijkstra.

### Componentes
Muestra las componentes conexas **sin sentidos** basándose en el recorrido en anchura.

### Fuertes
Muestra las componentes fuertemente conexas **con sentidos** basándose en dos BFS.

### Críticos
Muestra los puntos de articulación, es decir, el grafo sin sentidos y se basa en el algoritmo de Tarjan.

### Estados
REQUIERE _--origen X_  
Muestra el coste real a cada legendario con _requiere_en_equipo_ basándose en Dijkstra sobre (nodo, pokemon).

### Orden
Orden de captura válido y ciclos según Kahn y DFS.

### Viajante
REQUIERE _--origen X_  
Muestra el orden de captura más corto, la heurśtica, poda y DP basándose en FLOYD, búsqueda exhaustiva con poda y programación dinámica.

### Otras Opciones
- _--datos CARPETA_ -> Carpeta con Rutas.json, Aristas.json, Apariciones.json y Legendarios.json (por defecto: datos_json).
- _--origen ID_ -> Nodo de partida (id o nombre)
- _destino ID_-> Nodo destino (modo caminos)
- _estricto_-> Los Pokemon pedidos que no estan en ningun nodo **NO** se dan por conseguidos: los legendarios que dependen de ellos quedan bloqueados.
- _--mask N_-> Habilidades (bits) para filtrar aristas con "_requisito_"; estados empieza con N (por defecto 0)
- _rep N_-> Repeticiones para medir tiempos (por defecto 200)
- _max_exacto_-> Máximo de objetivos para la busqueda con poda (por defecto 12)
