# Pametna kanta za sortiranje mokrog i suvog otpada

Projekat iz predmeta Uvod u robotiku. Arduino otvara poklopac kada se ruka približi kanti. Predmet pada na platformu sa senzorom vlažnosti, a drugi servo naginje platformu prema odeljku za mokri ili suvi otpad.

## Članovi tima i zaduženja

| Član tima | Broj indeksa | Zaduženje |
| - | - | - |
| Filip Stevanović | RN 26/2024 | **Detekcija mokrog i suvog otpada** |
| Nikola Tomić | RN 83/2025 | **Automatsko otvaranje poklopca** |
| Milorad Filipović | RN 23/2024 | **Mehanizam za sortiranje i Wokwi šema** |

## Komponente

| Komponenta | Funkcija |
| - | - |
| Arduino ploča | Očitava senzore, donosi odluku i upravlja servima. |
| Ultrazvučni senzor udaljenosti tipa HC-SR04 | Prepoznaje približavanje ruke. |
| Analogni senzor vode sa priključcima `S`, `+` i `−` | Očitava vlažnost na površini koju predmet dodiruje. |
| Pozicioni servo od 180° | Podiže i spušta poklopac. |
| Servo od 360° sa neprekidnom rotacijom | Naginje platformu ka izabranom odeljku i okreće je nazad. |
| Breadboard i spojne žice | Razvode napajanje i zajedničku masu. |
| USB kabl | Povezuje Arduino sa računarom radi učitavanja programa i praćenja rada. |
| Kanta, poklopac, kartonska platforma i konac | Čine mehanički deo prototipa. |

## Šema povezivanja

| Deo | Kontakt | Veza |
| - | - | - |
| Arduino | `5V`, `GND` | Redovi `+` i `−` na breadboardu |
| Ultrazvučni senzor | `TRIG`, `ECHO` | Arduino `D12`, `D11` |
| Ultrazvučni senzor | `VCC`, `GND` | Redovi `+` i `−` na breadboardu |
| Senzor vode | `S` | Arduino `A0` |
| Senzor vode | `+`, `−` | Odgovarajući napon modula i zajednički `GND` |
| Servo poklopca | Signal | Arduino `D3` |
| Servo platforme | Signal | Arduino `D5` |
| Oba serva | Masa | Zajednički `GND` na breadboardu |
| Oba serva | Plus napajanja | Wokwi šina `+` od 5 V. Na fizičkoj kanti izvor mora da odgovara radnom naponu i potrebnoj struji serva. |

Ultrazvučni senzor je usmeren ka ruci ispred kante. Senzor vode je pričvršćen na platformu, sa izloženom površinom koju predmet dodiruje. Datoteka [wokwi/diagram.json](wokwi/diagram.json) sadrži šemu simulacije sa breadboardom.

## Kako sistem radi

1. **Detekcija ruke.** Arduino šalje impuls preko `TRIG` i meri trajanje impulsa na `ECHO`. Udaljenost dobija množenjem vremena sa brzinom zvuka i deljenjem sa dva, jer zvuk prelazi put do prepreke i nazad. Poklopac se otvara nakon dva validna merenja na najviše 15 cm, u razmaku od 70 ms.

2. **Merenje vlažnosti.** Posle otvaranja program čeka 4 sekunde da se ubaci predmet. Očitava `A0` osam puta i računa prosek. Dodir vlažnog predmeta menja provodljivost između staza senzora, što menja analogno očitavanje. Vrednost od 200 ili više trenutno se klasifikuje kao mokro, a niža vrednost kao suvo. Vrednost 200 je prag na analognoj skali.

3. **Sortiranje i povratak.** Servo platforme se okreće 250 ms u smeru izabranog odeljka. Program ga zaustavlja, čeka 2 sekunde da predmet sklizne, a zatim ga okreće 250 ms u suprotnom smeru. Povratak je približan jer projekat nema senzor položaja platforme.

4. **Zatvaranje.** Posle povratnog okretanja program čeka još 800 ms. Poklopac se zatvara kada ultrazvučni senzor dva puta uzastopno izmeri validnu udaljenost od najmanje 20 cm.

Merenje vlažnosti pokreće se jednom po otvaranju. Predmet treba da bude na senzoru kada istekne pauza od 4 sekunde. Za demonstraciju se ubacuje po jedan predmet u svakom ciklusu.

## Upravljanje servima i PWM

Biblioteka `Servo.h` šalje niz upravljačkih impulsa. Servo tumači širinu impulsa prema svom tipu.

- **Servo poklopca od 180°** dobija ciljni položaj. U projektu je `90` zatvoreni položaj, a `0` otvoreni.

- **Servo platforme od 360°** dobija komandu za smer i brzinu. `90` je neutralna komanda u ovom projektu, dok `105` i `75` zadaju suprotne smerove. Trajanje vrtnje određuje koliko će se platforma približno pomeriti.

- `attach()` uključuje upravljački signal na izabranom pinu. Kod platforme se nakon vrtnje zadaje neutralna komanda, a zatim `detach()` prekida slanje impulsa.

## Arduino IDE i Wokwi

### Fizička kanta

1. Otvoriti [PametnaKanta.ino](PametnaKanta/PametnaKanta.ino) u Arduino IDE-u.

2. Izabrati odgovarajući model ploče i port. Ako biblioteka Servo nedostaje, dodati je kroz Library Manager.

