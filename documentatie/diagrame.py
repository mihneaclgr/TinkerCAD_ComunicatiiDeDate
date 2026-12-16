# Deseneaza diagramele din documentatie (hardware, schema logica, stari, cadru UART) in imagini/.
from PIL import Image, ImageDraw, ImageFont
import os

FONT = os.path.expanduser('~/.local/share/fonts/Axiforma-Regular.otf')
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'imagini')
S = 2  # desenam la scara 2 pentru linii netede


def f(px):
    return ImageFont.truetype(FONT, px * S)


def canvas(w, h):
    im = Image.new('RGB', (w * S, h * S), 'white')
    return im, ImageDraw.Draw(im)


def box(d, x, y, w, h, text, fill='#F2F2F2', size=15, shape='rect', outline='#333333'):
    r = [x * S, y * S, (x + w) * S, (y + h) * S]
    if shape == 'round':
        d.rounded_rectangle(r, radius=h * S // 2, fill=fill, outline=outline, width=2 * S)
    elif shape == 'diamond':
        cx, cy = x + w / 2, y + h / 2
        d.polygon([(cx * S, y * S), ((x + w) * S, cy * S), (cx * S, (y + h) * S), (x * S, cy * S)],
                  fill=fill, outline=outline, width=2 * S)
    else:
        d.rounded_rectangle(r, radius=6 * S, fill=fill, outline=outline, width=2 * S)
    d.multiline_text(((x + w / 2) * S, (y + h / 2) * S), text, font=f(size), fill='black',
                     anchor='mm', align='center', spacing=4 * S)


def arrow(d, pts, text=None, tpos=None, color='#333333'):
    p = [(a * S, b * S) for a, b in pts]
    d.line(p, fill=color, width=2 * S)
    (x1, y1), (x2, y2) = pts[-2], pts[-1]
    import math
    a = math.atan2(y2 - y1, x2 - x1)
    L = 10
    d.polygon([(x2 * S, y2 * S),
               ((x2 - L * math.cos(a - 0.4)) * S, (y2 - L * math.sin(a - 0.4)) * S),
               ((x2 - L * math.cos(a + 0.4)) * S, (y2 - L * math.sin(a + 0.4)) * S)], fill=color)
    if text:
        d.text((tpos[0] * S, tpos[1] * S), text, font=f(13), fill='black', anchor='mm')


def save(im, name):
    im = im.resize((im.width // S, im.height // S), Image.LANCZOS)
    im.save(os.path.join(OUT, name))


def schema_logica():
    im, d = canvas(810, 640)
    box(d, 270, 10, 180, 40, 'setup()', shape='round', fill='#DCE9F5')
    box(d, 200, 70, 320, 44, 'Serial 9600, pinii ca OUTPUT,\nmesaj de pornire, t0 = millis()')
    box(d, 270, 140, 180, 40, 'loop()', shape='round', fill='#DCE9F5')
    box(d, 225, 200, 270, 60, 'Au venit caractere\npe Serial?', shape='diamond', fill='#FFF4D6', size=14)
    box(d, 560, 205, 180, 50, 'comanda(c): schimba\nmodul, t0 = millis()', size=13)
    box(d, 220, 285, 280, 40, 'dt = millis() - t0')
    box(d, 245, 345, 230, 64, 'Ce mod?', shape='diamond', fill='#FFF4D6')
    box(d, 20, 445, 210, 70, 'NORMAL\nfaza = dt % 42 s\nculori din FAZE[]', size=13)
    box(d, 255, 445, 210, 70, 'INTERMITENT\ngalben aprins 1 s,\nstins 1 s', size=13)
    box(d, 490, 445, 230, 70, 'DIAGNOZA\nR, G, V, T, X sau S\npe toate grupurile', size=13)
    box(d, 200, 560, 320, 44, 'scrie(g, culoare) pentru cele 7 grupuri\nsi LED-ul P1')
    arrow(d, [(360, 50), (360, 70)])
    arrow(d, [(360, 114), (360, 140)])
    arrow(d, [(360, 180), (360, 200)])
    arrow(d, [(495, 230), (560, 230)], 'da', (527, 218))
    arrow(d, [(650, 255), (650, 305), (500, 305)])
    arrow(d, [(360, 260), (360, 285)])
    d.text((372 * S, 270 * S), 'nu', font=f(13), fill='black', anchor='lm')
    arrow(d, [(360, 325), (360, 345)])
    arrow(d, [(245, 377), (125, 377), (125, 445)])
    arrow(d, [(360, 409), (360, 445)])
    arrow(d, [(475, 377), (605, 377), (605, 445)])
    for x in (125, 360, 605):
        d.line([(x * S, 515 * S), (x * S, 538 * S)], fill='#333333', width=2 * S)
    d.line([(125 * S, 538 * S), (605 * S, 538 * S)], fill='#333333', width=2 * S)
    arrow(d, [(360, 538), (360, 560)])
    arrow(d, [(520, 582), (745, 582), (745, 160), (450, 160)])
    d.text((752 * S, 370 * S), 'repeta', font=f(13), fill='black', anchor='lm')
    save(im, 'schema_logica.png')


def stari():
    im, d = canvas(820, 330)
    box(d, 40, 40, 200, 60, 'NORMAL\n9 faze, 42 s', shape='round', fill='#E6F4E6')
    box(d, 580, 40, 200, 60, 'INTERMITENT\ngalben 1 s / 1 s', shape='round', fill='#FFF4D6')
    box(d, 310, 220, 200, 60, 'DIAGNOZA\nR G V T X S', shape='round', fill='#DCE9F5')
    arrow(d, [(240, 60), (580, 60)], 'B', (410, 48))
    arrow(d, [(580, 85), (240, 85)], 'N', (410, 98))
    arrow(d, [(150, 100), (330, 228)], 'D', (225, 175))
    arrow(d, [(320, 222), (130, 100)], 'N', (205, 120))
    arrow(d, [(670, 100), (490, 228)], 'B', (595, 175))
    arrow(d, [(500, 222), (690, 100)], 'D', (615, 120))
    d.text((410 * S, 305 * S), 'R G V T X S schimba doar ce arata diagnoza; alte caractere sunt ignorate',
           font=f(13), fill='#333333', anchor='mm')
    d.text((40 * S, 15 * S), 'start', font=f(13), fill='black', anchor='lm')
    arrow(d, [(60, 22), (60, 40)])
    save(im, 'stari.png')


schema_logica()
stari()
