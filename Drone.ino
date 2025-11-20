#include <RadioLib.h>

// --- SX1262MB2xAS on Nucleo-F411RE ---
#define NSS_PIN PA8
#define DIO1_PIN PB4  // IRQ from SX1262
#define RESET_PIN PA0
#define BUSY_PIN PB3

SX1262 radio = new Module(NSS_PIN, DIO1_PIN, RESET_PIN, BUSY_PIN);

// User I/O
#define BUTTON_PIN PC13  // USER button (active LOW)
#define LED_PIN PA5      // Onboard LED

const String boardID = "B2";

struct __attribute__((packed)) PacketDrone {
  char flag;
  int battery;
  unsigned long time;

  float latitude;
  int lat_dir;
  float longitude;
  int long_dir;

  int seq_num;
};

volatile bool hasPacket = false;
uint16_t msgID = 0;
uint16_t lastReceivedID = 0;

bool awaitingAck = false;
uint16_t awaitingMsgID = 0;
unsigned long lastTXTime = 0;
const unsigned long ackTimeout = 300; // ms


// Interrupt service routine (ISR) triggered when packet is received
void onPacket() {
  hasPacket = true;
}

void setup() {
  Serial.begin(115200);
  delay(1500);

  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  SPI.begin();
  delay(50);

  // Use XTAL mode → tcxoVoltage = 0.0
  int16_t st = radio.begin(915.0, 125.0, 9, 7,
                           RADIOLIB_SX126X_SYNC_WORD_PRIVATE,
                           10, 8, 0.0);
  Serial.print("radio.begin() → ");
  Serial.println(st);
  if (st != RADIOLIB_ERR_NONE)
    while (true)
      ;

  // Register RX-done interrupt ISR
  radio.setDio1Action(onPacket);

  // start listening for any received messages (start continous RX)
  radio.startReceive();
  Serial.print(boardID);
  Serial.println(": Transceiver ready");
}

void sendMessage(String data) {
  msgID++;
  //String packet = boardID + ":" + String(msgID) + ":" + data;
  PacketDrone packet = {'x', 90, 50090, 1234567, 1, 1234567, 0, 2};
  Serial.print("Transmitted message: ");
  //Serial.println(packet);
 

  noInterrupts();
  radio.transmit((byte *)&packet, sizeof(packet));
  interrupts();

  awaitingAck = true;
  awaitingMsgID = msgID;
  lastTXTime = millis();

  radio.startReceive();
}

void sendAck() {
  //String ack = "ACK:" + String(id);
  PacketDrone ack = {2, 0,0,0,0,0,0,0};
  noInterrupts();
  radio.transmit((byte *)&ack, sizeof(ack));
  interrupts();

  radio.startReceive();
}

void loop() {
  // Only process packet if it has been received
  if (hasPacket) {
    noInterrupts();
    hasPacket = false;
    interrupts();

    PacketDrone msg;
    int16_t st = radio.readData((byte *)&msg,sizeof(msg));

    if(st == RADIOLIB_ERR_NONE) {

      // CK packet?
      //if(msg.startsWith("ACK:")) {
      if(msg.flag == 2){
        //uint16_t ackID = msg.substring(4).toInt();
        //if (ackID == awaitingMsgID) {
          awaitingAck = false;
          Serial.print("✅ ACK received for message ");
          //Serial.println(ackID);
        }
      //}

      // Normal message?
      else {
      //  int p1 = msg.indexOf(':');
      //  int p2 = msg.indexOf(':', p1 + 1);

      //  String sender = msg.substring(0, p1);
      //  uint16_t id = msg.substring(p1 + 1, p2).toInt();
      //  String payload = msg.substring(p2 + 1);

      //  if(sender != boardID && id != lastReceivedID) {
      //    lastReceivedID = id;

          Serial.println("----- RX Message -----");
      //    Serial.println("From: " + sender);
      //    Serial.println("Msg: " + payload);
          Serial.println("lat = " + String(msg.latitude,4));
          Serial.print("RSSI: "); Serial.print(radio.getRSSI());
          Serial.print("  SNR: "); Serial.println(radio.getSNR());
          Serial.println("----------------------");

          sendAck();
        //}
      }
    }

    radio.startReceive();
  }

  // ACK timeout and retransmittion
  if (awaitingAck && millis() - lastTXTime > ackTimeout) {
    Serial.println("No ACK --> Retransmitting...");
    awaitingAck = false;
    sendMessage("Retry");
  }

  // Detect button press (falling edge)
  static bool lastBtn = HIGH;
  bool btn = digitalRead(BUTTON_PIN);

  if (lastBtn == HIGH && btn == LOW) {
    sendMessage("Hello there");
  }

  lastBtn = btn;
  delay(1);
}
