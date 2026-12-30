# KOBLACK PRODUCE - Etapa 1 (v0.1)

## Opcion A: compilar en la nube (sin instalar nada)
1. Crea un repositorio en GitHub y sube TODO el contenido de esta carpeta, incluida `.github`
   (con GitHub Desktop es lo mas facil).
2. Pestaña Actions > "Compilar Windows" > Run workflow.
3. Al terminar en verde, descarga el artefacto KOBLACK-SETUP: dentro esta el instalador.
Si falla, copia el texto del error y envialo para corregirlo.

## Opcion B: compilar en tu PC
Instala Visual Studio 2022 ("Desarrollo para el escritorio con C++"), CMake, Git e Inno Setup 6.

    cmake -B build -A x64
    cmake --build build --config Release --parallel
    "C:\Program Files (x86)\Inno Setup 6\ISCC.exe" Installer\koblack.iss

El instalador queda en Installer\Output.

## FL Studio
Instala, abre Options > Manage plugins > Find installed plugins y busca KOBLACK PRODUCE (efecto).
Ponlo en una pista del Mixer. MIDI: CC 20 a 29 mueven las 10 perillas en orden.

## Notas
- KEY transpone en semitonos desde C y se suma a PITCH.
- BPM sigue a FL Studio; la perilla se usa si no hay tempo del host. El delay es de corchea con puntillo.
- JUCE tiene su propia licencia: revisala antes de vender el plugin.

## Pendiente
2: diseño completo de la imagen y efectos avanzados. 3: 500 presets y gestor.
4: samples, drums, MIDI y exportacion. 5: texturas procedurales. 6: IA online.