3. Postaviti platformu vodoravno i učitati kod. Otvoriti Serial Monitor na **9600 baud**.

4. Proveriti jedan suv i jedan mokar uzorak. U monitoru se prikazuju očitavanje sa `A0` i rezultat klasifikacije.

### Wokwi simulacija

Simulacija koristi potenciometar kao izvor analognog signala umesto senzora vode. Pozicioni servo vizuelno prikazuje nagib i povratak platforme, dok fizička kanta koristi vremensko upravljanje servom od 360°.

Za probu pokrenuti simulaciju, ostaviti potenciometar blizu minimuma i smanjiti udaljenost na oko 10 cm. Očekuje se ispis za suvi uzorak. Zatim vratiti udaljenost na oko 30 cm, pomeriti potenciometar prema maksimumu i ponovo zadati 10 cm. Očekuje se ispis za mokri uzorak.

## Izvorni kod fizičke kante

Kompletan program je i u zasebnoj datoteci [PametnaKanta.ino](PametnaKanta/PametnaKanta.ino).

\<details>
\<summary>Prikaži Arduino kod\</summary>

```cpp
#include <Servo.h>

const int PIN_TRIG = 12;
const int PIN_ECHO = 11;
const int PIN_POKLOPAC = 3;
const int PIN_KARTON = 5;
const int PIN_VLAGA = A0;

const float OTVORI_NA_CM = 15.0;
const float ZATVORI_OD_CM = 20.0;

const int POKLOPAC_ZATVOREN = 90;
const int POKLOPAC_OTVOREN = 0;

const int KARTON_STOP = 90;
const int BRZINA_KARTONA = 15;
const unsigned long VREME_PLUS_MS = 250;
const unsigned long VREME_MINUS_MS = 250;

const int PRAG_VLAGE = 200;
const bool MOKRO_DAJE_VECI_BROJ = true;

const unsigned long VREME_ZA_UBACIVANJE_MS = 4000;
const unsigned long VREME_ZA_PAD_MS = 2000;
const unsigned long PAUZA_POSLE_POVRATKA_MS = 800;

Servo poklopac;
Servo karton;

float ocitajUdaljenostCm() {
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);

  unsigned long odjek = pulseIn(PIN_ECHO, HIGH, 30000UL);
  float cm = odjek * 0.0343f / 2.0f;

  if (odjek == 0 || cm < 2.0f || cm > 400.0f) {
    return -1.0f;
  }

  return cm;
}

int ocitajVlaznost() {
  long zbir = 0;

  for (int i = 0; i < 8; i++) {
    zbir += analogRead(PIN_VLAGA);
    delay(20);
  }

  return zbir / 8;
}

void okreniKarton(bool plusSmer) {
  karton.attach(PIN_KARTON);

  if (plusSmer) {
    karton.write(KARTON_STOP + BRZINA_KARTONA);
    delay(VREME_PLUS_MS);
  } else {
    karton.write(KARTON_STOP - BRZINA_KARTONA);
    delay(VREME_MINUS_MS);
  }

  karton.write(KARTON_STOP);
  delay(40);
  karton.detach();
}

void sortirajPredmet() {
  int vlaznost = ocitajVlaznost();
  bool mokro;

  if (MOKRO_DAJE_VECI_BROJ) {
    mokro = vlaznost >= PRAG_VLAGE;
  } else {
    mokro = vlaznost <= PRAG_VLAGE;
  }

  Serial.print("Vlaznost A0: ");
  Serial.println(vlaznost);

  if (mokro) {
    Serial.println("MOKRO");
  } else {
    Serial.println("SUVO");
  }

  // Za mokro ide u plus smeru, a za suvo u minus smeru.
  okreniKarton(mokro);
  delay(VREME_ZA_PAD_MS);

  // Povratak ide u suprotnom smeru.
  okreniKarton(!mokro);
  Serial.println("Povratno okretanje zavrseno.");
}

void sacekajDaSeRukaUdalji() {
  int brojDalekihMerenja = 0;

  while (brojDalekihMerenja < 2) {
    float cm = ocitajUdaljenostCm();

    if (cm >= ZATVORI_OD_CM) {
      brojDalekihMerenja++;
    } else {
      brojDalekihMerenja = 0;
    }

    delay(70);
  }
}

void setup() {
  Serial.begin(9600);
  pinMode(PIN_TRIG, OUTPUT);
  digitalWrite(PIN_TRIG, LOW);
  pinMode(PIN_ECHO, INPUT);
  pinMode(PIN_VLAGA, INPUT);

  poklopac.attach(PIN_POKLOPAC);
  poklopac.write(POKLOPAC_ZATVOREN);
}

void loop() {
  float cm = ocitajUdaljenostCm();

  if (cm > 0 && cm <= OTVORI_NA_CM) {
    delay(70);
    cm = ocitajUdaljenostCm();

    if (cm > 0 && cm <= OTVORI_NA_CM) {
      poklopac.write(POKLOPAC_OTVOREN);
      Serial.println("Poklopac otvoren. Ubaci predmet i skloni ruku.");

      delay(VREME_ZA_UBACIVANJE_MS);
      sortirajPredmet();

      delay(PAUZA_POSLE_POVRATKA_MS);
      sacekajDaSeRukaUdalji();

      poklopac.write(POKLOPAC_ZATVOREN);
      Serial.println("Poklopac zatvoren.");
    }
  }

  delay(200);
}
```

\</details>

