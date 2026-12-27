#!/usr/bin/env python3
"""manual.py: the illustrated manual (English, Spanish) as PDF and the hub card, with headless Chrome. Pictures: docs/images."""
import base64, os, subprocess
b = lambda p: 'data:image/png;base64,' + base64.b64encode(open(p, 'rb').read()).decode()
HZ = 'repeating-linear-gradient(135deg,#ff3d00 0 5mm,#0b0c0d 5mm 10mm)'
CSS = '''@page{size:A4;margin:0}*{box-sizing:border-box}body{margin:0;font:10.6pt/1.5 Archivo,Roboto,sans-serif;color:#141516;-webkit-print-color-adjust:exact}
.p{width:210mm;height:297mm;padding:16mm 18mm 14mm;position:relative;overflow:hidden;page-break-after:always;background:#f2f2f2}.p:last-child{page-break-after:auto}
.c{background:#04060a;color:#fff;padding:0}.hz{height:9mm;background:HZ}.c img{width:128mm;display:block;margin:14mm auto 0;image-rendering:pixelated}
h1{font:60pt/.9 "Archivo Black",sans-serif;margin:12mm 18mm 0;letter-spacing:-1.5pt}h1 b{color:#ff3d00;font-weight:400}.c p{margin:6mm 18mm 0;font-size:15pt;max-width:160mm}.c .cr{position:absolute;bottom:14mm;left:0;font-size:9.5pt;color:#bfc3c6}
h2{font:29pt/1.05 "Archivo Black",sans-serif;margin:0 0 5mm;letter-spacing:-.6pt}h3{font:13pt/1.15 "Archivo Black",sans-serif;margin:6mm 0 1.6mm}p{margin:0 0 3mm;max-width:168mm}.l{font-size:12.5pt;line-height:1.45;margin-bottom:4mm}
.r{display:grid;grid-template-columns:1fr 1fr 1fr;gap:6mm;margin:5mm 0}.r img{width:100%;display:block;image-rendering:pixelated}.r p{font-size:9.6pt;margin:2mm 0 0}ol{margin:0 0 4mm;padding-left:6mm}li{margin-bottom:2mm}
table{width:100%;border-collapse:collapse;margin:2mm 0 4mm;border-top:.7mm solid #141516}td{padding:1.4mm 3mm 1.4mm 0;border-bottom:.2mm solid #b9bdc1;vertical-align:top;font-size:10pt}td:first-child{font-weight:700;width:40mm}
.f{position:absolute;bottom:8mm;left:18mm;right:18mm;display:flex;justify-content:space-between;font-size:8pt;color:#5d6267}.w{background:#141516;color:#fff;padding:4mm 5mm;margin:5mm 0}'''.replace('HZ', HZ)
REPO = 'github.com/drophlex/DFD-ACID-ENGINE-2-FM1'
def doc(es):
    T = lambda en, e: e if es else en
    img = lambda n: f'<img src="{b(f"docs/images/{n}.png")}">'
    tab = lambda *r: '<table>' + ''.join('<tr>' + ''.join(f'<td>{c}</td>' for c in x) + '</tr>' for x in r) + '</table>'
    three = lambda *r: '<div class="r">' + ''.join(f'<div>{img(n)}<p>{t}</p></div>' for n, t in r) + '</div>'
    P = [('c', f'<div class="hz"></div>{img("sound")}<h1>DFD Acid<br>Engine <b>2</b></h1><p>{T("Two voices that answer each other. The manual for the M-VAVE FM-1.", "Dos voces que se contestan. El manual para el M-VAVE FM-1.")}</p><p class="cr">Dark Funk Durcal design. {T("Built at", "Desarrollado en")} Polaris Sound Lab, Mérida, Yucatán, México<br>Instagram @polaris.sound.lab &nbsp; YouTube PolarisSoundLab &nbsp; www.polarissoundlab.com</p>')]
    P.append(('', f'<h2>{T("Your first minute", "Tu primer minuto")}</h2><p class="l">{T("Two complete synths, A and B, each with its own sound and its own line, and a drum machine behind them.", "Dos sintes completos, A y B, cada uno con su sonido y su línea, y una batería detrás.")}</p>' +
      T('<ol><li><b>Press PLAY.</b> It plays at once.</li><li><b>Press OCT+</b> until you like something. OCT- changes it a bit. SAVE takes the last change back.</li><li><b>Press ARP.</b> The other voice gets a line for the places where this one is silent.</li><li><b>Turn KNOB 1 and KNOB 2.</b> Cutoff and resonance. Now you are playing it.</li><li><b>Turn PRESETS</b> for another style, <b>ALGORITHM</b> for another sound.</li></ol>',
        '<ol><li><b>Pica PLAY.</b> Suena de inmediato.</li><li><b>Pica OCT+</b> hasta que algo te guste. OCT- lo cambia un poco. SAVE deshace el último cambio.</li><li><b>Pica ARP.</b> La otra voz recibe una línea para los huecos que deja esta.</li><li><b>Gira las perillas 1 y 2.</b> Corte y resonancia. Ya lo estás tocando.</li><li><b>Gira PRESETS</b> para otro estilo y <b>ALGORITHM</b> para otro sonido.</li></ol>') +
      three(('sound', T('SOUND: the planet. Each note is an asteroid that hits when it sounds. Orange is A, blue is B.', 'SONIDO: el planeta. Cada nota es un asteroide que choca cuando suena. Naranja es A, azul es B.')), ('tone', T('TONE and AIR show both lines. The bar under a step is the one playing.', 'TONO y AIRE enseñan las dos líneas. La barra bajo un paso es el que suena.')), ('step', T('STEP writes the line by hand.', 'PASO escribe la línea a mano.'))) +
      f'<h3>{T("Install it", "Instálalo")}</h3><p>{T("Back up your music first. Install from The Firmware Hub, or download the installer from the latest release, open it in Chrome or Edge with the FM-1 on USB and press Install. The installer can take you back to the official firmware.", "Primero respalda tu música. Instálalo desde The Firmware Hub, o baja el instalador del último release, ábrelo en Chrome o Edge con el FM-1 en USB y pica Instalar. El instalador te puede regresar al firmware oficial.")}</p><p>{REPO}/releases/latest</p>'))
    P.append(('', f'<h2>{T("Every control", "Todos los controles")}</h2><p class="l">{T("The same on every page. HOME shows this list on the screen.", "Iguales en todas las páginas. HOME enseña esta lista en la pantalla.")}</p>' + tab(
      ('PRESETS', T('the style: ten, each with its tempo, sounds and drums', 'el estilo: diez, cada uno con su tempo, sonidos y batería')),
      ('ALGORITHM', T('the sound of the voice shown: 24', 'el sonido de la voz que se ve: 24')),
      ('SELECT', T('the tempo', 'el tempo')),
      (T('KNOBS 1 to 4', 'Perillas 1 a 4'), T('the four values on the screen', 'los cuatro valores de la pantalla')),
      ('FX', T('the next page: SOUND, TONE, AIR, STEP, SONG', 'la página siguiente: SONIDO, TONO, AIRE, PASO, TEMA')),
      ('GLO', T('voice A or voice B', 'voz A o voz B')),
      ('OCT+', T('a new idea for both voices', 'una idea nueva para las dos voces')),
      ('OCT-', T('vary what is playing. On SONG: copy the pattern to the next one', 'varía lo que suena. En TEMA: copia el patrón al siguiente')),
      ('SAVE', T('undo: the lines as they were. Press again to come back', 'deshacer: las líneas como estaban. Pica otra vez para volver')),
      ('ARP', T('the other voice answers this one', 'la otra voz le contesta a esta')),
      ('SEQ', T('keep this voice: new ideas and styles leave it alone', 'fija esta voz: las ideas y los estilos nuevos no la tocan')),
      ('REC', T('mute this voice', 'silencia esta voz')),
      ('LFO', T('the drums: off, house, techno, breaks, electro, rave', 'la batería: apagada, house, techno, breaks, electro, rave')),
      ('SCL', T('the scale: eight. The lines settle into it', 'la escala: ocho. Las líneas se acomodan en ella')),
      ('ENV', T('the key', 'la tonalidad')),
      ('EDIT', T('English or Spanish', 'inglés o español')),
      (T('Keys', 'Teclas'), T('play the voice shown', 'tocan la voz que se ve'))) +
      f'<div class="w">{T("Found a bass line you love? Press SEQ to keep it, then OCT+ until the other voice fits.", "¿Te gustó un bajo? Pica SEQ para fijarlo y luego OCT+ hasta que la otra voz le quede.")}</div>'))
    P.append(('', f'<h2>{T("The five pages", "Las cinco páginas")}</h2>' + tab(
      (T('Page', 'Página'), '<b>1</b>', '<b>2</b>', '<b>3</b>', '<b>4</b>'),
      (T('SOUND', 'SONIDO'), T('cutoff', 'corte'), T('resonance', 'resonancia'), T('envelope', 'envolvente'), T('decay', 'caída')),
      (T('TONE', 'TONO'), T('wave: saw to pulse', 'onda: sierra a pulso'), T('sub, an octave down', 'sub, una octava abajo'), 'drive', T('how hard accents hit', 'qué tan fuerte pega el acento')),
      (T('AIR', 'AIRE'), T('pump on every beat', 'bombeo en cada tiempo'), T('echo', 'eco'), 'reverb', T('level', 'nivel')),
      (T('STEP', 'PASO'), T('the step', 'el paso'), T('its note, always in the scale', 'su nota, siempre en la escala'), T('off, note, accent, slide, both, tie', 'nada, nota, acento, ligado, ambos, sostenida'), T('the length of the line', 'el largo de la línea')),
      (T('SONG', 'TEMA'), T('pattern A to D', 'patrón A a D'), T('which ones play in a row', 'cuáles tocan en fila'), T('bars each: 1, 2, 4, 8', 'compases de cada uno: 1, 2, 4, 8'), 'swing')) +
      three(('step', T('The black frame is your step. A black line over a note is an accent, a joined note is a slide.', 'El marco negro es tu paso. La raya negra sobre una nota es acento, la nota unida es ligada.')), ('song', T('The black box plays. The striped one comes in when the line ends.', 'El cuadro negro suena. El rayado entra cuando termina la línea.')), ('help', T('HOME: every control.', 'HOME: todos los controles.'))) +
      f'<h3>{T("A song in four moves", "Un tema en cuatro pasos")}</h3>' +
      T('<ol><li>On SONG, press OCT-. Your pattern is now in B too.</li><li>Press ARP, or write a few steps, so that B is different.</li><li>Do it again for C and D. A pattern you never used starts with an idea of its own.</li><li>KNOB 2: A B C D. KNOB 3: 4 bars. Press PLAY.</li></ol>',
        '<ol><li>En TEMA, pica OCT-. Tu patrón ya está también en B.</li><li>Pica ARP, o escribe unos pasos, para que B sea distinto.</li><li>Repítelo para C y D. Un patrón sin usar empieza con una idea propia.</li><li>Perilla 2: A B C D. Perilla 3: 4 compases. Pica PLAY.</li></ol>') +
      f'<p style="font-size:9.4pt;margin-top:5mm">{T("Free and open source (GPL-3.0). Built on Felucca by Leo Kuroshita, Hügelton Instruments. To support the lab, use the Donate link at", "Gratis y de código abierto (GPL-3.0). Hecho sobre Felucca, de Leo Kuroshita, Hügelton Instruments. Para apoyar al laboratorio, usa el enlace Donate en")} {REPO}</p>'))
    return '<!doctype html><meta charset="utf-8"><style>' + CSS + '</style>' + ''.join(f'<section class="p {c}">{h}' + ('' if c else f'<div class="f"><span>DFD ACID ENGINE 2, FM-1</span><span>{i + 1}</span></div>') + '</section>' for i, (c, h) in enumerate(P))
