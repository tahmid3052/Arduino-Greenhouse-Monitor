#include <Wire.h>
#include <LiquidCrystal.h>

//Constants
const int SLAVE_ADDRESS = 0x08;
const int LCD_COLS = 16;
const int LCD_ROWS = 2;

//Pin Definitions
const int LCD_RS_PIN = A1;
const int LCD_EN_PIN = A2;
const int LCD_D4_PIN = 11;
const int LCD_D5_PIN = 12;
const int LCD_D6_PIN = 2;
const int LCD_D7_PIN = 3;

const int PIEZO_PIN = 5;
const int RGB_R_PIN = 8;
const int RGB_G_PIN = 9;
const int RGB_B_PIN = 7;


//Variables
volatile bool newDataAvailable = false;
char receivedData[50];

//Variables to store parsed data received from master
float receivedTempC = 0.0;
int receivedLightLevel = 0;
int receivedPotMode = 0;
float receivedThresholdValue = 0.0;

//Initialize LCD object
LiquidCrystal lcd(LCD_RS_PIN, LCD_EN_PIN, LCD_D4_PIN, LCD_D5_PIN, LCD_D6_PIN, LCD_D7_PIN);

//Arduino setup
void setup() {
  Serial.begin(9600);
  Wire.begin(SLAVE_ADDRESS);
  Wire.onReceive(receiveEvent);

  //Initialize LCD using the standard library for parallel connection
  lcd.begin(LCD_COLS, LCD_ROWS);
  lcd.clear();
  lcd.print("Greenhouse Mon");
  lcd.setCursor(0, 1);
  lcd.print("Initializing...");

  //Set output pins for LEDs and buzzer
  pinMode(PIEZO_PIN, OUTPUT);
  noTone(PIEZO_PIN);
  pinMode(RGB_R_PIN, OUTPUT);
  pinMode(RGB_G_PIN, OUTPUT);
  pinMode(RGB_B_PIN, OUTPUT);

  //Set initial LED state
  setRGBColor(0, 255, 0);

  Serial.println("Arduino 2: Display/Control Initialised (Parallel LCD - Final Pins)");
  delay(1000);
}

void loop() {
  //Check if the I2C interrupt has set the flag indicating new data
  if (newDataAvailable) {
    newDataAvailable = false;

    //Attempt to parse the received data string
    if (parseReceivedData()) {
        //If parsing is successful, update the LCD display
        updateDisplay();
        //Check the sensor values against the received thresholds and control outputs
        checkThresholds();
    } else {
        //If parsing fails, print an error to serial and to LCD
        Serial.println("Error parsing received data.");
        lcd.clear();
        lcd.print("Data Error");
    }
  }
}

//I2C receive event handler
void receiveEvent(int howMany) {
  int i = 0;
  //Read all available bytes from the I2C buffer into our character array
  while (Wire.available() && i < sizeof(receivedData) - 1) {
    receivedData[i] = Wire.read();
    i++;
  }
  receivedData[i] = '\0';
  newDataAvailable = true;
}

//Function to parse the received data string
bool parseReceivedData() {
  char tempStr[6];
  char threshStr[6];

  //Use sscanf to extract values based on the format string
  int result = sscanf(receivedData, "T:%s L:%d M:%d V:%s",
                      tempStr,
                      &receivedLightLevel,
                      &receivedPotMode,
                      threshStr);

  //Check if all 4 expected items were successfully parsed
  if (result == 4) {
      //Convert the string parts back to their correct numeric types
      receivedTempC = atof(tempStr);
      //Convert threshold string based on the mode received
      if (receivedPotMode == 0) {
          receivedThresholdValue = atof(threshStr);
      } else {
          receivedThresholdValue = atoi(threshStr);
      }
      return true;
  } else {
      //Parsing failed, print debug info
      Serial.print("sscanf failed, result="); Serial.println(result);
      Serial.print("Received raw: "); Serial.println(receivedData);
      return false;
  }
}


//Function to Update the LCD Display with current data
void updateDisplay() {
  lcd.clear();

  //Line 1: Display temperature and light level
  lcd.setCursor(0, 0);
  lcd.print("T:");
  lcd.print(receivedTempC, 1);
  lcd.print("C ");

  lcd.setCursor(8, 0);
  lcd.print(" L:");
  lcd.print(receivedLightLevel);

  //Line 2: Display current mode and threshold value being set
  lcd.setCursor(0, 1);
  if (receivedPotMode == 0) {
    lcd.print("Thr T:");
    lcd.print(receivedThresholdValue, 1);
  } else {
    lcd.print("Thr L:");
    lcd.print((int)receivedThresholdValue);
  }
}

//Function to check thresholds and control LED/piezo outputs
void checkThresholds() {
  bool tempAlert = false;
  bool lightAlert = false;

  //Determine if alerts should be active based on current mode and thresholds
  if (receivedPotMode == 0 && receivedTempC > receivedThresholdValue) {
     tempAlert = true;
  }
  if (receivedPotMode == 1 && receivedLightLevel < receivedThresholdValue) {
     lightAlert = true;
  }

  //Control LED and piezo based on alert status
  if (tempAlert) {
     setRGBColor(255, 0, 0);
     triggerBuzzer(150);
  } else if (lightAlert) {
     setRGBColor(0, 0, 255);
     triggerBuzzer(150);
  } else {
     setRGBColor(0, 255, 0);
     noTone(PIEZO_PIN);
  }
}

//Function to set LED color
void setRGBColor(int red, int green, int blue) {
  //Assuming common cathode LED (HIGH = on). Adjust if common anode.
   digitalWrite(RGB_R_PIN, red > 127 ? HIGH : LOW);
   analogWrite(RGB_G_PIN, green);
   digitalWrite(RGB_B_PIN, blue > 127 ? HIGH : LOW);
}

//Function to trigger piezo  briefly
void triggerBuzzer(int durationMs) {
  //Play a 1kHz tone for the specified duration on the correct pin
  tone(PIEZO_PIN, 1000, durationMs);
}
