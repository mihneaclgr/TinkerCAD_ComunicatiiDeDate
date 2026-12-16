# Tinkercad – Intersectie 20 Decembrie

Link proiect: https://www.tinkercad.com/things/blfEmSuV1iM-glorious-kasi/editel

## Componente
- 1 × Arduino Uno R3
- 11 × LED RGB (catod comun) – se folosesc doar canalele R si G (galben = R+G)
- 1 × LED galben (P1)
- 23 × rezistor 470 Ω (cate unul pe fiecare canal folosit)
- 2 × breadboard mare (sau 1 mare + fire directe)

## Conexiuni (pin Uno → rezistor 470 Ω → anod LED; catod → GND)

| Pin R | Pin G | Grup | LED-uri RGB legate in paralel (fiecare cu rezistorul lui) |
|---|---|---|---|
| D2  | D3  | MAS_N | P4 masini |
| D4  | D5  | MAS_E | P5 masini |
| D6  | D7  | MAS_S | P8 |
| D8  | D9  | PIE_V | P2, P3 |
| D10 | D11 | PIE_N | P4 pietoni, P5 pietoni dinspre V |
| D12 | D13 | PIE_E | P5 pietoni dinspre S, P6 pietoni dinspre N |
| A0  | A1  | PIE_S | P6 pietoni dinspre V, P7 |
| A2  | –   | P1    | LED galben |

D0/D1 raman libere (Serial). Codul: `../src/semafoare/semafoare.ino` (se lipeste in Code → Text).

## Test in simulare (Serial Monitor)
`N` normal · `B` intermitent · `D` diagnoza, apoi `R` `G` `V` `T` `S` `X`.
