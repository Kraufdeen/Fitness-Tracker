/*

This code is meant to be used in a simple fitness tracker. It utilizes an accelerometer, barometer, OLED screen, Blynk App, 
and Wemos to track steps and flights of stairs climbed by its wearer. It also lets the user set a goal for their step count
and will inform the user through the Blynk App as well as on the OLED as to when their goal is met. The UI also includes a reset button,
which sets the step and stair count to 0.
*/

// Wire for I2C/OLED
#include <Wire.h>
//Accelerometer Library
#include <DFRobot_LIS2DH12.h>
// defines the accelerometer as acce
DFRobot_LIS2DH12 acce(&Wire,0x18);

//Global variables necessary to use Blynk UI
#define BLYNK_TEMPLATE_ID "TMPL264D_pPMM"
#define BLYNK_AUTH_TOKEN "FO5DFlY4pphMLhUiTCJImTVphF-g9Kni"
#define BLYNK_TEMPLATE_NAME "CTRL Freaks Wifi Test"
#define BLYNK_PRINT Serial
//Blynk Libraries
#include <ESP8266WiFi.h>
#include <BlynkSimpleEsp8266.h>


/*!
 * @brief Constructor 
 * @param pWire I2c controller
 * @param addr  I2C address(0x18/0x19)
 */

//Barometer Library
#include <DFRobot_BMP3XX.h>
//defines the barometer as sensor
DFRobot_BMP388_I2C sensor(&Wire, sensor.eSDOVDD);

// OLED Libraries
#include <SSD1306Ascii.h>
#include <SSD1306AsciiWire.h>

//defines the OLED, it's address and pin
SSD1306AsciiWire oled;
#define I2C_ADDRESS 0x3C
#define RST_PIN -1


//Wifi information needed for Blynk communication
char auth[] = BLYNK_AUTH_TOKEN;
// Your WiFi credentials.ph
// Set password to "" for open networks.
char ssid[] = "Arduino";         //WIFI NAME
char pass[] = "fitnesstracker";  //WIFI PWD

//step count variable
int steps = 0;
//accelerometer steady state minimum
long minimum1 = 0;
//accelerometer steady state maximum
long maximum1 = 0;
// boolen key used in step count algorithm
bool acc_key = 1;
// stair count variable
int stair_count = 0;
// variable measuring base altitude for stair count
float current_altitude = 0;
//variable measuring new altitude values for stair count
float new_altitude = 0;
// step goal variable initialized at 22 steps
int goal = 22;

//steady state function to determine max and min values for step count
void getSteadyState() {
  
  //sets x as a type long variable
  long x;
  //Get the acceleration in the x direction
  x = acce.readAccX(); 

  // sets the first x value as the default min
  minimum1 = x;
  // sets the first x value as the default max
  maximum1 = x;
  
  // for loop that will iterate a thousand times
  for (int i = 0; i < 1000; i++) {
    //Get the acceleration in the x direction
    x = acce.readAccX();
    if (x < minimum1) {
      // if x is lower than the minimum, it becomes the new minimum
      minimum1 = x;
    }
    if (x > maximum1) {
      // if x is higher than the maximum, it becomes the new maximum
      maximum1 = x;
    }
    delay(10);
  }
  
  delay(100);
}

//initizlizes the OLED design for variable input
void displayInit(){
  //sets the OLED to a basic font
  oled.setFont(Arial_bold_14);
  // clears the OLED in case there is anything remaining on-screen
  oled.clear();
  // prints the names of variables to be displayed, each on a new line
  oled.println(" Steps:");
  oled.println(" Stairs:");
  oled.println(" Goal:");
  // empties the V3 string, will later be used to indicate whether goal has been met
  Blynk.virtualWrite(V3, "     ");
}

//updates the OLED with current variable each time it is called
void displayWrite(){

  /* 
  For each variable, the oled cursor is set to the desired postion,
  the variable is printed,
  the rest of the line is cleared,
  and we move on to the next variable*/

  oled.setCursor(90,0);
  oled.print(steps);
  oled.clearToEOL();
  oled.setCursor(90,2);
  oled.print(stair_count);
  oled.clearToEOL();
  oled.setCursor(80,4);
  oled.print(goal);
  oled.clearToEOL();
}

