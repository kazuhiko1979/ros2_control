#include <Dynamixel2Arduino.h>

constexpr uint8_t factoryId = 1;
constexpr uint8_t firstId = 10;
constexpr uint8_t secondId = 20;
constexpr uint32_t motorBaud = 57600;
Dynamixel2Arduino dxl(Serial1, -1);

void inspectServo(uint8_t id) {
  if (!dxl.ping(id)) {
    return;
  }

  Serial.print("Found ID ");
  Serial.print(id);
  const float degrees = dxl.getPresentPosition(id, UNIT_DEGREE);
  if (dxl.getLastLibErrCode() == DXL_LIB_OK && dxl.getLastStatusPacketError() == 0) {
    Serial.print(": ");
    Serial.print(degrees);
    Serial.println(" deg");
  } else {
    Serial.println(": position read failed");
  }

  if (dxl.ledOn(id)) {
    delay(350);
    if (!dxl.ledOff(id)) {
      Serial.println("LED off failed.");
    }
  } else {
    Serial.println("LED on failed.");
  }
}

void assignId(uint8_t targetId) {
  if (dxl.ping(targetId)) {
    Serial.println("Target ID already responds. No ID was written.");
    return;
  }
  if (!dxl.ping(factoryId)) {
    Serial.println("ID 1 did not reply. Send s to check the connected servo.");
    return;
  }
  if (!dxl.torqueOff(factoryId)) {
    Serial.println("Could not disable torque. No ID was written.");
    return;
  }

  // Confirm the change at the new address, even if the write reply is missed.
  dxl.setID(factoryId, targetId);
  delay(100);
  if (dxl.ping(targetId) && !dxl.ping(factoryId)) {
    Serial.print("ID changed to ");
    Serial.println(targetId);
    return;
  }
  Serial.println("ID change could not be confirmed. Send s to check.");
}

void setup() {
  Serial.begin(115200);
  dxl.begin(motorBaud);
  dxl.setPortProtocolVersion(2.0);
}

void loop() {
  switch (Serial.read()) {
    case 's':
      Serial.println("Checking IDs 1, 10, and 20...");
      inspectServo(factoryId);
      inspectServo(firstId);
      inspectServo(secondId);
      Serial.println("Done.");
      break;
    case 'a':
      assignId(firstId);
      break;
    case 'b':
      assignId(secondId);
      break;
  }
  delay(10);
}
