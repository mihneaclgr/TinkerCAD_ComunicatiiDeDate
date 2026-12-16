# How-to: documentația unui proiect (docx Axiforma)

Procedeul folosit la `documentatie/` din proiectul CD (intersecție semaforizată). Se poate reface pentru orice proiect: se schimbă textul din `build.js` și imaginile.

## 1. Ce conține folderul

| Fișier | Rol |
|---|---|
| `build.js` | generează `Documentatie.docx` (pachetul npm `docx`) |
| `diagrame.py` | desenează cu PIL schema logică și diagrama de stare |
| `imagini/` | `schema_logica.png`, `stari.png`, `serial.png` (captura din Serial Monitor) |
| `Documentatie.docx`, `Documentatie.pdf` | rezultatul |

## 2. Înainte de scris

1. Citiți cerința temei (aici: tabel de componente, testare, arhitectură hardware, arhitectură software cu schemă logică și diagramă de stare, captură de protocol, concluzii, idei extra).
2. Citiți cerința proiectului (docx-ul primit) și scrieți documentația doar despre proiectul acela.
3. Citiți regulile de scriere din `~/Facultate/PV/Game/Semne_text_AI.md`.
4. Modelele de format sunt în `~/Facultate/PV/Game/`: `Documentatie_Student_CACPF.docx`, `Documentatie_Student_CACPF_lung.docx`, `Documentatie_CNC_Intern.docx`.

### Structura documentului

**Limita: 2–3 pagini.** Puneți doar ce cere tema. Schema logică și diagrama de stare se cer, deci rămân (una lângă alta, ca Fig. 1). Alte scheme, grafice, capturi ale circuitului, blocuri de cod, pagină de titlu, cuprins sau bibliografie nu se cer, deci nu se pun.

1. Bloc de titlu sus pe pagina 1: titlul proiectului (20 pt bold, centrat), apoi „Documentație proiect, **Călugăr Mihnea Gheorghe**” (cu diacritice). Numărul paginii în subsol.
2. Capitolele, unul după altul (fără pagină nouă):
   1. Componentele folosite (tabel: componentă, bucăți, date tehnice, rol)
   2. Testarea componentelor (tabelul comenzilor de diagnoză)
   3. Arhitectura hardware (tabelul legăturilor la Arduino)
   4. Arhitectura software (2 paragrafe + schema logică și diagrama de stare)
   5. Comunicația (UART / I2C / SPI)
   6. Concluzii (probleme și soluții, idei pentru continuare)

## 3. Formatul

| Element | Valoare |
|---|---|
| Font | Axiforma (`~/.local/share/fonts/Axiforma-Regular.otf`; bold-ul e sintetic) |
| Pagină | A4, 11906 x 16838 DXA, margini 1134 DXA (2 cm) |
| Lățime utilă | 9638 DXA (tabele) |
| Corp | 11 pt (`size:22`), justificat, interlinie 1,25 (`line:300`) |
| Titlu capitol (H1) | 16 pt bold |
| Subcapitol (H2) | 12,5 pt bold |
| Tabele | 9,5 pt; antet gri `D9D9D9`, bold |
| Legende (Fig. / Tabelul) | 8 pt italic, centrat |
| Bloc de titlu | titlu 20 pt bold, subtitlu cu autorul 11 pt |
| Subsol | numărul paginii, 10 pt |

Axiforma nu are `µ`: scrieți „microsecunde”. `Ω` merge.

## 4. Reguli de scriere

- Fără nicio mențiune despre unelte de generare, asistenți sau automatizare. Documentul descrie proiectul și atât.
- Cuvinte interzise: esențial, crucial, fundamental, complex, robust, optim, eficient, holistic, inovator, remarcabil, semnificativ.
- Conectori interziși: de asemenea, mai mult decât atât, în plus, totodată, astfel, prin urmare, în concluzie, nu în ultimul rând.
- Expresii interzise: „este important de menționat”, „joacă un rol”, „a face sens”, „în ceea ce privește”, „la nivel de”.
- Fără „nu doar… ci și”, fără „Nu e X, e Y”, fără trei adjective la rând.
- Fără linie de pauză (—) și fără săgeți (→, ->, =>). Ghilimele „ ”. Fără emoji.
- Persoana I, propoziții scurte, la obiect.
- `imperf()` din `build.js` scoate o diacritică sau o virgulă din ~7% din paragrafe (seed fix 7, deci același rezultat la fiecare build). Nu se aplică titlurilor, tabelelor, legendelor și codului.
- Dacă documentul e prea lung: tăiați cuvinte și repetiții. Nu micșorați fontul și nu strângeți marginile.

## 5. Instalare (o singură dată)

```bash
npm install -g docx                 # pachetul npm docx (v9)
export NODE_PATH=$(npm root -g)     # ca require('docx') să-l găsească
# PIL pentru diagrame și decupare
python3 -c "import PIL" || pip install --user pillow
# Fedora: soffice (libreoffice), pdftoppm/pdftotext/pdfinfo (poppler-utils), montage (ImageMagick)
```

## 6. `build.js`: helperii

| Helper | Ce face |
|---|---|
| `H(HeadingLevel.HEADING_1, '1 Titlu')` | titlu de capitol |
| `body(text)` | paragraf de corp |
| `bul(text)` | element de listă (numbering `'b'`, nu caracterul `•` scris de mână) |
| `img(['a.png','b.png'], lățime_px, 'legendă')` | una sau mai multe imagini pe un rând + „Fig. N. legendă” |
| `table([lățimi DXA], [[antet], [rând]...], 'legendă')` | tabel + „Tabelul N. legendă” |
| `A(...)` | adaugă elementele în document |

