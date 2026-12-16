# Documentare: microcontrolere, race conditions, comunicație între microcontrolere

## 1. Microcontrolerul: ATmega328P (Arduino Uno)
- **Ce este:** un AVR pe 8 biți la 16 MHz, cu 32 KB Flash, 2 KB SRAM și 1 KB EEPROM. Are 14 pini digitali (D0–D13) și 6 analogici (A0–A5), care pot fi folosiți și ca ieșiri digitale.
- **Ce oferă:** 3 timere, UART hardware pe D0/D1, SPI (D10–D13) și I²C/TWI (A4/A5).
- **Limite de curent:** 40 mA pe pin este maximul absolut; 20 mA este valoarea recomandată pentru funcționare continuă. Pe toată capsula (VCC/GND) limita este 200 mA.
- **De ce ajunge un singur Uno în acest proiect:** avem nevoie de 15 ieșiri (7 grupuri × R/G + P1), iar Uno are 20 de pini. Cei doi pini ai UART-ului rămân liberi pentru comenzi. Un al doilea MCU ar aduce doar sincronizare în plus între plăci.

## 2. Race conditions pe un microcontroler
Pe un MCU fără sistem de operare, „concurența” apare în două forme:

1. **Programul principal versus întreruperi (ISR).**
   - O ISR (de exemplu recepția UART sau timerul care incrementează `millis()`) poate întrerupe `loop()` oricând.
   - Pe 8 biți, o variabilă de 16 sau 32 de biți se citește în mai multe instrucțiuni. Dacă ISR-ul o modifică între ele, citirea dă o valoare amestecată (*torn read*).
   - Soluții:
     - `volatile`, ca să-l obligi pe compilator să recitească variabila;
     - secțiune critică: `noInterrupts()` … `interrupts()`, sau `ATOMIC_BLOCK(ATOMIC_RESTORESTATE)` din `<util/atomic.h>`;
     - copierea variabilei într-o variabilă locală în timp ce întreruperile sunt oprite.
   - `millis()` face deja asta intern, deci apelul lui e sigur.
2. **Evenimente externe versus temporizare blocantă.**
   - Cu `delay(10000)`, programul nu mai citește Serial timp de 10 s.
   - Comanda primită în acest timp se aplică abia la sfârșitul delay-ului, iar buffer-ul RX de 64 de octeți se poate umple și pierde caractere.
   - În plus, starea semafoarelor depinde de *momentul* în care sosește comanda față de faza curentă. Este o „cursă” între sosirea comenzii și executarea secvenței.

**Ce am aplicat în proiect:**

- **Fără `delay()`:** fiecare `loop()` citește întâi toate comenzile, apoi calculează starea din `millis() - t0`. Stilul este cel din BlinkWithoutDelay, generalizat la un tabel de faze.
- **Nu folosim ISR proprii,** deci nu avem variabile partajate cu o ISR. `Serial` și `millis()` își gestionează singure sincronizarea.
- **Scădere `unsigned long`:** `millis() - t0` dă rezultatul corect și după overflow-ul de la 49,7 zile.
- **O comandă resetează `t0`:** orice comandă validă resetează timpul de referință, așa că noul mod pornește mereu din starea lui inițială, nu din mijlocul unei faze.

## 3. Comunicație între microcontrolere
| Interfață | Fire | Topologie | Viteză tipică | Observații |
|---|---|---|---|---|
| UART (Serial / SoftwareSerial) | TX, RX, GND | punct la punct | 9600–115200 baud | asincron, fără ceas comun; TX-ul unei plăci merge la RX-ul celeilalte; SoftwareSerial funcționează pe alți pini, dar blochează întreruperile cât transmite |
| I²C (biblioteca Wire) | SDA, SCL, GND | un master, mai mulți slave cu adrese pe 7 biți | 100 / 400 kHz | linii open-drain cu pull-up; slave-ul răspunde din callback-uri (`onReceive`/`onRequest`) care rulează în ISR, deci variabilele folosite acolo trebuie declarate `volatile` |
| SPI | MOSI, MISO, SCK, SS (+GND) | un master, câte un SS pentru fiecare slave | MHz | sincron și full-duplex, cel mai rapid; are nevoie de mai multe fire |

**Probleme de protocol care apar la orice interfață:**

- **Încadrarea mesajelor (framing):** unde începe și unde se termină un mesaj. Se rezolvă cu un octet de start, cu un terminator `\n` sau cu un câmp de lungime.
- **Validarea:** ignorăm octeții necunoscuți, eventual folosim un checksum.
- **Confirmarea (ACK) și timeout-ul.**
- **Sincronizarea fazelor:** dacă două plăci ar comanda semafoare care se exclud reciproc, trebuie să existe un singur „master” care decide faza. Altfel apare o cursă între plăci, de exemplu ambele direcții pe verde.

**Unde am folosi asta aici:** dacă intersecția ar fi împărțită pe două plăci (de exemplu una pentru mașini și una pentru pietoni), schema sigură ar fi:

- un Uno master care rulează tabelul de faze și trimite slave-ului, prin I²C, un octet cu numărul fazei la fiecare tranziție;
- un slave care aprinde doar LED-urile corespunzătoare fazei primite și trece în galben intermitent dacă nu mai primește nimic timp de peste 2 s (stare sigură).

Proiectul nu are nevoie de asta, pentru că pinii unui singur Uno sunt suficienți. Varianta rămâne ca extindere posibilă.

## Surse
- Arduino Docs, BlinkWithoutDelay: https://docs.arduino.cc/built-in-examples/digital/BlinkWithoutDelay/
- Arduino Docs, Wire (I²C): https://docs.arduino.cc/language-reference/en/functions/communication/wire/
- Arduino Docs, SPI: https://docs.arduino.cc/language-reference/en/functions/communication/SPI/
- Arduino Docs, SoftwareSerial: https://docs.arduino.cc/learn/built-in-libraries/software-serial/
- Arduino Docs, Serial: https://docs.arduino.cc/language-reference/en/functions/communication/serial/
- Microchip, ATmega328P datasheet (secțiunile Electrical Characteristics, USART, SPI, TWI).
- avr-libc, `<util/atomic.h>`: https://www.nongnu.org/avr-libc/user-manual/group__util__atomic.html
