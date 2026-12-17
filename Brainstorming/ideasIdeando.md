# IDEAS PARA LA INFORMACIÓN
Principalmente enlaces a cosos \\
Guia del juego-> https://www.wikidex.net/wiki/Gu%C3%ADa_de_Pok%C3%A9mon_Rub%C3%AD_Omega_y_Pok%C3%A9mon_Zafiro_Alfa
Mapa con pokemons -> http://www.40k.zombiecrisis.org/map-hoenn.png
Bases de datos y mapa -> https://www.serebii.net/pokearth/hoenn/index.shtml
Base de datos de rutas-> https://www.wikidex.net/wiki/Categor%C3%ADa:Rutas_de_Hoenn  https://pokemon.fandom.com/es/wiki/Categor%C3%ADa:Rutas_de_Hoenn  https://pokemaster.es/localizacion/hoenn/

# Enfoque de la práctica

**Tomando de partida el mapa de Hoenn, encuentra la ruta más corta para capturar los legendarios**

## Nodos existentes
Se pueden distinguir 3 nodos:
- Ruta -> De la 101 a la 134
- Poblaciones -> Ciudades y pueblos
- Objetivo -> Sólo aparecen dónde están los legendarios.

Hay que tener en cuenta que se obvian las cuevas o lugares específicos, por ejemplo, _Registeel_ no estaría en la Tumba Antigua sino en la Ruta 120. Otra opción es que cada lugar específico sea un **nodo hoja** de la ruta, y así se pueden poner requisitos de las MO.

## Aristas y pesos
Las aristas salen del propio mapa (ver enlace arriba) pero además habría que añadir aristas para cuando desbloquees la MO de vuelo (llamadas ahora "Aristas de Vuelo"). 

Para los pesos se pueden poner valores base como:
- Entre localizaciones -> 3-5 dependiendo de la distancia
- Rutas marítimas -> 5-8 dependiendo de la distancia
- Aristas de Vuelo -> 1-2

## Otras dependencias
### Restricciones de Equipo
Hay que tener en cuenta que a la hora de capturar un legendario hay veces ue se necesita un equipo conreto o haber capturado a un pokemon antes. De esta manera:
- Raikou, Entei y Suicune -> Necesitan a Oh-Ho
- Regirock, Regice y Registeel -> Necesitan a Relicanth y Wailord
- Regigigas -> Necesita a Regirock, Regice y Registeel
- Dialga y Palkia -> Necesitan a Uxie, Mesprot y Azelf
- Giratina -> Necesita a Dialga y Palkia
- Thundurus y Tornadus -> Necesitan un Castform
- Landorus -> Thundurus y Tornadus
- Zekrom -> Necesitan a un pokemon cualquiera de nivel 100 en el equipo
- Kyurem -> Necesita a Zekrom y Reshiram en el equipo -> RESHIRAM POR INTERCAMBIO
  
