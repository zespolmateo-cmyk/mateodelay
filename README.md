# Mateo Delay

Stereofoniczny delay VST3 (Windows 64-bit) wzorowany na digilogue BlueDelay, w nowoczesnej skórce Mateo.

## Budowanie

Potrzebne: **Visual Studio 2022 lub nowsze** z pakietem „Desktop development with C++” (zawiera CMake) oraz **Git**.

1. Rozpakuj folder `MateoDelay` (najlepiej w krótkiej ścieżce, np. `C:\dev\MateoDelay`).
2. Kliknij dwukrotnie **`build.bat`**. Za pierwszym razem skrypt pobierze JUCE (~kilka minut).
3. Gotowy plugin: `dist\Mateo Delay.vst3`.
4. Skopiuj go do `C:\Program Files\Common Files\VST3`
   (albo uruchom `build.bat install` z wiersza poleceń jako administrator) i przeskanuj pluginy w DAW.

## Funkcje (jak w BlueDelay)

| Sekcja  | Kontrolki |
|---------|-----------|
| **Input** | Miernik L/R (−40…+10 dB), wskaźnik szczytu, **R** = reset szczytu, **IN/OUT** = mierzy wejście lub wyjście |
| **Gain** | Wzmocnienie wejścia L i R (−24…+12 dB) |
| **Delay** (zakładka DELAY) | Mix L/R (0–100 %), Delay L/R w ms (1–2000), Feedback L/R (0–95 %) |
| **Delay** (zakładka TEMPO DELAY) | Tempo (BPM) + **HOST** = synchronizacja z DAW, czas L/R jako ułamek nuty (licznik 1–16 / mianownik 1…32, np. 1/4, 3/8, 1/3) |
| **Filter** | Highpass (20 Hz–2 kHz) i Lowpass (500 Hz–20 kHz) w pętli sprzężenia – każde kolejne echo jest ciemniejsze/cieńsze |
| **Mode** | Output: stereo / ping-pong / mono; HP-Mode i LP-Mode: off / 6 dB / 12 dB na oktawę |
| **LINK** | Ruch suwaka L przesuwa też R (i odwrotnie) |

Lewy kanał ma suwaki turkusowe, prawy pomarańczowe. Wszystkie parametry są automatyzowalne i zapisywane z projektem.

## Struktura

```
MateoDelay/
├─ build.bat          – kompilacja jednym kliknięciem
├─ CMakeLists.txt
└─ Source/
   ├─ PluginProcessor.h/.cpp  – DSP (linie opóźniające, filtry, tryby)
   └─ PluginEditor.h/.cpp     – interfejs
```
