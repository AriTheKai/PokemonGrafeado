# PokemonGrafeado
Trabajo Final de Grafos para la asignatura de AED1 de la Universidad de Murcia# PokemonGrafeado
Trabajo Final de Grafos para la asignatura de AED1 de la Universidad de Murcia.
## Especificaciones
Núcleo en **C++ 17**, por lo que no tiene librerías.
## Compilar y Ejecutar
``` 
make
./ejecutar_todo.sh #Ejecuta TODOS los experimentos y los guarda como .txt en resultados/
./grafos [opción]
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

 
