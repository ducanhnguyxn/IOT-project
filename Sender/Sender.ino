#include <SPI.h> // this will add the librasry spi which is the wires the board uses to talk to its LoRa Radio
#include <LoRa.h>  // adds LoRa library 
#include <DHT.h> // Adds the adafruit dht library

#define DHTPIN 6          // the dhts data wire is pin 6
#define DHTTYPE DHT22     // tells the library that i use sensor DHT22
#define LORA_BAND 868E6   // this is the band which is 868mhz this is the legal band in uk lora send small data a long way on little power.

DHT dht(DHTPIN, DHTTYPE); // creates an object called dht on pin 6
String xorKey = "E52"; // makes the secret key E52

const int sensorPin = 7;  // the sensors ouput pin is 7 it is const as its pin value will never change.
int sensorState = 0;      // Stores the newest reading of the sensor as it is read every loop.
int previousState = HIGH; // Stores the reading from last loop. it starts at high as nothing is there so the next time you rfinger is put infront it is a nerw intrusion.
int counter = 0;          // Start at 0 this is the message sent counter. this goes up by one after the first message is sent counter++

unsigned long previousMillis = 0; // the time in ms of the the last clock tick. ms can be too large so it is an unsigned long.
const long interval = 1000; // 1 second. this is how often i add 1 second to the clock.
int seconds = 0;
int minutes = 15;  // Change this to your current min
int hours = 14;    // Change this to your current hour this will be my current start time when i do the demo.

void xorEncryptDecrypt(String &message) { // this is a function that dont give anything back the & means i change the message not a copy of the message.
  int k = 0; // Position of the decrepytion key we r at.
  for (int i = 0; i < message.length(); i++) { //this goes from i which is 0 to begin to the end of the key length.
    message[i] = message[i] ^ xorKey[k];// xor the key and put the result in the same place.
    k++;
    if (k == xorKey.length()) { // End of key reached, go back to the first letter
      k = 0; //reset key
    }
  }
}
//the xor will cycle the key d,2,2,d,2,2...every letter is stored as a ascii number and each is 8 bits xor will compare bit by bit. if they are the same it returns 0 if they are different it returns 1.

void setup() {
  Serial.begin(9600);// so seriual monitor can give outputi  can read.
  pinMode(sensorPin, INPUT);// read pin 7 not write to it so the sensor sends its input to the board.
  dht.begin();// starts the DHT22

  if (!LoRa.begin(LORA_BAND)) { // start at 868mhz to test a radio is working
    Serial.println("Starting LoRa failed!");
    while (1);//loops forever
  }
  // Nothing else is printed until an intrusion happens (Task 2 rule)
}

void loop() {
  // Clock - same as the Time worksheet
  unsigned long currentMillis = millis(); // gets the current time since turned on in ms delay would pause the boards which could make it miss a finger passing the sensor or sumthing.
  if (currentMillis - previousMillis >= interval) { //checks if 1000ms has passed since last tick
    previousMillis = currentMillis;// this is the new tick
    incrementTime();// adds one second to clock
  }

  // this part checks if the previous state is high and the current is low as this means the last was reset and now there is a finger infront so it can call the function to send the data.
  sensorState = digitalRead(sensorPin);//reads pin 7 low is object present . high = nothing there
  if (sensorState == LOW && previousState == HIGH) { // Only send when it changes from clear to detected
    sendIntrusion();// runs the funtion send instrusion.
  }
  previousState = sensorState;
}
// this gets the time if seconds go past 60 its makes a minute if mins go past 60 it logs 1 hr and so on..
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
// when there is a finger in front it reads all the data at that moment. temp humidity and intrusion number with counter.
void sendIntrusion() {
  float temperature = dht.readTemperature();
  float humidity = dht.readHumidity();
  counter++;

  // Build the message says the intrusion number the time in sec mins and hrs. 
  String message = "Intrusion " + String(counter) + " Time: ";
  if (hours < 10) message += "0";
  message += String(hours) + ":";
  if (minutes < 10) message += "0";
  message += String(minutes) + ":";
  if (seconds < 10) message += "0";
  message += String(seconds);
// if the dht22 is not working it will send NaN else it sends the temp in degree c
  if (!isnan(temperature)) {
    message += " Temperature: " + String(temperature) + " C";
  } else {
    message += " Temperature: failed";
  }
//same with huimidity
  if (!isnan(humidity)) {
    message += " Humidity: " + String(humidity) + " %";
  } else {
    message += " Humidity: failed";
  }

  Serial.println("Original message: " + message); // prints the message we just formed so it is displayed on the serial monitor

  // Encrypt and send
  xorEncryptDecrypt(message);// scrambles the message with the key d22
  LoRa.beginPacket();// starts a new radio cast
  LoRa.print(message);//Puts the encrypted msg into the packet
  LoRa.endPacket();//sends the packet to the other device

  Serial.println("Data sent: Encrypted message: " + message);// displayes the encrypted message.
}