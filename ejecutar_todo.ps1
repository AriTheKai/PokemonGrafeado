param(
  [string]$Datos = "datos_json",
  [string]$Origen = "villa_raiz"
)
$ErrorActionPreference = "Stop"
if (-not (Test-Path "grafos.exe")) {
  g++ -std=c++17 -O2 -Wall -Wextra -o grafos.exe src_cpp/main.cpp
}
New-Item -ItemType Directory -Force -Path "resultados" | Out-Null

function Ejecutar([string]$Salida, [string[]]$ArgsCli) {
  $cmdLine = "# comando: ./grafos " + ($ArgsCli -join " ")
  @($cmdLine) + (& .\grafos.exe @ArgsCli) | Set-Content -Path "resultados\$Salida" -Encoding UTF8
}

Ejecutar "resumen.txt"           @("resumen", "--datos", $Datos)
Ejecutar "componentes.txt"       @("componentes", "--datos", $Datos)
Ejecutar "fuertes.txt"           @("fuertes", "--datos", $Datos)
Ejecutar "criticos.txt"          @("criticos", "--datos", $Datos)
Ejecutar "caminos.txt"           @("caminos", "--datos", $Datos, "--origen", $Origen)
Ejecutar "estados.txt"           @("estados", "--datos", $Datos, "--origen", $Origen)
Ejecutar "estados_estricto.txt"  @("estados", "--datos", $Datos, "--origen", $Origen, "--estricto")
Ejecutar "orden_topologico.txt"  @("orden", "--datos", $Datos)
Ejecutar "viajante.txt"          @("viajante", "--datos", $Datos, "--origen", $Origen)
Ejecutar "viajante_estricto.txt" @("viajante", "--datos", $Datos, "--origen", $Origen, "--estricto")
Write-Host "Listo: los ficheros estan en resultados/"
