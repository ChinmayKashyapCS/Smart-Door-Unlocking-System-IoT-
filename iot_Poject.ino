#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Servo.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);
Servo myServo;

const int tsPin = 8;
const int ledPin = 2;
const int joyY = A0;
const int joyX = A1;
const int servoPin = 9;

int requiredTouches = 3;
int sequenceLength = 3;
String storedSequence[10];
int lock = 0;

void setup() {
  Serial.begin(9600);
  pinMode(tsPin, INPUT);
  pinMode(ledPin, OUTPUT);

  lcd.init();
  lcd.backlight();
  myServo.attach(servoPin);
  myServo.write(90);  // Locked position

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Configuring...");
  delay(1000);

  // Get number of touches
  Serial.println("Enter number of touches (1-10):");
  while (true) {
    while (!Serial.available());
    requiredTouches = Serial.parseInt();
    if (requiredTouches > 0 && requiredTouches <= 10) break;
    else if (requiredTouches <= 0 && requiredTouches > 10) Serial.println("Invalid input. Try 1-10.");
  }

  // Get sequence length
  Serial.println("Enter number of moves (1-10):");
  while (true) {
    while (!Serial.available());
    sequenceLength = Serial.parseInt();
    if (sequenceLength > 0 && sequenceLength <= 10) break;
    Serial.println("Invalid input. Try 1-10.");
  }

  // Record sequence
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Record sequence:");
  Serial.println("Now perform your sequence:");

  int recorded = 0;
  while (recorded < sequenceLength) {
    String move = readJoystickDirection();
    if (move != "") {
      storedSequence[recorded++] = move;
      Serial.print("Recorded: "); Serial.println(move);
      lcd.setCursor(0, 1);
      lcd.print(move + "         ");
      waitForNeutral();  // Wait until joystick returns to center
      delay(800);        // Delay between moves
    }
  }

  lcd.clear();
  lcd.print("Device Locked");
  Serial.println("🔒 Device Locked Begin by touching the sensor");
  delay(2000);
}

void loop() {
  int touchCount = 0;

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Touch to unlock:");
  lcd.setCursor(0, 1);
  lcd.print("Count: 0");

  while (touchCount < requiredTouches) {
    if (digitalRead(tsPin) == HIGH) {
      touchCount++;
      digitalWrite(ledPin, HIGH);
      lcd.setCursor(0, 1);
      lcd.print("Count: ");
      lcd.print(touchCount);
      Serial.print("Touch "); Serial.println(touchCount);
      delay(300);
      while (digitalRead(tsPin) == HIGH); // wait release
      delay(300);
    } else {
      digitalWrite(ledPin, LOW);
    }
  }

  // Start sequence check
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Enter pattern:");
  Serial.println("🔐 Enter your pattern to unlock");

  int step = 0;
  while (step < sequenceLength) {
    String move = readJoystickDirection();
    if (move != "") {
      if (move == storedSequence[step]) {
        Serial.print("✔ Correct: "); Serial.println(move);
        lcd.setCursor(0, 1);
        lcd.print("✔ "); lcd.print(move + "         ");
        step++;
      } else {
        Serial.print("❌ Incorrect: "); Serial.println(move);
        lcd.setCursor(0, 1);
        lcd.print("Wrong! Try again");
        step = 0;
        delay(1000);
        lcd.setCursor(0, 1);
        lcd.print("                ");
      }
      waitForNeutral();
      delay(800);
    }
  }

  // Unlock
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Unlocked!");
  Serial.println("✅ Device Unlocked!");

  if (lock == 0) {
    myServo.write(90); // Unlock position
    lock = 1;
    Serial.println("🔓 Unlocked");
  } else {
    myServo.write(0); // Lock position
    lock = 0;
    Serial.println("🔒 Locked again");
  }

  delay(3000);
}

String readJoystickDirection() {
  int yVal = analogRead(joyY);
  int xVal = analogRead(joyX);
  String dir = "";

  if (yVal < 400) dir = "UP";
  else if (yVal > 600) dir = "DOWN";
  else if (xVal > 600) dir = "LEFT";
  else if (xVal < 400) dir = "RIGHT";

  return dir;
}

void waitForNeutral() {
  while (true) {
    int yVal = analogRead(joyY);
    int xVal = analogRead(joyX);
    if (yVal >= 400 && yVal <= 600 && xVal >= 400 && xVal <= 600) {
      break;
    }
    delay(50);
  }
}
