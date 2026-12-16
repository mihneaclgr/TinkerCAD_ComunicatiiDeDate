# Plan – Intersecție semaforizată (Str. 20 Decembrie 1989 / Bd. C. D. Loga)

Cerințele sunt în `docs/cerinte/` (docx și `harta_intersectie.jpg`). Codul este în `src/semafoare/semafoare.ino`, iar testul offline în `teste/test_semafoare.cpp`.

## 1. Analiza cerințelor

### Fluxuri de mașini (după hartă)
| Intrare | Direcții | Semafor |
|---|---|---|
| Sud (săgeți roșii) | N, V, E | P8 |
| Est (săgeți portocalii) | V, N | P5 |
| Nord (săgeți verzi) | V | P4 |
| Vest | doar ieșire | – |

### Stâlpi și semnale
| Stâlp | Semnale | Grup în cod |
|---|---|---|
| P1 | galben intermitent pentru mașini (LED galben simplu, la virajul S→V) | `PIN_P1` |
| P2 | pietoni din N | PIE_V |
| P3 | pietoni din S | PIE_V |
| P4 | pietoni din E + mașini din N | PIE_N + MAS_N |
| P5 | pietoni din S, pietoni din V + mașini din E | PIE_E (S) + PIE_N (V) + MAS_E |
| P6 | pietoni din N, pietoni din V | PIE_E (N) + PIE_S (V) |
| P7 | pietoni din E | PIE_S |
| P8 | mașini din S | MAS_S |

Semnalele pietonale de la același capăt al aceleiași treceri arată mereu aceeași culoare, așa că le legăm pe aceiași pini. Trecerile pietonale sunt:

- **Vest** (P2–P3)
- **Nord** (P4–P5V)
- **Est** (P5S–P6N)
- **Sud** (P6V–P7)

**Neconcordanță în docx:** în lista de LED-uri, P6 apare cu 3 LED-uri RGB, dar descrierea lui are doar 2 semnale. Am folosit 2. Dacă profesorul cere 3, al treilea LED se leagă în paralel pe grupul PIE_E sau PIE_S, fără nicio schimbare în cod.

## 2. Hardware

- 1 × Arduino Uno (ATmega328P). Pentru 15 ieșiri ajunge un singur MCU; argumentul este în `docs/research/research.md`.
- 11 × LED RGB cu catod comun: 3 pentru mașini și 8 pentru pietoni. Folosim doar canalele R și G. Galbenul se obține din R+G.
- 1 × LED galben (P1).
- 23 × rezistor de 470 Ω: câte unul pe fiecare canal R/G al fiecărui LED (22) și unul pentru P1.

### Pini
| Grup | R | G |
|---|---|---|
| MAS_N (P4) | D2 | D3 |
| MAS_E (P5) | D4 | D5 |
| MAS_S (P8) | D6 | D7 |
| PIE_V (P2, P3) | D8 | D9 |
| PIE_N (P4, P5V) | D10 | D11 |
| PIE_E (P5S, P6N) | D12 | D13 |
| PIE_S (P6V, P7) | A0 | A1 |
| P1 galben | A2 | – |

Pinii D0 și D1 rămân liberi pentru Serial. Catodurile tuturor LED-urilor merg la GND.

### Curent
Am estimat tensiunile directe la aproximativ 2,0 V pentru roșu și 3,0 V pentru verde.

- Pe canalul roșu: (5 − 2,0) / 470 ≈ **6,4 mA**.
- Pe canalul verde: (5 − 3,0) / 470 ≈ **4,3 mA**.
- Pe pinii de pietoni sunt câte 2 LED-uri, deci cel mult ≈ 13 mA pe pin. Limita absolută este 40 mA, iar cea recomandată 20 mA.
- În cel mai rău caz (modul B, totul galben): 11 × 10,7 + 6 ≈ **124 mA**. Limita capsulei ATmega328P este 200 mA, deci suntem sub ea.

### Spațiu pe breadboard
Breadboard-ul mic din Tinkercad are 30 de coloane, iar cele 12 LED-uri cu 23 de rezistoare nu încap pe el. Folosim breadboard-ul mare sau două breadboard-uri. Dacă vrem un montaj mai compact, LED-urile pot fi așezate pe o machetă a intersecției, cu fire spre breadboard.

