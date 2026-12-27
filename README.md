# ORD REVERSE X  (ORD MUSIC)

Plugin VST3 de efectos Reverse / Ghost / Reverb / Delay / Distortion.

## Obtener el .vst3 para Windows

Opcion A, sin instalar nada (GitHub):
1. Crea un repositorio en github.com y sube TODO el contenido de esta carpeta, incluida `.github`.
2. Pestana **Actions** > "Compilar VST3 Windows" (arranca al subir).
3. Al terminar, descarga el artefacto `ORD-REVERSE-X-VST3-Windows`.

Opcion B, en tu PC: instala Visual Studio 2022 ("Desarrollo para escritorio con C++"), CMake y Git, y ejecuta:

    cmake -S . -B build -A x64
    cmake --build build --config Release

## Instalar en Ableton Live 12
Copia la carpeta `ORD REVERSE X.vst3` en `C:\Program Files\Common Files\VST3\`.
En Live: Preferencias > Plug-Ins > activa VST3 > Rescan. Ponlo en una pista de audio.

## Uso
- **REC** graba lo que entra (max. 30 s); pulsa otra vez para detener. La pista debe estar sonando.
- **ARM** espera: la grabacion empieza sola cuando la senal supera el Threshold.
- **AUTO REVERSE** encendido: procesa al detener y al mover perillas. Apagado: boton PROCESAR.
- **PLAY** escucha el resultado. Una nota MIDI enviada al plugin tambien lo dispara.
- Arrastra la onda o el boton **WAV** a una pista de audio; un clic en WAV lo guarda en una carpeta.
- **RESULTADO / ORIGINAL** cambia lo que muestra la onda.
- Pulsa **REVERSE >, REVERB >, DELAY >** para los controles avanzados.
- Pulsa **GHOST EFFECT** (bajo el titulo) para activar Ghost.
- **WET / DRY** al 100 %: solo el efecto. Al 50 %: la subida invertida seguida del sonido original.

## Notas
- El fragmento grabado se guarda dentro del proyecto de Ableton.
- JUCE 9.0.7 tiene licencia doble (AGPLv3 o comercial). Antes de vender o distribuir
  el plugin, revisa en juce.com cual te corresponde.