CARD = f'''<!doctype html><meta charset="utf-8"><body style="margin:0;width:1024px;height:1024px;background:#ff3d00;position:relative;overflow:hidden;font-family:'Archivo Black'">
<div style="position:absolute;left:44px;top:34px;font-size:122px;line-height:.92;letter-spacing:-5px;color:#04060a">DFD Acid<br>Engine <span style="color:#fff">2</span></div>
<img src="{b('docs/images/sound.png')}" style="position:absolute;left:212px;top:290px;width:600px;height:600px;border:20px solid #04060a;box-sizing:border-box;image-rendering:pixelated">
<div style="position:absolute;left:44px;bottom:36px;font-size:34px;color:#04060a">Polaris Sound Lab</div><div style="position:absolute;right:44px;bottom:36px;font-size:34px;color:#fff">M-VAVE FM-1</div></body>'''
os.makedirs('build/manual', exist_ok=True); os.makedirs('manual', exist_ok=True)
chrome = lambda *a: subprocess.run(['google-chrome', '--headless', '--no-sandbox', '--disable-gpu', *a], check=True, capture_output=True)
for t in ('EN', 'ES'):
    h = os.path.abspath(f'build/manual/{t}.html'); open(h, 'w').write(doc(t == 'ES'))
    chrome('--no-pdf-header-footer', f'--print-to-pdf={os.path.abspath("manual")}/DFD-ACID-ENGINE-2-FM1-Manual-{t}.pdf', 'file://' + h)
h = os.path.abspath('build/manual/card.html'); open(h, 'w').write(CARD); chrome('--window-size=1024,1024', '--hide-scrollbars', f'--screenshot={os.path.abspath("docs/images/fmhub-card.png")}', 'file://' + h)
