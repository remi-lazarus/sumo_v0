#include <Arduino.h>

void setup()
{
    Serial.begin(9600);
    Serial.print("test");

}
void loop()
{
    Serial.print("Valeur capteur A5: ");
    Serial.println(analogRead(A5));
    delay(1000);
}