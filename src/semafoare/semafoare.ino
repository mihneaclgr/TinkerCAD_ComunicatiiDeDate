// intersectie semaforizata - Str. 20 Decembrie 1989 / Bd. C. D. Loga
// comenzi pe Serial (9600): N normal, B intermitent, D diagnoza (in D: R G V T S X)

// (N, S, E, V) puncte cardinale.

enum Culoare : uint8_t { STINS, ROSU, GALBEN, VERDE, VERDE_INTERMITENT };
enum Mod : uint8_t { NORMAL, INTERMITENT, DIAGNOZA };

// 7 grupuri de LED-uri RGB (galben = rosu + verde, albastrul nu e folosit)
enum Grup : uint8_t { MAS_N, MAS_E, MAS_S, PIE_V, PIE_N, PIE_E, PIE_S, NR_GRUPURI };
const uint8_t PIN_R[NR_GRUPURI] = {2, 4, 6, 8, 10, 12, A0};
const uint8_t PIN_G[NR_GRUPURI] = {3, 5, 7, 9, 11, 13, A1};
const uint8_t PIN_P1 = A2;  // P1: doar un LED galben

struct Faza { unsigned long durata; Culoare c[NR_GRUPURI]; };
//                       MAS_N   MAS_E   MAS_S   PIE_V   PIE_N   PIE_E   PIE_S
const Faza FAZE[] = {
  {10000, {VERDE,  ROSU,   VERDE,  ROSU,   ROSU,   ROSU,   ROSU}},           // 1: masini N+S
  { 3000, {GALBEN, ROSU,   GALBEN, ROSU,   ROSU,   ROSU,   ROSU}},
  { 1000, {ROSU,   ROSU,   ROSU,   ROSU,   ROSU,   ROSU,   ROSU}},           // pauza, totul rosu
  {10000, {ROSU,   VERDE,  ROSU,   ROSU,   ROSU,   ROSU,   VERDE}},          // 2: masini E + trecerea Sud
  { 3000, {ROSU,   GALBEN, ROSU,   ROSU,   ROSU,   ROSU,   VERDE_INTERMITENT}},
  { 1000, {ROSU,   ROSU,   ROSU,   ROSU,   ROSU,   ROSU,   ROSU}},
  {10000, {ROSU,   ROSU,   ROSU,   VERDE,  VERDE,  VERDE,  VERDE}},          // 3: toti pietonii
  { 3000, {ROSU,   ROSU,   ROSU,   VERDE_INTERMITENT, VERDE_INTERMITENT, VERDE_INTERMITENT, VERDE_INTERMITENT}},
  { 1000, {ROSU,   ROSU,   ROSU,   ROSU,   ROSU,   ROSU,   ROSU}},
};
const uint8_t NR_FAZE = sizeof(FAZE) / sizeof(FAZE[0]);

Mod mod = NORMAL;
char comandaDiag = 'S';           // ultima comanda primita in diagnoza
Culoare culoareAleasa = GALBEN;   // culoarea pentru T, implicit galben
unsigned long t0 = 0;             // cand s-a schimbat ultima data modul sau comanda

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
    return;  // orice alt caracter e ignorat
  }
  t0 = millis();
  Serial.print("Comanda: ");
  Serial.println(c);
}

void scrie(uint8_t g, uint8_t c) {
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

  unsigned long dt = millis() - t0;  // merge corect si cand millis() o ia de la 0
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
      if (c[g] == VERDE_INTERMITENT) c[g] = (dt / 500) % 2 == 0 ? VERDE : STINS;
    }
  } else if (mod == INTERMITENT) {
    for (uint8_t g = 0; g < NR_GRUPURI; g++) c[g] = aprins1s ? GALBEN : STINS;
  } else {  // diagnoza: P1 e doar galben, deci raspunde doar la T si G
    const Culoare pasMasini[4] = {STINS, ROSU, GALBEN, VERDE};
    const Culoare pasPietoni[4] = {STINS, ROSU, STINS, VERDE};
    uint8_t pas = (dt / 2000) % 4;
    p1 = comandaDiag == 'G' || (comandaDiag == 'T' && aprins1s);
    for (uint8_t g = 0; g < NR_GRUPURI; g++) {
      switch (comandaDiag) {
        case 'R': case 'G': case 'V': c[g] = culoareAleasa; break;
        case 'T': c[g] = aprins1s ? culoareAleasa : STINS; break;
        case 'X': c[g] = g < PIE_V ? pasMasini[pas] : pasPietoni[pas]; break;
        default:  c[g] = STINS;  // S sau abia intrat in diagnoza: totul stins
      }
    }
  }

  for (uint8_t g = 0; g < NR_GRUPURI; g++) scrie(g, c[g]);
  digitalWrite(PIN_P1, p1);
}
