#include <SPI.h>// calls the libraries
#include <LoRa.h>
#define LORA_BAND 868E6

String xorKey = "E52"; // makes the secret key E52

unsigned long previousMillis = 0; // ms in unsigned long as it can be a large number, we will use millis as it is 
const long interval = 1000; // 1 second
int seconds = 0;
int minutes = 15;  // Change this to your current min
int hours = 14;    // Change this to your current hour

void xorEncryptDecrypt(String &message) {//does not return anything and then will change the message not a copy of the message
  int k = 0; // Position in the key
  for (int i = 0; i < message.length(); i++) {
    message[i] = message[i] ^ xorKey[k];
    k++;
    if (k == xorKey.length()) { // End of key reached, go back to the first letter
      k = 0;
    }
  }
}

void setup() {
  Serial.begin(9600);// set to this so the serial monitor display is english
  pinMode(LED_BUILTIN, OUTPUT); // the led thats built in will be written to so it can be turned on or off.
  while (!Serial); //waits till the serial is open
  Serial.println("LoRa Receiver"); // prints when serial is open

  if (!LoRa.begin(LORA_BAND)) {// starts lora withthe 868E6  and if its radio is not working it says the error.
    Serial.println("Starting LoRa failed!");
    while (1);
  }
}

void loop() {
  // Clock - print the time and "No Intrusion" every second
  unsigned long currentMillis = millis();// checks how long the system has been open for is ms
  if (currentMillis - previousMillis >= interval) {
    previousMillis = currentMillis;
    incrementTime();// adds 1 for every time a tick is done so 1000ms
    displayTime();// adds a 0 before numbers under 10.
  }

  // Check for a message from the IoT Sensor
  int packetSize = LoRa.parsePacket();// check if a packet has arrived. gives its size in bytes.
  if (packetSize) { // any number except 0 counts as true so it means a packet has arrived.
    String receivedMessage = "";

    while (LoRa.available()) {//repeat if there are bytes to be read
      receivedMessage += (char)LoRa.read();// reads one byte and add it to the end.
    }

    // Decrypt the received message
    xorEncryptDecrypt(receivedMessage);//decrypt the message that was sent.

    Serial.print("Received message: " + receivedMessage);
    Serial.print(" with RSSI ");
    Serial.println(LoRa.packetRssi());

    blinkLED(3); // Alert the administrator
  }
}
//sets time to get mins and hours using the seconds
void incrementTime() {
  seconds++;
  if (seconds >= 60) {
    seconds = 0;
    minutes++;
    if (minutes >= 60) {
      minutes = 0;
      hours++;
      if (hours >= 24) {
        hours = 0;
      }
    }
  }
}

void displayTime() {
  // Print the current time in HH:MM:SS format
  Serial.print("Time is: ");
  if (hours < 10) Serial.print("0");
  Serial.print(hours);
  Serial.print(":");
  if (minutes < 10) Serial.print("0");
  Serial.print(minutes);
  Serial.print(":");
  if (seconds < 10) Serial.print("0");
  Serial.print(seconds);
  Serial.println(" No Intrusion");
}
//times is a parameter a value passed in when the function is called so it blinks 3 times to alers the user.
void blinkLED(int times) {
  for (int i = 0; i < times; i++) {
    digitalWrite(LED_BUILTIN, HIGH); // Turn on the LED
    delay(100);
    digitalWrite(LED_BUILTIN, LOW);  // Turn off the LED
    delay(100);
  }
}