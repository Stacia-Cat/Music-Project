#include <Adafruit_MCP4725.h>
#include <Wire.h>
#include <VL53L1X.h>

// DAC
const int I2C_ADDR = 0x60;
Adafruit_MCP4725 dac;

// VL53L1X sensors;
// The number of sensors in your system.
const uint8_t sensorCount = 2;
// The Arduino pin connected to the XSHUT pin of each sensor.
const uint8_t xshutPins[sensorCount] = { 5, 6 };
VL53L1X sensors[sensorCount];

// Frequencies (in Hz)
/*const int F = 349;
const int G = 392;
const int A = 440;
const int BB = 466;
const int C = 523;*/

// Measure the communication speed with the DAC
unsigned long usPerCommand;
void calibrate() {
  usPerCommand = micros();
  for(int i = 0; i < 10; i++) {
    dac.setVoltage(0, false);  
  }
  usPerCommand = (micros() - usPerCommand)/10;
}

// Precalculated Voltage Buffer
const int BUFFER_SIZE = 128;
unsigned int voltages[BUFFER_SIZE];

void dacTone(unsigned long freq, int durationMs, int volume) {
  // Start time to keep track of the duration
  int startTime = millis();
 
  // Steps need to be a multiple of 4 to keep the sine form
  int raw_steps = 1000000 / (freq * usPerCommand);
  unsigned char steps = (raw_steps / 4) * 4;
  if(steps > BUFFER_SIZE) steps = BUFFER_SIZE;

  // Fill the rest of the time with an delay to achieve the frequency
  int delayUs = 1000000/freq/steps - usPerCommand;

  // Precalculate Sine Values (1 - 4095)
  float amp = volume / 100.0; //0.0 ... 1.0
  for(unsigned char i = 0; i < steps; i++) {
    voltages[i] = 2048 + sin(i*PI*2/steps) * 2047 * amp;
  }

  // Start Output
  while(millis()-startTime < durationMs) {
    for(unsigned char i = 0; i < steps; i++) {
      dac.setVoltage(voltages[i], false);
      delayMicroseconds(delayUs);
    }
  }

  dac.setVoltage(0, false);
}

// Play notes and add a small delay between them
void playNote(int freq, int duration, int volume) {
  //volume = 20; //от 0 до 100 в % (обычная регулировка громкости)
  dacTone(freq, duration, volume);
  Serial.print("Frequency ");
  Serial.println(freq);
  //delay(20);
}

void setup() {
  dac.begin(I2C_ADDR);
  
  calibrate();
  
  Serial.begin(115200);
  Wire.begin();
  Wire.setClock(400000); // use 400 kHz I2C

  /*sensor.setTimeout(500);
  if (!sensor.init())
  {
    Serial.println("Failed to detect and initialize sensor!");
    while (1);
  }
  sensor.setDistanceMode(VL53L1X::Long);
  sensor.setMeasurementTimingBudget(50000);
  sensor.startContinuous(100);*/
  // Disable/reset all sensors by driving their XSHUT pins low.
  for (uint8_t i = 0; i < sensorCount; i++)
  {
    pinMode(xshutPins[i], OUTPUT);
    digitalWrite(xshutPins[i], LOW);
  }
  // Enable, initialize, and start each sensor, one by one.
  for (uint8_t i = 0; i < sensorCount; i++)
  {
    // Stop driving this sensor's XSHUT low. This should allow the carrier
    // board to pull it high. (We do NOT want to drive XSHUT high since it is
    // not level shifted.) Then wait a bit for the sensor to start up.
    pinMode(xshutPins[i], INPUT);
    delay(10);
    sensors[i].setTimeout(500);
    if (!sensors[i].init())
    {
      Serial.print("Failed to detect and initialize sensor ");
      Serial.println(i);
      while (1);
    }

    // Each sensor must have its address changed to a unique value other than
    // the default of 0x29 (except for the last one, which could be left at
    // the default). To make it simple, we'll just count up from 0x2A.
    sensors[i].setAddress(0x2A + i);
    sensors[i].startContinuous(100);
  }
}

int recalc(int value)
{
  int L = 12; //amount of notes
  int dists[] = {48, 70, 92, 114, 136, 158, 180, 202, 224, 246, 268, 290}; //{48, 66, 84, 102, 120, 138, 156, 174, 192, 210, 228, 246, 264, 282};
  int x0 = 30; //minimal distance
  int xm = 295; //maximal distance
  int freqss[] = {261, 277, 294, 311, 330, 349, 370, 392, 415, 440, 466, 494/*, 523, 554*/}; //фиксированный набор нот
  int i = 0;
  while ((value >= dists[i]) and (i <= L))
  {
    i = i + 1;
  }
  return freqss[i];
}
int recalc2(int value)
{
  int dists[] = {30, 60, 90, 120, 150, 180, 210, 240, 270, 300};
  int levels[] = {0, 10, 20, 30, 40, 50, 60, 70, 80, 90, 100};
  int L = 11;
  int i = 0;
  while ((value >= dists[i]) and (i <= L))
  {
    i = i + 1;
  }
  return levels[i];
}

void loop() {
  //пересчитать диапазон
  int d1 = sensors[0].read(); //Distance for note
  int d2 = sensors[1].read(); //Distance for volume
  Serial.print("Distance F ");
  Serial.println(d1);
  Serial.print("Distance V ");
  Serial.println(d2);
  int w = recalc(d1); /*map(sensor.read(), 30, 295, 261, 587);*/ //какой ноте соответствует полученное значение
  int v = recalc2(d2);
  playNote(w, 250, v);
}
