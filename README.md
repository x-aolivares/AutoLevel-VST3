# Shapes — AutoLevel

Bundle **Shapes** · *"Sound, Shapes & Style"* · Componente: **AutoLevel** (VST3)

Plugin de nivel automático para Cubase 15 Pro (VST3). Fase actual: **fase 2 (medición LUFS/RMS en pantalla, sin ajuste automático)**.

## Instalación

Para instalar o actualizar al **último release** directamente en `C:\Program Files\Common Files\VST3\AutoLevel.vst3` (sin bajar ni recorrer el instalador `.exe`), ejecuta en Git Bash:

```bash
bash <(curl -fsSL --ssl-no-revoke https://raw.githubusercontent.com/x-aolivares/shapes-plugins/master/install.sh)
```

Eso consulta el último release publicado en GitHub (`x-aolivares/shapes-plugins`), descarga `Shapes-AutoLevel-Windows-x64-VST3.zip`, extrae `AutoLevel.vst3`, lo instala en la carpeta estándar de VST3 (pidiendo UAC solo si hace falta) y verifica el binario. Si Cubase está abierto, avisa para que lo reinicies y recargues el plugin.

Opciones útiles (también funciona en local con `./install.sh`):

```bash
./install.sh --tag v0.5.3                 # instalar una versión específica
./install.sh --dir "C:\ruta\a\VST3"       # instalar en otra carpeta VST3
./install.sh --dry-run                    # comprobar release y URL sin tocar nada
```

Variables opcionales: `SHAPES_REPO` (alias `AUTOLEVEL_REPO`), `AUTOLEVEL_VST3_DIR`, `GH_TOKEN` / `GITHUB_TOKEN` (evita rate-limit de la API de GitHub).

*(Alternativa manual: en GitHub Releases también se siguen publicando `Shapes-Setup-<versión>.exe` y `Shapes-AutoLevel-Windows-x64-VST3.zip`.)*

## Objetivo

Medir el volumen de la señal y aplicar **solo ganancia** hasta llegar a un objetivo, para comparar cadenas con/sin plugins sin que el volumen engañe.

## Reglas no negociables

- Única operación sobre audio: `muestraSalida = muestraEntrada * gananciaLineal`.
- La misma ganancia positiva se aplica a todos los canales (sin cambios de polaridad, paneo ni imagen estéreo).
- Sin EQ, compresor, limitador, saturación, dithering ni oversampling en la ruta de audio.
- Latencia cero (`getTailLengthSeconds() == 0`, sin lookahead).
- Los filtros de medición (ponderación K) trabajan sobre una **copia** de la señal, nunca sobre la que sale.
- Con bypass o con ganancia de 0 dB, la salida es idéntica a la entrada (camino de identidad).
- Hilo de audio: sin reservas de memoria, sin locks, sin acceso a disco.

## Estructura

```
plugins/AutoLevel/          # código del plugin AutoLevel (CMakeLists.txt, src/, tests/, tools/)
shared/                     # assets y diseño compartidos del bundle (ui/assets/, design/, docs/)
installer/                  # instalador del bundle Shapes (Shapes.iss)
  src/
    PluginProcessor.h/.cpp   # Host/JUCE, parámetros, processBlock
    PluginEditor.h/.cpp      # UI provisional (fase 1). UI final tras aprobar boceto.
    dsp/
      GainProcessor.h        # Ganancia lineal uniforme (fase 1)
      LevelMeter.h           # (fase 2) LUFS/RMS sobre copia
      GainComputer.h         # (fase 3) objetivo - medido, límite, hold en silencio
      Smoothing.h            # (fase 3) rampa muestra a muestra
```

## Fase 1 (actual)

- Parámetro `Ganancia` de -24 a +24 dB.
- Aplicación uniforme por canal, muestra a muestra.
- 0 dB = camino de identidad (no se tocan las muestras).
- Editor provisional mínimo (solo para probar). **No es el diseño final.**

### Prueba de aceptación fase 1

1. **Null test**: con 0 dB (y en bypass del host), restar entrada y salida da silencio.
2. **Ganancia pura**: con ganancia fija, compensar la salida con la ganancia inversa anula la entrada (salvo error de redondeo).

## Decisiones aprobadas (boceto)

- Boceto aprobado con **barra horizontal** para la ganancia (no aguja).
- **Fijar**: congela la ganancia aplicada y sigue midiendo/mostrando; luz de estado encendida.
- **Velocidades** (constantes configurables): Lenta = 5 s, Media = 3 s, Rápida = 1 s.
- Medidores de entrada/salida muestran la **unidad elegida** (LUFS o RMS). El **pico en dBFS** se muestra aparte.
- Ejemplo de referencia: entrada -18.2 (LUFS/RMS) y objetivo -15.0 => ganancia +3.2 dB.

## Roadmap

1. **Fase 1**: ganancia manual + null test. *(actual)*
2. **Fase 2**: medición LUFS (ITU-R BS.1770, short-term 3 s, p. ej. libebur128) y RMS (ventana 3 s) sobre copia de la señal.
3. **Fase 3**: ajuste automático (`gananciaDb = objetivo - nivelMedido`, limitado a ±máx), suavizado muestra a muestra, hold bajo -60 / silencio, aviso de pico > 0 dBFS (solo aviso, sin limitar).
4. **Fase 4**: interfaz final (según boceto aprobado).

## Compilación (Windows / CMake)

Requiere JUCE instalado localmente (o deja que CMake lo descargue con FetchContent).

```powershell
cmake -S plugins/AutoLevel -B build -DJUCE_DIR=C:/ruta/a/JUCE
cmake --build build --config Release
```

El formato generado es VST3. Puedes activar `COPY_PLUGIN_AFTER_BUILD` o usar el instalador del bundle Shapes (`installer/Shapes.iss`).

## Licencia

Este proyecto se distribuye bajo **GPL-3.0** (ver `LICENSE`). JUCE se usa bajo su opción GPLv3; al distribuir binarios debes cumplir los términos de la GPL (incluida la disponibilidad del código fuente correspondiente). libebur128 (fase 2) también requiere revisión de licencia.