## 3. Funcționare

### Mod N (normal): ciclu de 42 s
| # | Durată | Mașini N+S | Mașini E | Pietoni Sud | Pietoni V/N/E |
|---|---|---|---|---|---|
| 1 | 10 s | verde | roșu | roșu | roșu |
| | 3 s | galben | roșu | roșu | roșu |
| | 1 s | roșu | roșu | roșu | roșu |
| 2 | 10 s | roșu | verde | verde | roșu |
| | 3 s | roșu | galben | verde clipește (500 ms) | roșu |
| | 1 s | roșu | roșu | roșu | roșu |
| 3 | 10 s | roșu | roșu | verde | verde |
| | 3 s | roșu | roșu | verde clipește | verde clipește |
| | 1 s | roșu | roșu | roșu | roșu |

De ce sunt sigure fazele:

- **Faza 1.** Mașinile din N (viraj la dreapta spre V) și cele din S merg simultan. Singurul punct comun este ieșirea spre V, unde S→V (viraj la stânga) trebuie să cedeze trecerea. P1, galben intermitent la acel viraj, are exact rolul de avertizare.
- **Faza 2.** Mașinile din E (spre V și N) nu traversează trecerea Sud, așa că pietonii de pe trecerea Sud pot avea verde în același timp.
- **Faza 3.** Faza exclusivă pentru pietoni.

Pe tot parcursul modului N, P1 clipește galben 1 s aprins / 1 s stins.

### Comenzi seriale (9600 baud; litere mari sau mici)
| Comandă | Efect |
|---|---|
| N | mod normal (ciclul o ia de la faza 1) |
| B | totul galben intermitent, 1 s / 1 s |
| D | diagnoză: totul se stinge |
| în D: R / G / V | toate semafoarele roșu / galben / verde |
| în D: T | ultima culoare aleasă clipește 1 s / 1 s (implicit galben) |
| în D: S | totul stins |
| în D: X | la fiecare 2 s: mașini stins → roșu → galben → verde; pietoni stins → roșu → stins → verde |
| în D: N sau B | ieșire din diagnoză |

P1 se aprinde în diagnoză doar la G (aprins continuu) și la T (clipește). Orice comandă invalidă, sau o comandă de diagnoză trimisă în afara modului D, este ignorată.

### Structura programului
`loop()` nu folosește `delay()`:

1. citește toate caracterele seriale disponibile;
2. calculează starea din `millis() - t0`;
3. scrie pinii.

Așa comenzile se aplică în cel mult o iterație de loop (sub 1 ms) și nu se pierd caractere. Scăderea `unsigned long` rămâne corectă și când `millis()` dă overflow, după 49,7 zile. Fazele sunt un tabel (`FAZE[]`), așa că o durată sau o culoare se schimbă într-un singur loc.

## 4. Pași de execuție
1. ✅ Cerințele au fost extrase și harta a fost interpretată (secțiunea 1).
2. ✅ Codul a fost scris în `src/semafoare/semafoare.ino`.
3. ✅ Testul offline compilează sketch-ul real pe PC, cu un shim Arduino, și verifică fazele, modurile și comenzile. Rulare:
   ```
   cd teste && g++ -std=c++17 -Wall test_semafoare.cpp -o /tmp/t && /tmp/t
   ```
   Rezultatul așteptat: `OK: toate verificarile au trecut`.
4. ✅ Documentarea (microcontrolere, race conditions, comunicație între MCU) este în `docs/research/research.md`.
5. ✅ În Tinkercad trebuie făcut un proiect nou „Intersectie 20 Decembrie”, în care:
   - se plasează Uno, breadboard-ul mare, cele 11 LED-uri RGB și LED-ul galben;
   - se leagă rezistoarele de 470 Ω conform tabelului de pini;
   - se copiază codul în editorul Text;
   - se pornește simularea.
6. ⏳ Testarea în simulator: se urmărește un ciclu complet în modul N. Apoi, în Serial Monitor, se trimit pe rând:
   - `B`
   - `D`
   - `R`, `G`, `V`
   - `T`
   - `X`
   - `S`
   - `N`
7. ✅ Linkul proiectului Tinkercad se salvează în `tinkercad/README.md`.
