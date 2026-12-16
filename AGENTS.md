# Ghid pentru agenți: Tinkercad Circuits din Claude Code

Proiect: intersecție semaforizată (Arduino Uno + LED-uri), simulată în Tinkercad. Istoria proiectului: [WALKTHROUGH.md](WALKTHROUGH.md). Pinii și comenzile: [tinkercad/README.md](tinkercad/README.md).

## Setup (o singură dată)

Nu există un MCP pentru Tinkercad. Folosiți Playwright MCP cu Chromium:

```bash
claude mcp add playwright --scope user -- npx @playwright/mcp@latest --browser chromium --caps vision
```

1. Deschideți proiectul cu `browser_navigate`.
2. **Omul se loghează în fereastra Chromium.** Agentul nu tastează niciodată emailul sau parola.
3. Sesiunea rămâne activă în profilul Playwright.

Unelte MCP:

- `browser_evaluate` rulează JS în pagină.
- `browser_run_code_unsafe` primește `page` din Playwright și poate face `require('fs')`.
- `browser_take_screenshot` (cu `scale:"css"`) verifică vizual.
- `browser_mouse_click_xy` dă click la coordonate.

## Reguli

- **Doar string-uri mici înapoi.** `browser_evaluate` trebuie să întoarcă string-uri sau array-uri mici. Obiectele din editor sunt circulare și pot bloca MCP-ul.
- **Fiecare modificare între `root.rec()` și `root.stopRec()`.** Puneți `stopRec` în `finally`. Altfel modificarea nu se salvează automat.
- **Colecțiile se parcurg cu `.forEach`.** `d.devices` și `d.wires` nu sunt array-uri, ci colecții.
- **Verificare la final.** Dați reload, apoi numărați piesele, firele și culorile, și faceți o captură de ecran.

## API-ul editorului

### Acces

```js
const d = window.circuit_editor.data, root = d.root;
```

### Piese

```js
const lib = root.deviceLib;
let uno; d.devices.forEach(x => { if (x.jsonify().did === 132521) uno = x; });
const C = uno.breadboard().pos().constructor;           // clasa de coordonate
const v = d.addDevice(lib.getPackagedDeviceDescription(58456));
v.breadboard().pos(new C(560, -110)); v.breadboard().setAngle(90);
v.setName('MAS_N');
r.setProperty('resistance', null, 470, 'none');          // rezistență
led.setProperty('color', null, 'yellow');                // LED simplu
d.removeDevice(x);
```

ID-urile pieselor (`did`):

| Piesă | did |
|---|---|
| Arduino Uno R3 | 132521 |
| Rezistență | 53184 |
| LED RGB | 58456 |
| LED simplu | 58422 |

### Terminale

`dev.getTerminalBBID(bbid)` întoarce terminalul unei piese.

**Arduino Uno:**

| Pin | bbid | Pin | bbid | Pin | bbid |
|---|---|---|---|---|---|
| D2 | 219414 | D6 | 219410 | D10 | 219406 |
| D3 | 219413 | D7 | 219409 | D11 | 219405 |
| D4 | 219412 | D8 | 219408 | D12 | 219404 |
| D5 | 219411 | D9 | 219407 | D13 | 219403 |
| A0 | 219425 | A1 | 219426 | A2 | 219427 |
| GND | 219402 | | | | |

**Celelalte piese:**

| Piesă | Terminal | bbid |
|---|---|---|
| Rezistență | capăt 1 | 204371 |
| Rezistență | capăt 2 | 204372 |
| LED RGB | R | 202878 |
| LED RGB | G | 202881 |
| LED RGB | catod | 202879 |
| LED simplu | anod | 202873 |
| LED simplu | catod | 202872 |

Pentru alți pini sau alte piese: puneți piesa manual, apoi inspectați-o cu `jsonify()` și încercați `getTerminalBBID` pe ID-uri apropiate.

### Fire

```js
d.wires.add(new Circuits.BendableWireData(root, termA, termB, {}));
const ws = []; d.wires.forEach(w => ws.push(w));         // ordinea = ordinea creării
ws[0].color('red');   // black red orange yellow green turquoise blue purple pink brown grey white
```

### Coturi (fire ortogonale)

```js
const P = ws[0].objects._content[0].endpoint().constructor, B = Circuits.PathType.BENDABLE;
w.addPoint(new P(x, y), idx, B);    // idx 1..n-1, între capete
w.objects._content.map(p => [p.x(), p.y()]);              // punctele actuale
```

Evitați `w.removePoint` pe fire deja desenate: a stricat SVG-ul firului.

### Note (etichete pe schemă)

Notele se creează doar din UI. Apoi textul și poziția se setează din JS:

```js
// browser_run_code_unsafe: creează 11 note
async (page) => { for (let i = 0; i < 11; i++) {
  await page.mouse.click(265, 71); await page.waitForTimeout(200);       // butonul Notes
  await page.mouse.click(1150, 140 + i * 60); await page.waitForTimeout(300);
  await page.keyboard.press('Escape'); await page.waitForTimeout(150); } }
```

```js
// browser_evaluate: text + poziție
d.devices.forEach(n => { if (n.did && n.did() === 'annotation') {
  n.setProperty('content', false, 'Pietoni 20 Decembrie\n');
  const bb = n.breadboard(); bb.pos(new (bb.pos().constructor)(900, -380));
}});
// citire text (getPropertyValue întoarce null):
let c; n.properties.forEach((k, v) => { if (v.name === 'content') c = v.value; });
```

- O bulă are ~300 unități lățime și stă ~30 unități deasupra ancorei.
- Butonul care arată sau ascunde notele este la (313, 71).

### Codul Arduino

Codul se citește de pe disc și se pune în editor cu `browser_run_code_unsafe`. Editorul de cod (butonul Code) trebuie să fie deschis.

```js
async (page) => {
  const code = require('fs').readFileSync('/cale/absoluta/semafoare.ino', 'utf8');
  return await page.evaluate((code) => {
    const cm = document.querySelector('.CodeMirror').CodeMirror;
    cm.focus(); cm.execCommand('selectAll'); cm.replaceSelection(code, 'end', 'paste');
    let u; window.circuit_editor.data.devices.forEach(x => { if (x.getCode) u = x; });
    return String(u.getCode().length);
  }, code);
}
```

**Atenție:** Tinkercad pune prototipurile generate automat *înaintea* `enum`-urilor. Parametrii de funcție de tip `enum` nu compilează, deci folosiți `uint8_t`.

## Coordonate UI

Fereastră implicită Playwright, captură cu `scale:"css"`:

| Buton | Coordonate |
|---|---|
| Fit view | (24, 121) |
| Notes | (265, 71) |
| Arată/ascunde notele | (313, 71) |
| Code | (1288, 71) |
| Start/Stop Simulation | (1420, 71) |

Dacă UI-ul s-a schimbat, verificați coordonatele cu o captură de ecran.
