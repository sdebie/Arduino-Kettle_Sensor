/*
 * ESP32-C3 Final Whistle Detector
 * Logic: Requires sustained frequency (1500-3600Hz) and Volume (>100)
 */

const int SENSOR_PIN = 3; 
const int LED1_PIN = 2;
const int LED2_PIN = 1;
const int LED3_PIN = 0;
const int RELAY_PIN = 4;

int led1Confidance = 0;
int led2Confidance = 0;
int led3Confidance = 0;

bool kettleBoil = false;
bool relayState = false;        // Current state of the light (On/Off)
unsigned long lastFlashTime = 0; // Timer for the flashing

const int sampleWindow = 100; // 100ms per sample
int centerPoint = 1700; //Default 1700

// UPDATED TUNING PARAMETERS (Mine)
const int MIN_VOL = 55;          // Lowered from 100 (catches the start of the whistle)
const int MAX_VOL = 100;
const int MIN_FREQ = 800;       // Lowered from 1500 (catches the 1200Hz dips)
const int MAX_FREQ = 3800;       // Slight bump up just in case
const int REQUIRED_CONFIDENCE = 5; // Trigger after 1 second instead of 2
const int MAX_CONFIDENCE = 30;

int confidenceScore = 0; // Tracks how long the whistle has been blowing

void setup() {
  Serial.begin(115200);
  delay(1000);

  pinMode(LED1_PIN, OUTPUT);
  pinMode(LED2_PIN, OUTPUT);
  pinMode(LED3_PIN, OUTPUT);

  digitalWrite(LED1_PIN, HIGH);
  digitalWrite(LED2_PIN, HIGH);
  digitalWrite(LED3_PIN, HIGH);
  delay(500);
  digitalWrite(LED1_PIN, LOW);
  digitalWrite(LED2_PIN, LOW);
  digitalWrite(LED3_PIN, LOW);
  
  // Auto-Calibration
//  Serial.println("Calibrating silence...");
//  long total = 0;
//  for(int i=0; i<1000; i++) {
//    total += analogRead(SENSOR_PIN);
//    delay(1);
//  }
//  centerPoint = total / 1000;
  Serial.print("Baseline: "); Serial.println(centerPoint);

  int ledConfidance = REQUIRED_CONFIDENCE / 3;
  led1Confidance = ledConfidance;
  led2Confidance = ledConfidance + ledConfidance;
  led3Confidance = REQUIRED_CONFIDENCE;

  Serial.print("led Confidance: "); Serial.println(ledConfidance);
  Serial.print("led 1 Confidance: "); Serial.println(led1Confidance);
  Serial.print("led 2 Confidance: "); Serial.println(led2Confidance);
  Serial.print("led 3 Confidance: "); Serial.println(led3Confidance);
  
}

void loop() {
  unsigned long startMillis = millis();
  unsigned int signalMax = 0;
  unsigned int signalMin = 4095;
  int zeroCrossings = 0;
  bool isAboveCenter = false;
  
  int threshold = 10; 
  int upper = centerPoint + threshold; 
  int lower = centerPoint - threshold;

  // 1. SAMPLE AUDIO
  while (millis() - startMillis < sampleWindow) {
    int sample = analogRead(SENSOR_PIN);
    if (sample > signalMax) signalMax = sample;
    if (sample < signalMin) signalMin = sample;

    if (sample > upper && !isAboveCenter) {
      isAboveCenter = true;
      zeroCrossings++;
    } else if (sample < lower && isAboveCenter) {
      isAboveCenter = false;
    }
  }

  // 2. CALCULATE
  int volume = signalMax - signalMin; 
  long frequency = (zeroCrossings * (1000 / sampleWindow)); 

  // 3. DECISION LOGIC
  bool validWhistle = (volume > MIN_VOL) && (volume < MAX_VOL)  && (frequency > MIN_FREQ) && (frequency < MAX_FREQ);

  if (validWhistle) {
    if ( confidenceScore < MAX_CONFIDENCE){
      confidenceScore++; // Whistle detected! Increase score.
    }
    Serial.print("Whistle Detected! Score: ");
    Serial.print(confidenceScore);
    Serial.print("  vol: ");
    Serial.print(volume);
    Serial.print("  freq: ");
    Serial.println(frequency);
  } else {
    // If silence or wrong frequency, decrease score slowly (or reset)
    if (confidenceScore > 0) confidenceScore--;
  }

  if (kettleBoil == false){
    if ((led1Confidance >= confidenceScore) || (led2Confidance >= confidenceScore) || (led3Confidance >= confidenceScore)){
      if (confidenceScore >= led1Confidance){
        //LED1 - ON
        digitalWrite(LED1_PIN, HIGH);
      }
      else{
        //LED - OFF
        digitalWrite(LED1_PIN, LOW);
      }
      if (confidenceScore >= led2Confidance){
        //LED1 - ON
        digitalWrite(LED2_PIN, HIGH);
      }
      else{
        //LED - OFF
        digitalWrite(LED2_PIN, LOW);
      }
      if (confidenceScore >= led3Confidance){
        //LED1 - ON
        digitalWrite(LED3_PIN, HIGH);
      }
      else{
        //LED - OFF
        digitalWrite(LED3_PIN, LOW);
      }
    }

    // 4. TRIGGER ACTION
    if (confidenceScore >= REQUIRED_CONFIDENCE) {
      Serial.println(">>> ALARM! KETTLE IS BOILING! <<<");   
      
      kettleBoil = true;
  
      //Set score to 30, so we have time to count it down
      confidenceScore = MAX_CONFIDENCE;
    }
  }
  else{
    // Check if 1000ms (1 second) has passed since last toggle
    if (millis() - lastFlashTime >= 1000) {
      lastFlashTime = millis(); // Reset timer
      relayState = !relayState; // Flip state (On -> Off, or Off -> On)
      digitalWrite(RELAY_PIN, relayState ? HIGH : LOW);
      Serial.print(relayState ? "Light ON - " : "Light OFF - ");
      Serial.println(confidenceScore);
    }
  }

  if (confidenceScore == 0){
    kettleBoil = false;
    digitalWrite(LED1_PIN, LOW);
    digitalWrite(LED2_PIN, LOW);
    digitalWrite(LED3_PIN, LOW);
    digitalWrite(RELAY_PIN, LOW);
  }
}
