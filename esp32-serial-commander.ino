/*
 * ESP32-S3 Serial Command Controller
 * 
 * This sketch allows control of ESP32 pins via serial commands.
 * Commands are stored in flash memory (PROGMEM) to save RAM.
 * 
 * Hardware: Arduino Nano ESP32 (ESP32-S3)
 * License: MIT
 */

#include <Arduino.h>

// Command strings stored in flash memory to save RAM
const char CMD_PIN[] PROGMEM = "pin";
const char CMD_HIGH[] PROGMEM = "high";
const char CMD_LOW[] PROGMEM = "low";
const char CMD_HELP[] PROGMEM = "help";
const char CMD_STATUS[] PROGMEM = "status";
const char CMD_PINMODE[] PROGMEM = "pinmode";
const char CMD_INPUT[] PROGMEM = "input";
const char CMD_OUTPUT[] PROGMEM = "output";
const char CMD_READ[] PROGMEM = "read";

// Response strings in flash memory
const char MSG_WELCOME[] PROGMEM = "\n=== ESP32-S3 Serial Commander ===";
const char MSG_READY[] PROGMEM = "Ready for commands. Type 'help' for available commands.\n";
const char MSG_UNKNOWN[] PROGMEM = "Unknown command. Type 'help' for available commands.";
const char MSG_INVALID_PIN[] PROGMEM = "Invalid pin number.";
const char MSG_SET_HIGH[] PROGMEM = "Set to HIGH";
const char MSG_SET_LOW[] PROGMEM = "Set to LOW";
const char MSG_SET_OUTPUT[] PROGMEM = "Set to OUTPUT mode";
const char MSG_SET_INPUT[] PROGMEM = "Set to INPUT mode";

const char HELP_TEXT[] PROGMEM = R"(
Available Commands:
------------------
pin <num> high          - Set pin to HIGH
pin <num> low           - Set pin to LOW
pin <num> read          - Read digital value from pin
pinmode <num> output    - Set pin mode to OUTPUT
pinmode <num> input     - Set pin mode to INPUT
status                  - Show system status
help                    - Show this help message

Examples:
  pin 13 high
  pin 13 low
  pinmode 13 output
  pin 2 read
)";

#define MAX_COMMAND_LENGTH 64
char commandBuffer[MAX_COMMAND_LENGTH];
uint8_t bufferIndex = 0;

// Helper function to read strings from PROGMEM
void printProgmem(const char* str) {
  char buffer[128];
  strcpy_P(buffer, str);
  Serial.println(buffer);
}

void printProgmemNoNewline(const char* str) {
  char buffer[128];
  strcpy_P(buffer, str);
  Serial.print(buffer);
}

// Compare a string with a PROGMEM string (case insensitive)
bool compareProgmem(const char* str, const char* progmemStr) {
  char buffer[32];
  strcpy_P(buffer, progmemStr);
  return strcasecmp(str, buffer) == 0;
}

// Validate pin number for ESP32-S3
bool isValidPin(int pin) {
  // Arduino Nano ESP32 available GPIO pins
  // Avoid: 19, 20 (USB), 43, 44 (UART)
  if (pin < 0 || pin > 48) return false;
  if (pin == 19 || pin == 20 || pin == 43 || pin == 44) return false;
  return true;
}

void setup() {
  Serial.begin(115200);
  delay(1000); // Wait for serial to initialize
  
  printProgmem(MSG_WELCOME);
  printProgmem(MSG_READY);
}

