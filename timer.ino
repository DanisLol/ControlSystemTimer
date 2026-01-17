/*
This project is creating a timer device. User can increment the hour/minutes using the buttons on the LCD Shield
The user can press the select button for the timer to start. The user can view how much time is left or press an independent button
for the screen to show the real time. When the time ends, the timer is going to start flashing and making a noise.
To stop it, the user has to make a sound louder than the noise from the timer
*/

//LCD Shield
#include <Wire.h> 
#include "Ultrasonic.h"
#include <LiquidCrystal.h>
#define btnRIGHT 0
#define btnUP 1
#define btnDOWN 2
#define btnLEFT 3
#define btnSELECT 4
#define btnNONE 5
LiquidCrystal lcd(8, 9, 4, 5, 6, 7);
int lcd_key = 0;
int adc_key_in = 0;

//Time:
int minutes = 0;
int hour = 0;
int setHour = 0;
int setMinute = 0;

//Neopixel:
#include <Adafruit_NeoPixel.h>
#define LED_PIN 13
#define LED_COUNT 16
Adafruit_NeoPixel ring(LED_COUNT, LED_PIN, NEO_RGB + NEO_KHZ800);

//Button:
const int button = 11;
int buttonState = 0;
//boolean value for considering which screen to show (either the set time or the real-time)
bool c = true;

//Buzzer:
#define NOTE_C4 262
const int buzzer = 3;

//Microphone:
const int microphonePin= A2;
const int threshold= 25;//the microphone threshold sound level at which the timer will go off
int mn = 1024;
int mx = 0;
int delta = 0;

//Real-time clock:
#include <DS3231.h>
DS3231 rtc(SDA, SCL);

//Function for reading which button is pressed
int read_LCD_buttons() {
  adc_key_in = analogRead(0);  // read the value from the sensor
  // my buttons when read are centered at these valies: 0, 144, 329, 504, 741
  // we add approx 50 to those values and check to see if we are close
  if (adc_key_in > 1500) return btnNONE;  // We make this the 1st option for speed reasons since it will be the most likely result
  if (adc_key_in < 50) return btnRIGHT;
  if (adc_key_in < 195) return btnUP;
  if (adc_key_in < 380) return btnDOWN;
  if (adc_key_in < 600) return btnLEFT;
  if (adc_key_in < 800) return btnSELECT;
  return btnNONE;
}

//Shwoing the time that is set by the user
void showSetTime(){
  lcd.clear();
  lcd.setCursor(0, 1);
  lcd.print("Minutes: ");
  lcd.print(minutes);
  lcd.setCursor(0,0);
  lcd.print("Hour: ");
  lcd.print(hour);
}


//Real Time
void showRealTime(){
  lcd.clear();
  rtc.begin();
  lcd.setCursor(0,0);
  lcd.print("Time:  ");
  lcd.print(rtc.getTimeStr());
}



void setup() {
  //button:
  pinMode(button, INPUT_PULLUP);

  //Real time clock
  rtc.begin(); // Initialize the rtc object
 rtc.setTime(14, 2, 0);     // Set the time to 12:00:00 (24hr format)]

  lcd.begin(16, 2);  // start the library
  
  //Sound
  pinMode (buzzer, OUTPUT);

  //LED Ring
  ring.begin();           
  ring.show();
  ring.setBrightness(50); 

  Serial.begin(9600);

}

void loop() {

  buttonState = digitalRead(button);
  lcd_key = read_LCD_buttons();  
  lcd.setCursor(0, 1);
  lcd.print("Minutes: ");
  lcd.print(minutes);
  lcd.setCursor(0,0);
  lcd.print("Hour: ");
  lcd.print(hour);
  switch (lcd_key)  // depending on which button was pushed, we perform an action
  {
    case btnRIGHT:
    {
      hour++;
      Serial.println("Hour up");
      break;
    }
    case btnLEFT:
    {
      if(hour > 0){
        hour--;
        Serial.println("Hour down");
      }
      break;
    }

    case btnUP:
      {
        minutes++;
        Serial.println("up");
        break;
      }
    case btnDOWN:
      {
        Serial.println("down");
        if(minutes > 0){
          minutes--;
        }
        else if(hour > 0 && minutes == 0){
          hour--;
          minutes = 59;
        }
        break;
      }
    case btnSELECT:
    {
        Serial.println("Selected");
        tone(buzzer, NOTE_C4, 125);
        while(hour > 0 || minutes > 0){
          if(hour > 0 && minutes == 0){
            hour--;
            minutes = 59;
            showSetTime();
          }
          while(minutes > 0){
              for(int i = 0; i < 60; i++){
                buttonState = digitalRead(button);
                //When the independent button is not pressed, show the setting screen
                if(c){
                  Serial.println("normal screen");
                  showSetTime();
                }
                //When the independent button is pressed, show real-time
                if(!c){
                  showRealTime();
                }
                if(buttonState == 0 && c){
                  Serial.println("Real Time");
                  c = false;
                  showRealTime();
                }
                else if(buttonState == 0){
                  c = true;
                }
                Serial.println(i);
                delay(1000); 
              }
              Serial.println("1 minute passed");
              minutes--;
          }
        }
        
      //the timer makes a noise and starts flashing:
      Serial.println("RINGRINGRINGINGINGINGINIGNIGGING");
      Serial.println(delta);
        
      //While the sound user makes is lower than the threshold, alarm keeps making a noise and start flashing
      while(delta < threshold){
        //LED Ring flashes
         for(int i = 0; i < ring.numPixels(); i++){
          ring.setPixelColor(i, random(255), random(255), random(255), 0);
          ring.show();
          delay(50);
        }
        for(int i = ring.numPixels()-1; i >= 0; i--){
            ring.setPixelColor(i, 0, 0, 0, 0);
            ring.show();
            delay(50);
        }
        //Ringing:
        tone (buzzer, NOTE_C4, 2500);

        //Getting input values for sound 
        for (int i = 0; i < 100; ++i) {
          int val = analogRead(microphonePin);
          mn = min(mn, val);
          mx = max(mx, val);
        }
        delta = mx - mn;
      }
        break;
    }
  }
  //If minutes go over 60, turn it into an hour
  if(minutes == 60){
    lcd.clear();
    minutes = 0;
    hour++;
  }
  delay(1000);
}

