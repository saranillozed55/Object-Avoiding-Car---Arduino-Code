#include <Servo.h>

Servo rightMotor;
Servo leftMotor;

long duration; 
int distance;

const int triggerPin = 9;
const int echoPin = 8;
const int buttonPin = 6;

const int leftBlinker = 2;
const int rightBlinker = 4;
const int tiltPin = 7;

const int piezoPin = 5;

int leftDistance = 0;
int rightDistance = 0;

bool manual = false;
const int joyXPin = A0;
const int joyYPin = A1;
int joyXValue = 0;
int joyYValue = 0;
bool currentButtonState = LOW;
bool lastButtonState = LOW;

unsigned long lastTime = 0;
const unsigned long delayTime = 50;

//State machine here

enum CarState {FORWARD, REVERSING, CHECKLEFT, CHECKRIGHT, TURNLEFT, TURNRIGHT, STOPPED};
CarState currentState = FORWARD;

void setup()
{
  rightMotor.attach(13);
  leftMotor.attach(12);
  pinMode(buttonPin, INPUT);
  
  pinMode(rightBlinker, OUTPUT);
  pinMode(leftBlinker, OUTPUT);
  pinMode(tiltPin, INPUT_PULLUP); // Use INPUT_PULLUP becuase 
// the tilt ball pin has a built in tiny resistor, eliminates the need for an external resistor

  pinMode(piezoPin, OUTPUT);
  
  pinMode(triggerPin, OUTPUT);
  pinMode(echoPin, INPUT);
  Serial.begin(9600);
}
// (*turnFunction) is a function pointer
void turnWithBlinker(int blinkerPin, void (*turnFunction)()){
  while(getDistance() < 25){
	turnFunction();
    blink(blinkerPin);
  }
  stop();
}
void blink(int blinkerPin){
    for(int i =0; i < 2; i++){
    	digitalWrite(blinkerPin, HIGH);
    	tone(piezoPin, 440);
    	delay(200);
    	digitalWrite(blinkerPin, LOW);
    	noTone(piezoPin);
    	delay(200);
    }
}
      
void reverseTurn(void (*turnFunction)()) {
  if(turnFunction == turnLeft) {
	turnRight();
  }
  else {
	turnLeft();
  }
  delay(1000);
  stop();
}

int getDistance() {
  digitalWrite(triggerPin, LOW);
  delayMicroseconds(2);
  digitalWrite(triggerPin,HIGH);
  delayMicroseconds(10);
  digitalWrite(triggerPin,LOW);

  duration = pulseIn(echoPin, HIGH);
  return duration * 0.034 / 2;
  
}

void moveForward() {
  leftMotor.writeMicroseconds(1550); // Counterclockwise
  rightMotor.writeMicroseconds(1450); //clockwise
}

void stop() {
	leftMotor.writeMicroseconds(1500);
  	rightMotor.writeMicroseconds(1500);
}

void turnRight() {
	leftMotor.writeMicroseconds(1550);
  	rightMotor.writeMicroseconds(1550);
}

void turnLeft() {
	leftMotor.writeMicroseconds(1450);
  	rightMotor.writeMicroseconds(1450);
}

void reverse() {
	leftMotor.writeMicroseconds(1450);
  	rightMotor.writeMicroseconds(1550);
}


void loop()
{
  
  joyXValue = analogRead(joyXPin);
  joyYValue = analogRead(joyYPin);
  
  int read = digitalRead(buttonPin);
  
  int tilt = digitalRead(tiltPin);
  
  distance = getDistance(); //Distance in centimeters
  
  Serial.print("Distance: ");
  Serial.print(distance);
  Serial.println("cm");
  
  // Check the button State to swtich mode's
  if(read != lastButtonState){
    lastTime = millis();
  }
  
  if((millis() - lastTime) > delayTime){
    if(read != currentButtonState){
     currentButtonState = read; 
      if(currentButtonState == HIGH){
       manual = !manual; 
      }
    }
  }
  lastButtonState = read;
  
  // Checks if the cart is at a certian angle. Stops all code if it
  // is at that certain angle.
  if(tilt == HIGH){
   stop();
   currentState = STOPPED;
   tone(piezoPin, 300);
   return; //Stops the code from looping. Always check if it is tilting
  }
  else if(currentState == STOPPED){
    currentState = FORWARD;
    noTone(piezoPin);
  }
  // Shows the current state of the car.
 Serial.print("Current state: ");
  Serial.println(currentState);

  //Checks if the button is in manual mode. 
  // If False, run automatic obstacle avoiding mode
  // If True, run else and using joystick controls.
  if(manual == false){
    Serial.println("Automatic Mode");
  switch(currentState){
    case FORWARD:{
    	if(distance >= 25){
			moveForward();
        }
      	else if(distance <= 15){
        	stop();
          	delay(200);
          	currentState = CHECKLEFT;
        }
      	else{
          	stop();
          	delay(200);
        	currentState = REVERSING;
        }
      break;
    }
    
    case REVERSING: {
		reverse();
      	delay(1000);
      	stop();
      	currentState = CHECKLEFT;
      	break;
    }
    case CHECKLEFT:{
		blink(leftBlinker);
      	turnLeft();
      	delay(1000);
      	stop();
      	delay(200);
      	leftDistance = getDistance();
      	reverseTurn(turnLeft);
      	stop();
      	delay(200);
      	currentState = CHECKRIGHT;
      	break;
    }
    case CHECKRIGHT:{
		blink(rightBlinker);
      	turnRight();
      	delay(1000);
      	stop();
      	delay(200);
      	rightDistance = getDistance();
      	reverseTurn(turnRight);
      	stop();
      	delay(200);
      	if(leftDistance > rightDistance){
        currentState = TURNLEFT;
      	}
      	else{
        currentState = TURNRIGHT;
      	}
      break;
    }
    case TURNRIGHT:{
		turnWithBlinker(rightBlinker, turnRight);
      	currentState = FORWARD;
      	break;
    }
    case TURNLEFT: {
      	turnWithBlinker(leftBlinker, turnLeft);
      	currentState = FORWARD;
      	break;
    }
    case STOPPED:{
      	stop();
		break;
    }
  }
  } else {
    Serial.println("Manual Mode");
    // 255 move full forward from analogread 1023 to 255
    // -255 move full reverse
   	int forwardSpeed = map(joyYValue, 0, 1023, -255, 255);
    // Negative values turns left
    // Positive values turn right 
    int turnSpeed = map(joyXValue, 0, 1023, -255, 255);
    
    if(forwardSpeed > 100){
     	moveForward();
    }else if(forwardSpeed < -100){
     	reverse(); 
    }else if(turnSpeed >100) {
		turnRight();
      	blink(rightBlinker);
    }
    else if(turnSpeed < -100){
     	turnLeft(); 
     	blink(leftBlinker);
    }
    else{
     	stop(); 
    }
}
	delay(300);
}
