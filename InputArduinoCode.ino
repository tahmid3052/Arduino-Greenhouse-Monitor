#include <Wire.h>

//Constants
const int TEMP_PIN = A1;   // TMP36 Temperature sensor pin
const int LDR_PIN = A0;  // Light sensor pin
const int POT_PIN = A2; // Potentiometer input pin
const int MODE_BUTTON_PIN = 4;  // Button pin for switching modes
const int SLAVE_ADDRESS = 0x08;  // I2C address of the display/control arduino
const float V_REF = 5.0;   // Reference voltage
//Variables
int potMode = 0;                    
float currentTempC = 0.0; // Most recent temperature reading
int currentLightLevel = 0; // Most recent light reading
float activeThresholdValue = 0.0; // Current threshold depending on the mode

//Debounce logic for mode button
int buttonState = HIGH;              
int lastButtonState = HIGH;
unsigned long lastDebounceTime = 0;
unsigned long debounceDelay = 50;   // Debounce delay ms

//Arduino setup
void setup() {
  Serial.begin(9600);
  Wire.begin(); // Start I2C as master
  pinMode(MODE_BUTTON_PIN, INPUT_PULLUP);  // Enable internal pull-up for button
  Serial.println("Sensor Hub Ready");
}

void loop() {
  //Read sensors
  readTemperature();
  readLight();

  //Handle button press and switch mode
  handleButton();

  //Update threshold from potentiometer based on mode
  readPotentiometerAndSetThreshold();

  //Send current readings and threshold to the slave
  sendDataToSlave();

  delay(200);  // Small delay for spam
}

//Read and convert temperature from TMP36
void readTemperature() {
  int sensorVal = analogRead(TEMP_PIN);
  float voltage = (sensorVal / 1023.0) * V_REF;
  currentTempC = (voltage - 0.5) * 100.0;
}

//Read raw light value from LDR
void readLight() {
  currentLightLevel = analogRead(LDR_PIN);
}

//Check for valid button press and toggle mode
void handleButton() {
  int reading = digitalRead(MODE_BUTTON_PIN);

  if (reading != lastButtonState) {
    lastDebounceTime = millis();
  }

  if ((millis() - lastDebounceTime) > debounceDelay) {
    if (reading != buttonState) {
      buttonState = reading;
      if (buttonState == LOW) {
        potMode = 1 - potMode;    // Toggle mode
        Serial.print("Mode: ");
        Serial.println(potMode == 0 ? "Temp" : "Light");
      }
    }
  }

  lastButtonState = reading;
}

//Convert pot value to threshold based on current mode
void readPotentiometerAndSetThreshold() {
  int potVal = analogRead(POT_PIN);

  if (potMode == 0) {
    activeThresholdValue = map(potVal, 0, 1023, 150, 350) / 10.0;  // Temp: 15-35 deg C
  } else {
    activeThresholdValue = map(potVal, 0, 1023, 50, 900);  // Light: 50–900
  }
}

//Format and send data packet to slave via I2C
void sendDataToSlave() {
  char dataBuffer[50];  // Full formatted output
  char tempStr[6]; // Temp as string
  dtostrf(currentTempC, 4, 1, tempStr);

  char threshStr[6];  // Thresshold as string
  if (potMode == 0) {
    dtostrf(activeThresholdValue, 4, 1, threshStr);
  } else {
    itoa((int)activeThresholdValue, threshStr, 10);
  }

  //Final message format: "T:<temp> L:<light> M:<mode> V:<threshold>"
  sprintf(dataBuffer, "T:%s L:%d M:%d V:%s",
          tempStr,
          currentLightLevel,
          potMode,
          threshStr);

  Wire.beginTransmission(SLAVE_ADDRESS);
  Wire.write(dataBuffer);
  Wire.endTransmission();
}
