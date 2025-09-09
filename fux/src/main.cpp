#include <Arduino.h>
#include "rpc.hpp"

// put function declarations here:
void reset(){
}

void (*functions[])(void) = {
  reset
};
uint16_t functions_len = sizeof(functions) / sizeof(void (*)(void));

size_t rpc_send(uint8_t *data, uint16_t len){
  return Serial.write(data,len);
}

size_t rpc_receive(uint8_t *data, uint16_t len){
  return Serial.readBytes(data,len);
}
Transceiver txrx(rpc_send, rpc_receive,functions, functions_len);

void setup() {
  // put your setup code here, to run once:
  Serial.begin(74880,SERIAL_8N1);
  txrx.send(1,0);
}

void loop() {
  // put your main code here, to run repeatedly:
  txrx.send(0,1);
  delay(40);
}