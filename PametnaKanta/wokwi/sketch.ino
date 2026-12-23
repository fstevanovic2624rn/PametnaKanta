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

const int KARTON_RAVNO = 90;
const int KARTON_SUVO = 65;
const int KARTON_MOKRO = 115;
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

  karton.write(mokro ? KARTON_MOKRO : KARTON_SUVO);
  delay((mokro ? VREME_PLUS_MS : VREME_MINUS_MS) + 40);
  delay(VREME_ZA_PAD_MS);

  karton.write(KARTON_RAVNO);
  delay((mokro ? VREME_MINUS_MS : VREME_PLUS_MS) + 40);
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
  karton.attach(PIN_KARTON);
  karton.write(KARTON_RAVNO);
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
