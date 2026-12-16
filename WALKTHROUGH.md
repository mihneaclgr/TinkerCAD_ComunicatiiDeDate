# Walkthrough: de la zero la circuitul din Tinkercad

Cum a fost făcut proiectul, pas cu pas, cu un agent AI (Claude Code) care lucrează în Tinkercad.
Ghidul tehnic de lucru pentru alți agenți este în [AGENTS.md](AGENTS.md).

![Circuitul final](docs/tinkercad_circuit.png)

## 1. Cerința și planul

- **Pornire:** cerința (`docs/cerinte/*.docx`) și harta intersecției (`docs/cerinte/harta_intersectie.jpg`).
- **Ce trebuia făcut:** o intersecție semaforizată pe Str. 20 Decembrie, cu:
  - 3 semafoare pentru mașini: MAS_N, MAS_E, MAS_S;
  - 4 semafoare pentru pietoni: PIE_V, PIE_N, PIE_E, PIE_S;
  - un semafor galben intermitent: P1.
- **Cercetare:** am scris `docs/research/research.md` (microcontrolere, race conditions, comunicația dintre MCU).
- **Plan:** am scris `PLAN.md`, cu analiza, alocarea pinilor, fazele, comenzile seriale și pașii de lucru.

## 2. Codul

- **Sketch:** `src/semafoare/semafoare.ino`. Fiecare semafor folosește un LED RGB, cu doi pini:
  - roșu, pe D2, D4, … , A0;
  - verde, pe D3, D5, … , A1.
  - Galbenul vine din roșu + verde. P1 este pe A2.
- **Comenzi pe Serial:** `N`, `B`, `D`, apoi `R G V T S X` (detalii în `tinkercad/README.md`).
- **Test offline:** `teste/test_semafoare.cpp` compilează sketch-ul pe PC, cu stub-uri pentru Arduino, și verifică fazele.

## 3. Cum a ajuns agentul în Tinkercad

1. **Nu există un MCP pentru Tinkercad.** Am verificat în decembrie 2026.
2. **Încercarea cu Firefox a eșuat.** Am încercat întâi punți către sesiunea Firefox deja deschisă (firefox-browser-mcp, foxbridge). Nu au mers: nu au drag-and-drop, iar conexiunea a eșuat.
3. **Soluția: Playwright MCP cu Chromium.** Acesta își deschide propria fereastră Chromium:
   ```bash
   claude mcp add playwright --scope user -- npx @playwright/mcp@latest --browser chromium --caps vision
   ```
4. **Logarea o face omul, nu agentul.** Utilizatorul s-a logat o singură dată în fereastra Chromium. Agentul nu introduce niciodată parole.

## 4. Descoperirea API-ului din editor

- **Problema:** drag-and-drop pe canvas, la coordonate, este lent și fragil.
- **Ce am găsit:** am inspectat `window` din pagină cu `browser_evaluate`. Editorul expune `window.circuit_editor.data`, un obiect `Circuits.CircuitData` care are:
  - `addDevice`, `removeDevice`, `devices`, `wires`;
  - `root.deviceLib.getPackagedDeviceDescription(did)`;
  - `Circuits.BendableWireData`, pentru fire.
- **ID-urile:** le-am găsit inspectând piese puse manual, prin `jsonify().did` și `getTerminalBBID`.
  - ID-urile pieselor (`did`), de exemplu Arduino Uno = 132521;
  - ID-urile pinilor (`bbid`).
- **Salvarea:** orice modificare făcută între `root.rec()` și `root.stopRec()` se salvează automat, ca o acțiune normală din UI.

## 5. Construirea circuitului: un singur apel JS

Un singur `browser_evaluate` a construit tot circuitul:

- **Curățare:** a șters tot ce nu era Arduino-ul.
- **Piese:** a pus 7 LED-uri RGB, 1 LED galben și 15 rezistențe de 470 Ω.
- **Fire:** a legat fiecare pin → rezistență → anodul LED-ului.
- **Masă:** a legat GND → toți catozii, în lanț.

Snippet-urile reutilizabile sunt în AGENTS.md.

## 6. Codul în editor și simularea

- **Copierea codului:** `browser_run_code_unsafe` a citit fișierul `.ino` de pe disc (cu `fs`) și l-a pus în CodeMirror-ul editorului de cod.
- **Problema de compilare:** Tinkercad generează automat prototipurile funcțiilor și le pune *înaintea* `enum`-urilor. De aceea o funcție cu parametru de tip `enum` nu compila.
- **Rezolvarea:** parametrul a devenit `uint8_t`.
- **Simularea:** Start Simulation a pornit fără erori, iar LED-urile își schimbă fazele.

## 7. Aranjarea după hartă

- Fiecare LED a fost mutat în zona stâlpului lui de pe hartă, cu rezistențele lui cu tot.
- Coordonatele de pe hartă au fost scalate (×4) în jurul Arduino-ului.

## 8. Fire ortogonale, culori, etichete

- **Fire ortogonale:**
  - Fiecare fir a primit puncte de cot (`addPoint`), ca să aibă doar segmente orizontale și verticale.
  - Am verificat la final: 0 segmente diagonale.
- **Culori pe grupe:**

  | Grupa | Culoare |
  |---|---|
  | MAS_N | roșu |
  | MAS_E | portocaliu |
  | MAS_S | maro |
  | PIE_V | turcoaz |
  | PIE_N | albastru |
  | PIE_E | mov |
  | PIE_S | roz |
  | P1 | galben |
  | GND | negru |

- **Etichete:**
  - Am pus note (Notes) lângă fiecare semafor, de exemplu „Pietoni 20 Decembrie”.
  - Notele se creează din UI (butonul Notes + click pe canvas). Textul și poziția se setează apoi din JS.
- **Verificare:** după reload, culorile și cele 12 note s-au păstrat.

## 9. Greșeli întâlnite (ca să nu le repetați)

| Problemă | Rezolvare |
|---|---|
| Punțile spre Firefox nu merg | Playwright MCP cu Chromium separat |
| `browser_evaluate` care întoarce obiecte din editor a blocat MCP-ul (sunt circulare) | întoarceți doar string-uri sau array-uri mici |
| `wire.removePoint` a stricat desenul firului | readăugați punctul; evitați `removePoint` pe fire deja desenate |
| Prima notă a apărut în afara ecranului | am mutat-o din JS (`breadboard().pos`) |
| Etichetele se suprapuneau | le-am distanțat: o bulă are ~300 unități lățime |
| Parametrii de tip `enum` nu compilează | folosiți `uint8_t` |

## 10. Ce a rămas

- **PLAN.md, pasul 6:** testarea completă în simulator, inclusiv comenzile pe Serial, este încă ⏳.
- **Link-ul proiectului:** în `tinkercad/README.md`.
