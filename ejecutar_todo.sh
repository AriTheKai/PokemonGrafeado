#!/bin/bash
# Uso: ./ejecutar_todo.sh [carpeta_datos] [nodo_origen]
# Ejecuta todos los modos y guarda las salidas en resultados/ (cada fichero empieza con el comando usado).
set -e
DATOS=${1:-datos_json}
ORIGEN=${2:-villa_raiz}
make -s
mkdir -p resultados
ejecutar() {  # ejecutar <fichero_salida> <argumentos...>
    local salida="$1"; shift
    { echo "# comando: ./grafos $*"; ./grafos "$@"; } > "resultados/$salida"
}
ejecutar resumen.txt              resumen     --datos "$DATOS"
ejecutar componentes.txt          componentes --datos "$DATOS"
ejecutar fuertes.txt              fuertes     --datos "$DATOS"
ejecutar criticos.txt             criticos    --datos "$DATOS"
ejecutar caminos.txt              caminos     --datos "$DATOS" --origen "$ORIGEN"
ejecutar estados.txt              estados     --datos "$DATOS" --origen "$ORIGEN"
ejecutar estados_estricto.txt     estados     --datos "$DATOS" --origen "$ORIGEN" --estricto
ejecutar orden_topologico.txt     orden       --datos "$DATOS"
ejecutar viajante.txt             viajante    --datos "$DATOS" --origen "$ORIGEN"
ejecutar viajante_estricto.txt    viajante    --datos "$DATOS" --origen "$ORIGEN" --estricto
echo "Listo :D los ficheros están en la carpeta resultados/"