// checks whether the goal has been accomplished 
void checkGoal(){
  // executes when goal has been met
  if (steps >= goal){
    // updates the Blynk app
    Blynk.virtualWrite(V3, "Goal Achieved!!");
    //sets OLED cursor to bottom line
    oled.setCursor(10,6);
    // prints goal achieved message on OLED
    oled.print("Goal Achieved!!");
    //clears the rest of the line
    oled.clearToEOL();
  }
  // executes when goal has not been met
  else{
    // iupdate the Blynk app encouraging user to continue
    Blynk.virtualWrite(V3, "Keep on walking");
    // set OLED cursor to bottom line
    oled.setCursor(2,6);
    // empties text from bottom line
    oled.clearToEOL();
    oled.print("                             ");
    oled.clearToEOL();
  }
}

void setup() {
  // intializes serial monitor
  Serial.begin(115200);
  //initializes wire for I2C
  Wire.begin();
  Wire.setClock(400000L);
  // intializes Blynk App
  Blynk.begin(auth, ssid, pass, "blynk.cloud", 80);

  // initializes accelerometer
  while(!acce.begin()){
     Serial.println("Initialization failed, please check the connection and I2C address settings");
     delay(1000);
  }
  acce.setRange(/*Range = */DFRobot_LIS2DH12::eLIS2DH12_16g);
  acce.setAcquireRate(/*Rate = */DFRobot_LIS2DH12::eLowPower_10Hz);
  delay(1000);

  // initializes barometer
  int rslt;
  while (ERR_OK != (rslt = sensor.begin())) {
    if (ERR_DATA_BUS == rslt) {
      Serial.println("Data bus error!!!");
    } else if (ERR_IC_VERSION == rslt) {
      Serial.println("Chip versions do not match!!!");
    }
  }

  //OLED initialization
#if RST_PIN >= 0
  oled.begin(&Adafruit128x64, I2C_ADDRESS,RST_PIN);
#else //RST_PIN >= 0
  oled.begin(&Adafruit128x64, I2C_ADDRESS);
#endif

  // initialize the OLED display
  displayInit();
  // get Steady State values for upcoming loop
  getSteadyState();
  // record baseline altitude for upcoming loop
  current_altitude = sensor.readAltitudeM();

}

// Executes when the value of virtual pin 1 (Step Goal) changes
BLYNK_WRITE(V1) {
  // update goal to reflect user input
  goal = param.asInt();
  // check whether inputted goal is met
  checkGoal();
  // display updated goal on OLED
  displayWrite();
}

// Executes when the value of V4 (Reset Button) changes
BLYNK_WRITE(V4) 
{
  // reset step count to 0  
  steps = 0;
  // reset stair count to 0
  stair_count = 0;
}

void loop() {
  // runs the Blynk app
  Blynk.run();
  // intializes x as a type long variable to record acceleration
  long x;
  // records current acceleration
  x = acce.readAccX();
  //executes if the acc_key is True
  if (acc_key) {
    // executes if the acceleration is outside the steady states
    if (x > maximum1 || x < minimum1) {
      // records a step 
      steps = steps + 1;  
      //sets the key to false
      acc_key = 0;
    }
    //executes when the acc_key is false
  } else {
    // executes if the acceleration is within the steady states
    if (x <= maximum1 && x >= minimum1) {
      // sets the key to True
      acc_key = 1;
      
    }
  }

  //records the new altitude 
  new_altitude = sensor.readAltitudeM();
  //executes if the new altitude is 3 meters higher than the previous baseline altitude
  if ((current_altitude + 3) <= new_altitude) {
    // records a flight of stairs
    stair_count = stair_count + 1;
    // updates the new altitude as the current altitude
    current_altitude = new_altitude;
  } 
  //executes if the new altitudes is 2 meters lower than the previous baseline altitude
  // signifies user has gone down stairs
  else if ((current_altitude - 2) >= new_altitude) {
    // updates new altitude to current 
    current_altitude = new_altitude;
  }

  // updates the Blynk app with steps and the stair count
  Blynk.virtualWrite(V0, steps);
  Blynk.virtualWrite(V2, stair_count);
  //updates the variables in the OLED
  displayWrite();
  // checks whether the step goal has been met
  checkGoal();

}
