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