### Capcane `docx` (toate rezolvate deja în `build.js`)

- **Tabele:** `layout: TableLayoutType.FIXED`, plus `columnWidths` pe tabel **și** `width` pe fiecare celulă, în DXA. Suma lățimilor = 9638. Fără FIXED, LibreOffice redimensionează coloanele după text.
- **Antetul pe un singur rând:** alegeți lățimile așa încât cel mai lung titlu de coloană să încapă. La 9,5 pt bold, cam 110 DXA pe caracter plus 180 DXA margini. Exemple folosite: `[2000,800,4238,2600]`, `[1400,3700,4538]`, `[1500,1700,6438]`.
- **Tabel nerupt între pagini:** `keepNext:true` pe paragrafele din celule, `cantSplit:true` pe rânduri, `tableHeader:true` pe primul rând.
- **Umplere celule:** `ShadingType.CLEAR` (cu `SOLID` celula iese neagră).
- **`ImageRun` cere `type:'png'`.** Înălțimea se calculează din antetul PNG (`readUInt32BE(16)` = lățime, `20` = înălțime).
- **Spațiu în jurul figurilor:** paragraful imaginii are `spacing:{before:280, after:40}` și `keepNext:true`, ca legenda să nu rămână singură pe pagina următoare.
- **Stilurile de titlu** au nevoie de `font`, `before`, `after`, `keepNext` și `outlineLevel`, altfel nu apar corect.
- **Fără `\n`** în texte: fiecare paragraf e un `Paragraph`.

## 7. Diagramele

`python3 diagrame.py` scrie în `imagini/`. Helperi: `canvas(w,h)`, `box(d,x,y,w,h,text,shape='rect'|'round'|'diamond')`, `arrow(d,[(x,y),...],text,tpos)`, `save(im,nume)`. Se desenează la scara 2 (`S=2`) pentru linii netede, cu fontul Axiforma. Pentru un proiect nou rescrieți `schema_logica()` și `stari()`. Nu e nevoie de graphviz.

## 8. Capturile din Tinkercad

Setup-ul browserului e în [../AGENTS.md](../AGENTS.md). Omul se loghează singur în fereastra deschisă; parola nu se tastează din scripturi.

Singura captură folosită e Serial Monitor.

1. Deschideți proiectul, așteptați editorul (`window.circuit_editor.data.devices`), Start Simulation.
2. Trimiteți comenzi în Serial Monitor (câmpul de text la (1530,925), Send la (1778,925)), apoi faceți captura cu `page.screenshot({path: '.../raw_serial.png', scale: 'css'})`.
3. Decupați cu PIL (fereastra 1920x1080): `Image.open('raw_serial.png').crop((1313, 750, 1920, 945)).save('serial.png')`. Verificați decupajul vizual: dacă UI-ul s-a mutat, coordonatele se schimbă.
4. Ștergeți `raw_serial.png`.

### Fără analizor logic (Saleae)

Saleae este un analizor logic (dispozitiv USB + programul Logic 2) care înregistrează semnalele de pe fire și decodează UART/I2C/SPI. Simularea nu are așa ceva, deci documentul spune asta într-o propoziție și arată captura din Serial Monitor. Nu desenați un cadru UART în locul capturii. Cu placă fizică: Saleae Logic 2 pe TX/RX, decodor Async Serial la baud-ul din `Serial.begin`.

## 9. Pipeline-ul de build

Din `documentatie/`:

```bash
export NODE_PATH=$(npm root -g)
python3 diagrame.py                                  # doar dacă s-au schimbat diagramele
node build.js                                        # Documentatie.docx
zip -d Documentatie.docx '*/' >/dev/null || true     # scoate intrările de folder din zip
soffice --headless --convert-to pdf Documentatie.docx
pdfinfo Documentatie.pdf | grep Pages                # 2 sau 3
```

Dacă iese peste 3 pagini: tăiați text (propoziții repetate, rânduri de tabel neesențiale pentru cerință), nu fontul sau marginile.

## 10. Verificarea finală

```bash
# toate paginile, mic, pe un singur rând de imagini
pdftoppm -jpeg -r 60 Documentatie.pdf /tmp/pg && montage /tmp/pg-*.jpg -tile 5x -geometry +4+4 /tmp/m.jpg
pdfinfo Documentatie.pdf | grep Pages
pdffonts Documentatie.pdf                            # trebuie să apară Axiforma
pdftotext Documentatie.pdf - | grep -nE '—|→|->|=>|nu doar|ci și|esențial|crucial|de asemenea|astfel|\bAI\b|inteligen|Claude|Playwright|Calugar'
```

Ultimul grep trebuie să nu găsească nimic. Apoi verificați pe imagini:

- [ ] antetele de tabel stau pe un singur rând, niciun cuvânt rupt;
- [ ] niciun tabel nu se rupe între pagini;
- [ ] fiecare figură are spațiu deasupra și legenda mică dedesubt, pe aceeași pagină;
- [ ] 2–3 pagini, fără pagini goale;
- [ ] numele autorului are diacritice;
- [ ] nicio mențiune despre unelte de generare în text.
