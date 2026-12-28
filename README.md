# DFD ACID ENGINE 2 for the M-VAVE FM-1

**Two mono synths, a line for each, and lines that answer each other.** Every note is an asteroid that hits a planet right on the beat.

*[Español abajo](#español)*

![The planet, playing](docs/images/playing.gif)

[**▶ Hear the engine (30 s)**](https://polarissoundlab.com/promo/dfd-acid-engine-2.mp4) · Every sound in it is DFD ACID ENGINE 2, filmed on the [Vibe edition](https://github.com/drophlex/DFD-ACID-ENGINE-2-VIBE), layered and mixed. The FM-1 has its own screens.

![The screens: the start, SOUND, TONE, STEP, SONG, the controls](docs/images/screens.png)

**DARK FUNK DURCAL DESIGN · DESARROLLADO EN POLARIS SOUND LAB · MÉRIDA, YUCATÁN, MÉXICO**
Instagram [@polaris.sound.lab](https://www.instagram.com/polaris.sound.lab/) · YouTube [PolarisSoundLab](https://www.youtube.com/PolarisSoundLab)

[⤓ **Download**](https://github.com/drophlex/DFD-ACID-ENGINE-2-FM1/releases/latest) · [📘 **Manual EN**](manual/DFD-ACID-ENGINE-2-FM1-Manual-EN.pdf) · [**ES**](manual/DFD-ACID-ENGINE-2-FM1-Manual-ES.pdf) · [**The Vibe, for VIBE FM**](https://github.com/drophlex/DFD-ACID-ENGINE-2-VIBE) · [♥ **Donate**](https://github.com/drophlex/DFD-ACID-ENGINE-2-VIBE#readme)

It's free and open source (GPL-3.0). If it makes your tracks better, a donation keeps the lab running.

## Install

Back up your music first. Then either:

- install it from [The Firmware Hub](https://thefirmwarehub.com/), or
- download `DFD-ACID-ENGINE-2-FM1-installer.html` from the [latest release](https://github.com/drophlex/DFD-ACID-ENGINE-2-FM1/releases/latest), open it in Chrome or Edge with the FM-1 on USB and press Install.

The installer can also take you back to the official firmware.

## Start here

1. Press **PLAY**. It plays at once.
2. Press **OCT+** until you like something. **OCT-** changes it a bit, **SAVE** takes the last change back.
3. Press **ARP**. The other voice gets a line for the places where this one is silent.
4. Turn **KNOB 1** and **KNOB 2**: cutoff and resonance.

## Every control

| | |
|---|---|
| **PRESETS · ALGORITHM · SELECT** | the style · the sound of the voice shown · the tempo |
| **KNOBS 1–4** | the page's four values |
| **FX** | the page: SOUND, TONE, AIR, STEP, SONG |
| **GLO** | voice A or voice B |
| **OCT+ · OCT- · SAVE** | a new idea · vary it · undo |
| **ARP** | the other voice answers |
| **SEQ · REC** | keep this voice while the other changes · mute it |
| **LFO** | the drums: off, house, techno, breaks, electro, rave |
| **SCL · ENV** | the scale · the key |
| **EDIT · HOME** | English or Spanish · the controls on the screen |
| **Keys** | play the voice shown |

| Page | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
|---|---|---|---|---|
| **SOUND** | cutoff | resonance | envelope | decay |
| **TONE** | wave | sub | drive | accent |
| **AIR** | pump | echo | reverb | level |
| **STEP** | the step | its note, always in the scale | off, note, accent, slide, accent + slide, tie | the line's length |
| **SONG** | pattern A–D | which patterns play in a row | bars each | swing |

On the SONG page **OCT-** copies the pattern to the next one.

## Build it

`fm1/firmware/firmware-src/BUILDING.md` tells what the build needs. Then `./build.sh --release 1.0.2 --identity FM-1_202602`. GitHub Actions builds, tests and releases every version from this source. `fm1/firmware/firmware-src/firmware/src/mizar.c` is the instrument, `eng_mizar.c` its voice, `engine/` the shared engine its lines are checked against.

Built on [Felucca](https://github.com/hugelton/Felucca) by Leo Kuroshita (@kurogedelic), Hügelton Instruments: its drivers, sequencer, effects, drums and installer. Credits and licences: [CREDITS.md](fm1/firmware/firmware-src/CREDITS.md), [LICENSING.md](fm1/firmware/firmware-src/LICENSING.md). M-VAVE and FM-1 are trademarks of their owners; this project is not affiliated with them.

---

## Español

**Dos sintes monofónicos, una línea para cada uno, y líneas que se contestan.** Cada nota es un asteroide que choca con un planeta justo en el tiempo.

**Instalar:** respalda tu música. Luego instálalo desde [The Firmware Hub](https://thefirmwarehub.com/), o baja `DFD-ACID-ENGINE-2-FM1-installer.html` del [último release](https://github.com/drophlex/DFD-ACID-ENGINE-2-FM1/releases/latest), ábrelo en Chrome o Edge con el FM-1 en USB y pica Instalar. El instalador también te regresa al firmware oficial.

1. Pica **PLAY**. Suena de inmediato.
2. Pica **OCT+** hasta que algo te guste. **OCT-** lo cambia un poco, **SAVE** deshace el último cambio.
3. Pica **ARP**. La otra voz recibe una línea para los huecos que deja esta.
4. Gira la **perilla 1** y la **2**: corte y resonancia.

**FX** cambia de página: sonido, timbre, aire, paso y tema. **GLO** cambia de voz. **LFO** es la batería. **EDIT** pone la pantalla en español. El [manual en español](manual/DFD-ACID-ENGINE-2-FM1-Manual-ES.pdf) lo explica todo.

Gratis y de código abierto (GPL-3.0). [Donar](https://github.com/drophlex/DFD-ACID-ENGINE-2-VIBE#readme).