void processCommand(char* cmd) {
  // Convert to lowercase for easier parsing (except preserve original for display)
  char* token = strtok(cmd, " \t\n\r");
  
  if (token == NULL) {
    return; // Empty command
  }
  
  // Help command
  if (compareProgmem(token, CMD_HELP)) {
    printProgmem(HELP_TEXT);
    return;
  }
  
  // Status command
  if (compareProgmem(token, CMD_STATUS)) {
    Serial.println("\n=== System Status ===");
    Serial.print("Free Heap: ");
    Serial.print(ESP.getFreeHeap());
    Serial.println(" bytes");
    Serial.print("Chip Model: ");
    Serial.println(ESP.getChipModel());
    Serial.print("CPU Frequency: ");
    Serial.print(ESP.getCpuFreqMHz());
    Serial.println(" MHz");
    return;
  }
  
  // Pin command: pin <num> <high|low|read>
  if (compareProgmem(token, CMD_PIN)) {
    token = strtok(NULL, " \t\n\r");
    if (token == NULL) {
      Serial.println("Usage: pin <num> <high|low|read>");
      return;
    }
    
    int pinNum = atoi(token);
    if (!isValidPin(pinNum)) {
      printProgmem(MSG_INVALID_PIN);
      return;
    }
    
    token = strtok(NULL, " \t\n\r");
    if (token == NULL) {
      Serial.println("Usage: pin <num> <high|low|read>");
      return;
    }
    
    if (compareProgmem(token, CMD_HIGH)) {
      pinMode(pinNum, OUTPUT);
      digitalWrite(pinNum, HIGH);
      Serial.print("Pin ");
      Serial.print(pinNum);
      Serial.print(": ");
      printProgmem(MSG_SET_HIGH);
    }
    else if (compareProgmem(token, CMD_LOW)) {
      pinMode(pinNum, OUTPUT);
      digitalWrite(pinNum, LOW);
      Serial.print("Pin ");
      Serial.print(pinNum);
      Serial.print(": ");
      printProgmem(MSG_SET_LOW);
    }
    else if (compareProgmem(token, CMD_READ)) {
      int value = digitalRead(pinNum);
      Serial.print("Pin ");
      Serial.print(pinNum);
      Serial.print(" = ");
      Serial.println(value ? "HIGH" : "LOW");
    }
    else {
      Serial.println("Usage: pin <num> <high|low|read>");
    }
    return;
  }
  
  // Pinmode command: pinmode <num> <input|output>
  if (compareProgmem(token, CMD_PINMODE)) {
    token = strtok(NULL, " \t\n\r");
    if (token == NULL) {
      Serial.println("Usage: pinmode <num> <input|output>");
      return;
    }
    
    int pinNum = atoi(token);
    if (!isValidPin(pinNum)) {
      printProgmem(MSG_INVALID_PIN);
      return;
    }
    
    token = strtok(NULL, " \t\n\r");
    if (token == NULL) {
      Serial.println("Usage: pinmode <num> <input|output>");
      return;
    }
    
    if (compareProgmem(token, CMD_OUTPUT)) {
      pinMode(pinNum, OUTPUT);
      Serial.print("Pin ");
      Serial.print(pinNum);
      Serial.print(": ");
      printProgmem(MSG_SET_OUTPUT);
    }
    else if (compareProgmem(token, CMD_INPUT)) {
      pinMode(pinNum, INPUT);
      Serial.print("Pin ");
      Serial.print(pinNum);
      Serial.print(": ");
      printProgmem(MSG_SET_INPUT);
    }
    else {
      Serial.println("Usage: pinmode <num> <input|output>");
    }
    return;
  }
  
  // Unknown command
  printProgmem(MSG_UNKNOWN);
}

void loop() {
  // Check for serial input
  while (Serial.available() > 0) {
    char inChar = Serial.read();
    
    // Handle newline/carriage return - process command
    if (inChar == '\n' || inChar == '\r') {
      if (bufferIndex > 0) {
        commandBuffer[bufferIndex] = '\0'; // Null terminate
        processCommand(commandBuffer);
        bufferIndex = 0; // Reset buffer
        Serial.print("\n> "); // Prompt
      }
    }
    // Add character to buffer
    else if (bufferIndex < MAX_COMMAND_LENGTH - 1) {
      commandBuffer[bufferIndex++] = inChar;
      Serial.print(inChar); // Echo character
    }
    // Buffer overflow protection
    else {
      Serial.println("\nCommand too long!");
      bufferIndex = 0;
    }
  }
}
