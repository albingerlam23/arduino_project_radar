/*
Namn: Första projektet
Skrivare: Albin Gerlam
Datum: 2026-01-28
Beskrivning: Detta program styr ett radarsystem med Arduino. Ett ultraljudssensor mäter avstånd till objekt medan 
ett servo sveper området. Informationen visas som en radar på en OLED-skärm. När ett objekt upptäcks nära aktiveras 
lysdioder, buzzer och fläkt, samt ett andra servo som låser och riktar sig mot objektet.
*/

// Bibliotek
#include <Servo.h>        // För att styra servomotorer
#include "U8glib.h"       // För OLED-skärmen
#include <Wire.h>         // I2C-kommunikation
#include <math.h>         // Matematiska funktioner (sin, cos, atan2)

// Radar-inställningar på OLED skärm
#define RADAR_BOX_X 0
#define RADAR_BOX_Y 32
#define RADAR_BOX_W 64
#define RADAR_BOX_H 32

// Radarens mittpunkt
#define RADAR_ORIGIN_X (RADAR_BOX_X + RADAR_BOX_W/2)
#define RADAR_ORIGIN_Y (RADAR_BOX_Y + RADAR_BOX_H - 2)

// Radarens maxradie
#define RADAR_RADIUS   (RADAR_BOX_W/2 - 2)

// Maxavstånd som visas på radar
#define MAX_RADAR_DISTANCE 80

// Skapar OLED-objekt (SSD1306, 128x64 via I2C)
U8GLIB_SSD1306_128X64 u8g(U8G_I2C_OPT_NO_ACK);

// Servon 
Servo myServo1;           // Radarservo
int servo1Pin = 5;

Servo myServo2;           // Mål-/fläktservo
int servo2Pin = 4;

// Lysdioder
const int led1 = 10;  // röd
const int led2 = 11;  // röd
const int led3 = 12;  // grön
const int led4 = 13;  // grön

//Ultraljud sensor
const int trigPin = 9;
const int echoPin = 8;

int distance;             // Senaste uppmätta avstånd

// Buzzer & fläkt
const int buzzer = 7;
const int fan = 2;

// Variabler
int pos = 0;                      // Servovinkel radar
int targetPos = 0;                // (används ej)
int lockedServo2Pos = -1;         // Låst vinkel för servo 2
bool objectLocked = false;        // Om ett objekt redan är låst


void setup() {
  Serial.begin(9600);
  Wire.begin();

  u8g.setFont(u8g_font_unifont);

  // Lysdioder
  pinMode(led1, OUTPUT);
  pinMode(led2, OUTPUT);
  pinMode(led3, OUTPUT);
  pinMode(led4, OUTPUT);

  // Ultraljud sensor
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);

  pinMode(buzzer, OUTPUT);

  // Koppla servon
  myServo1.attach(servo1Pin);
  myServo2.attach(servo2Pin);

  pinMode(fan, OUTPUT);
}


void loop() {

  // Sveper radarservot från 30° till 165°
  for (pos = 30; pos <= 165; pos += 10) {
    myServo1.write(pos);
    delay(10);

    // Mäter avståndet
    distance = measureDistance();
    Serial.println(distance);

    // LED och buzzer
    lightdistance();

    // Ritar radar på OLED
    oledWrite(distance, pos);
    delay(10);

    // Om objekt är nära
    if (distance > 0 && distance < 20) {

      // Lås bara ett objekt i taget
      if (!objectLocked) {

        // Omvandla servovinkel till radianer
        float angleRad = radians(pos);

        // Beräkna objektets position
        float x = (distance + 15) * cos(angleRad);
        float y = (distance + 15) * sin(angleRad);

        // Räkna ut vinkel för servo 2
        lockedServo2Pos = degrees(atan2(y, x));
        lockedServo2Pos = constrain(lockedServo2Pos, 0, 180);

        // Rikta servo 2 mot objektet
        myServo2.write(lockedServo2Pos);

        objectLocked = true;
      }

      // Starta fläkten
      digitalWrite(fan, HIGH);

    } else {
      // Inget objekt
      digitalWrite(fan, LOW);
      objectLocked = false;
    }
  }
}


// Mäter avstånd med ultraljudssensor
int measureDistance() {
  long duration;

  digitalWrite(trigPin, LOW);
  delay(2);

  // Skickar puls
  digitalWrite(trigPin, HIGH);
  delay(10);
  digitalWrite(trigPin, LOW);

  // Läser av returpuls
  duration = pulseIn(echoPin, HIGH);

  // Avstånd i cm
  return (duration * 0.0343) / 2;
}


// Anpassar avstånd till radar på OLED 
int mapDistanceToRadar(int d) {
  if (d > MAX_RADAR_DISTANCE) d = MAX_RADAR_DISTANCE;
  return map(d, 0, MAX_RADAR_DISTANCE, 4, RADAR_RADIUS);
}


// LED och buzzer beroende på avstånd 
int lightdistance() {
  distance = measureDistance();

  if (distance > 0 && distance < 20) {
    // Objekt nära ger rött ljus
    digitalWrite(led1, HIGH);
    digitalWrite(led2, HIGH);
    digitalWrite(led3, LOW);
    digitalWrite(led4, LOW);
  } else {
    // Objekt långt bort ger grönt ljus
    digitalWrite(led1, LOW);
    digitalWrite(led2, LOW);
    digitalWrite(led3, HIGH);
    digitalWrite(led4, HIGH);
  }

  // Buzzer
  if (distance > 0 && distance < 20) {
    tone(buzzer, 230);
  } else {
    noTone(buzzer);
  }
}


// Ritar radar på OLED
void oledWrite(int distance, int angle) {

  u8g.firstPage();
  do {
    u8g.setFont(u8g_font_courB12);

    // Text på OLED
    if (distance > 0 && distance < 20) {
      u8g.drawStr(70, 20, "DETECTED");
    } else {
      u8g.drawStr(70, 20, "CLEAR");
    }

    // Radar-rutan
    u8g.drawFrame(RADAR_BOX_X, RADAR_BOX_Y, RADAR_BOX_W, RADAR_BOX_H);

    // Servovinkel
    float a = radians(angle);

    // Linjelängd
    int lineLength;
    if (distance > 0 && distance < 20) {
      lineLength = mapDistanceToRadar(distance);
    } else {
      lineLength = RADAR_RADIUS;
    }

    // Linjens slutpunkt
    int endX = RADAR_ORIGIN_X + lineLength * cos(a);
    int endY = RADAR_ORIGIN_Y - lineLength * sin(a);

    // Rita radarlinje
    u8g.drawLine(RADAR_ORIGIN_X, RADAR_ORIGIN_Y, endX, endY);

  } while (u8g.nextPage());
}
