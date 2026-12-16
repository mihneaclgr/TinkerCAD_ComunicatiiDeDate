// Test offline al schitei reale (fara placa): g++ -std=c++17 test_semafoare.cpp -o t && ./t
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <string>

// --- simulare minima Arduino ---
enum { A0 = 14, A1, A2 };
const int OUTPUT = 1;
unsigned long acum = 0;
int pini[20];
unsigned long millis() { return acum; }
void pinMode(int, int) {}
void digitalWrite(int p, int v) { pini[p] = v; }
struct {
  std::string intrare;
  void begin(long) {}
  int available() { return (int)intrare.size(); }
  int read() { char c = intrare[0]; intrare.erase(0, 1); return c; }
  void print(const char*) {}
  void println(const char*) {}
  void println(char) {}
} Serial;

#include "../src/semafoare/semafoare.ino"

// --- utilitare ---
char culoare(int g) {  // '0' stins, 'R', 'Y' galben, 'V'
  int r = pini[PIN_R[g]], v = pini[PIN_G[g]];
  return r && v ? 'Y' : r ? 'R' : v ? 'V' : '0';
}
std::string stare(unsigned long ms) {  // ex. "VRVRRRR|1"
  acum = ms;
  loop();
  std::string s;
  for (int g = 0; g < NR_GRUPURI; g++) s += culoare(g);
  return s + "|" + (pini[PIN_P1] ? '1' : '0');
}
void trimite(const char* s, unsigned long ms) { Serial.intrare = s; stare(ms); }
#define VERIFICA(ms, asteptat) do { std::string a = stare(ms); \
  if (a != asteptat) { printf("t=%lu: %s, asteptat %s\n", (unsigned long)(ms), a.c_str(), asteptat); return 1; } } while (0)

int main() {
  setup();
  //                    N E S V N E S | P1
  VERIFICA(0,          "VRVRRRR|1");   // faza 1: masini N+S
  VERIFICA(1000,       "VRVRRRR|0");   // P1 clipeste 1s/1s
  VERIFICA(10500,      "YRYRRRR|1");
  VERIFICA(13500,      "RRRRRRR|0");   // degajare
  VERIFICA(14500,      "RVRRRRV|1");   // faza 2: masini E + pietoni Sud
  VERIFICA(25000,      "RYRRRRV|0");   // verde pietoni clipeste...
  VERIFICA(25500,      "RYRRRR0|0");
  VERIFICA(28500,      "RRRVVVV|1");   // faza 3: toti pietonii
  VERIFICA(42500,      "VRVRRRR|1");   // ciclul (42 s) reincepe

  trimite("x", 50000);                 // X in afara diagnozei e ignorat
  VERIFICA(50000,      stare(50000).c_str());
  trimite("B", 60000);
  VERIFICA(60000,      "YYYYYYY|1");
  VERIFICA(61000,      "0000000|0");

  trimite("D\n", 70000);
  VERIFICA(70000,      "0000000|0");   // diagnoza: totul stins
  trimite("T", 71000);
  VERIFICA(71000,      "YYYYYYY|1");   // T fara culoare aleasa -> galben
  VERIFICA(72000,      "0000000|0");
  trimite("R", 73000);
  VERIFICA(73000,      "RRRRRRR|0");   // P1 nu reactioneaza la R
  trimite("T", 74000);
  VERIFICA(74000,      "RRRRRRR|1");
  VERIFICA(75000,      "0000000|0");
  trimite("V", 76000);
  VERIFICA(76000,      "VVVVVVV|0");
  trimite("G", 77000);
  VERIFICA(77000,      "YYYYYYY|1");
  trimite("X", 80000);
  VERIFICA(80000,      "0000000|0");
  VERIFICA(82000,      "RRRRRRR|0");
  VERIFICA(84000,      "YYY0000|0");   // masini galben, pietoni stins
  VERIFICA(86000,      "VVVVVVV|0");
  VERIFICA(88000,      "0000000|0");
  trimite("S", 89000);
  VERIFICA(89000,      "0000000|0");
  trimite("N", 90000);
  VERIFICA(90000,      "VRVRRRR|1");   // iesire din diagnoza

  printf("OK: toate verificarile au trecut\n");
  return 0;
}
