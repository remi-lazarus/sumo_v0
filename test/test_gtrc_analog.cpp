#include <Arduino.h>

int seuil_lumiere = 300; // seuil de luminosité pour détecter une ligne noire;

void setup()
{
  Serial.begin(9600);
  Serial.print("test");

}
void loop()
{
  // put your main code here, to run repeatedly:
  if ( analogRead(A5) < seuil_lumiere ) {
    Serial.print("Valeur capteur A5: ");
    Serial.println(analogRead(A5));
    Serial.println("Noir détecté");
  } else {
    Serial.print("Valeur capteur A5: ");
    Serial.println(analogRead(A5));
    Serial.println("Blanc détecté");
  }
  delay(1000);
}