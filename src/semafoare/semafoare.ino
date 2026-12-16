// Intersectie semaforizata - Str. 20 Decembrie 1989 / Bd. C. D. Loga
// Comenzi pe Serial (9600): N normal, B intermitent, D diagnoza (in D: R G V T S X).
// Tot programul e neblocant (millis, fara delay): comenzile seriale sunt citite la fiecare loop.
// Detalii si harta pinilor: CD/PLAN.md

enum Culoare : uint8_t { STINS, ROSU, GALBEN, VERDE, VERDE_CLIPESTE };
enum Mod : uint8_t { NORMAL, INTERMITENT, DIAGNOZA };

// 7 grupuri RGB (galben = rosu + verde, canalul albastru nefolosit)
enum Grup : uint8_t { MAS_N, MAS_E, MAS_S, PIE_V, PIE_N, PIE_E, PIE_S, NR_GRUPURI };
const uint8_t PIN_R[NR_GRUPURI] = {2, 4, 6, 8, 10, 12, A0};
const uint8_t PIN_G[NR_GRUPURI] = {3, 5, 7, 9, 11, 13, A1};
const uint8_t PIN_P1 = A2;  // stalpul 1: LED galben simplu

struct Faza { unsigned long durata; Culoare c[NR_GRUPURI]; };
//                       MAS_N   MAS_E   MAS_S   PIE_V   PIE_N   PIE_E   PIE_S
const Faza FAZE[] = {
  {10000, {VERDE,  ROSU,   VERDE,  ROSU,   ROSU,   ROSU,   ROSU}},           // 1: masini N+S
  { 3000, {GALBEN, ROSU,   GALBEN, ROSU,   ROSU,   ROSU,   ROSU}},
  { 1000, {ROSU,   ROSU,   ROSU,   ROSU,   ROSU,   ROSU,   ROSU}},           // degajare
  {10000, {ROSU,   VERDE,  ROSU,   ROSU,   ROSU,   ROSU,   VERDE}},          // 2: masini E + trecerea Sud
  { 3000, {ROSU,   GALBEN, ROSU,   ROSU,   ROSU,   ROSU,   VERDE_CLIPESTE}},
  { 1000, {ROSU,   ROSU,   ROSU,   ROSU,   ROSU,   ROSU,   ROSU}},
  {10000, {ROSU,   ROSU,   ROSU,   VERDE,  VERDE,  VERDE,  VERDE}},          // 3: toti pietonii
  { 3000, {ROSU,   ROSU,   ROSU,   VERDE_CLIPESTE, VERDE_CLIPESTE, VERDE_CLIPESTE, VERDE_CLIPESTE}},
  { 1000, {ROSU,   ROSU,   ROSU,   ROSU,   ROSU,   ROSU,   ROSU}},
};
const uint8_t NR_FAZE = sizeof(FAZE) / sizeof(FAZE[0]);

Mod mod = NORMAL;
char comandaDiag = 'S';           // ultima comanda din diagnoza
Culoare culoareAleasa = GALBEN;   // implicit galben pentru T
unsigned long t0 = 0;             // momentul ultimei schimbari de mod/comanda

void comanda(char c) {
  if (c >= 'a' && c <= 'z') c -= 'a' - 'A';
  if (c == 'N' || c == 'B' || c == 'D') {
    mod = c == 'N' ? NORMAL : c == 'B' ? INTERMITENT : DIAGNOZA;
    comandaDiag = 'S';
    culoareAleasa = GALBEN;
  } else if (mod == DIAGNOZA && (c == 'R' || c == 'G' || c == 'V' || c == 'T' || c == 'S' || c == 'X')) {
    comandaDiag = c;
    if (c == 'R') culoareAleasa = ROSU;
    if (c == 'G') culoareAleasa = GALBEN;
    if (c == 'V') culoareAleasa = VERDE;
  } else {
    return;  // caracter ignorat (\n, \r sau comanda invalida in modul curent)
  }
  t0 = millis();
  Serial.print("Comanda: ");
  Serial.println(c);
}

void scrie(uint8_t g, uint8_t c) {  // uint8_t, nu Culoare: Tinkercad pune prototipurile inaintea enum-urilor
  digitalWrite(PIN_R[g], c == ROSU || c == GALBEN);
  digitalWrite(PIN_G[g], c == VERDE || c == GALBEN);
}

void setup() {
  Serial.begin(9600);
  for (uint8_t g = 0; g < NR_GRUPURI; g++) { pinMode(PIN_R[g], OUTPUT); pinMode(PIN_G[g], OUTPUT); }
  pinMode(PIN_P1, OUTPUT);
  Serial.println("Semafoare: N normal, B intermitent, D diagnoza (R G V T S X)");
  t0 = millis();
}

void loop() {
  while (Serial.available() > 0) comanda(Serial.read());

  unsigned long dt = millis() - t0;  // scaderea unsigned ramane corecta si la overflow-ul millis()
  bool aprins1s = (dt / 1000) % 2 == 0;
  Culoare c[NR_GRUPURI];
  bool p1 = aprins1s;

  if (mod == NORMAL) {
    unsigned long ciclu = 0;
    for (uint8_t i = 0; i < NR_FAZE; i++) ciclu += FAZE[i].durata;
    unsigned long t = dt % ciclu;
    uint8_t f = 0;
    while (t >= FAZE[f].durata) t -= FAZE[f++].durata;
    for (uint8_t g = 0; g < NR_GRUPURI; g++) {
      c[g] = FAZE[f].c[g];
      if (c[g] == VERDE_CLIPESTE) c[g] = (dt / 500) % 2 == 0 ? VERDE : STINS;
    }
  } else if (mod == INTERMITENT) {
    for (uint8_t g = 0; g < NR_GRUPURI; g++) c[g] = aprins1s ? GALBEN : STINS;
  } else {  // DIAGNOZA; P1 (doar galben) reactioneaza numai la T si G
    const Culoare pasMasini[4] = {STINS, ROSU, GALBEN, VERDE};
    const Culoare pasPietoni[4] = {STINS, ROSU, STINS, VERDE};
    uint8_t pas = (dt / 2000) % 4;
    p1 = comandaDiag == 'G' || (comandaDiag == 'T' && aprins1s);
    for (uint8_t g = 0; g < NR_GRUPURI; g++) {
      switch (comandaDiag) {
        case 'R': case 'G': case 'V': c[g] = culoareAleasa; break;
        case 'T': c[g] = aprins1s ? culoareAleasa : STINS; break;
        case 'X': c[g] = g < PIE_V ? pasMasini[pas] : pasPietoni[pas]; break;
        default:  c[g] = STINS;  // 'S' si intrarea in diagnoza
      }
    }
  }

  for (uint8_t g = 0; g < NR_GRUPURI; g++) scrie(g, c[g]);
  digitalWrite(PIN_P1, p1);
}
