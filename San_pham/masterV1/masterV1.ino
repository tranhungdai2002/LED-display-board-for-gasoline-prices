
#include <Arduino.h>
#include <PubSubClient.h>
#include <WiFi.h>
#include <SPI.h>
#include <LoRa.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ArduinoJson.h>
#include <WiFiClientSecure.h>


#define ss 5
#define rst 13
#define dio0 2

#define ADDRESS_MASTER 0x01
#define ADDRESS_SLAVE1 0x02
#define ADDRESS_SLAVE2 0x03

int counter = 0;        // Biến đếm số gói tin đã gửi
unsigned long time1 = 0;   // Biến thời gian gửi gói tin cuối cùng  
unsigned long time2 = 0;   // Biến dùng để 
String message;

const char *ssid = "Captain";
const char *password = "1234567890";
const char* mqtt_server = "33c6cbaf1c6c46f286ff9f1d8f933f06.s1.eu.hivemq.cloud";

// const char *ssid = "laohac91";
// const char *password = "998899889988";
// const char *mqtt_server = "172.31.99.31";

const int mqtt_port = 8883;
const char *mqtt_id = "esp8266"; //ohf598
const char *mqtt_username = "master";  // Thay bằng username của bạn
const char *mqtt_password = "Quan2002";

WiFiClientSecure client;    // Tạo một kết nối an toàn
PubSubClient mqtt_client(client);    // Tạo một client mqtt

// Biến toàn cục để kiểm soát vòng lặp
bool messageReceived = false;
// hàm callback server
void callback(char *topic, byte *payload, unsigned int length)
{
  Serial.print("Recived data from: ");
  Serial.println(topic);
  Serial.print("Message: ");
  message = "";
  for (size_t i = 0; i < length; i++)
  {
    message += (char)payload[i];
  }
  Serial.println();
  Serial.println("------------------------------------------");
  // Đặt cờ để cho biết đã nhận được tin nhắn
  messageReceived = true; 
}



void setup() 
{
  Serial.begin(115200);
  // setup wifi //////////////////////////
  Serial.print("Connecting to Wifi... ");
  Serial.print(ssid);
  Serial.println();
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
    Serial.print(".");
  }
  Serial.print("Connected to Wifi ");
  Serial.println(ssid);
  Serial.print("IP Address: ");
  Serial.print(WiFi.localIP());
  Serial.println();
  // delay(1000);

  // setup mqtt //////////////////
  client.setInsecure();
  mqtt_client.setServer(mqtt_server, mqtt_port);
  mqtt_client.setCallback(callback);
  Serial.println("Connecting to mqtt... ");
  while (!mqtt_client.connect(mqtt_id, mqtt_username, mqtt_password))
  {
    delay(500);
  }
  Serial.println("Connected to mqtt ");
  mqtt_client.subscribe("to-esp8266");
  mqtt_client.publish("from-esp8266", "Hello Server");

  // setup Lora////////////////////////
  while (!Serial);
  Serial.println("LoRa Sender");
  LoRa.setPins(ss, rst, dio0);
  if (!LoRa.begin(433E6)) {
    Serial.println("Starting LoRa failed!");
    delay(100);
    while (1);
  }
  LoRa.setSpreadingFactor(7);
  LoRa.setSignalBandwidth(125E3);
  LoRa.setCodingRate4(4/5);
  LoRa.setSyncWord(0xF3);
  Serial.println("LoRa Initializing OK!");
}


void loop() 
{
  mqtt_client.loop();     // Lặp lại để nhận dữ liệu từ server
  int packetSize = LoRa.parsePacket();   // Đọc kích thước gói tin
  if (!packetSize) {   // Nếu không có gói tin
    // gủi dữ liệu xuống slave 
    if ( (unsigned long) (millis() - time1) > 5000 ) {    // Nếu thời gian từ lúc gửi gói tin cuối cùng đến hiện tại lớn hơn 5s
      Serial.print("Sending packet: ");                 
      Serial.println(counter);
      // send packet
      handleJsonData(message); 
      counter++;          // Tăng biến đếm lên 1
      time1 = millis();  // Gán thời gian hiện tại cho biến time1
      if (counter > 60) {     
        mqtt_client.publish("from-esp8266", "End");
      }
    }
  } else {
      // Đặt lại cờ sau khi xử lý xong
      uint8_t recipientAddress = LoRa.read(); // Đọc địa chỉ người nhận
      uint8_t senderAddress = LoRa.read(); // Đọc địa chỉ người gửi
      String LoRaData = LoRa.readString(); // Đọc dữ liệu
      if (recipientAddress == ADDRESS_MASTER) {
        messageReceived = false; 
        if (senderAddress == ADDRESS_SLAVE1) {
          Serial.print("Received packet from slave 1: ");
          Serial.println(LoRaData);
          mqtt_client.publish("from-esp8266", LoRaData.c_str());
        } else if (senderAddress == ADDRESS_SLAVE2) {
          Serial.print("Received packet from slave 2: ");
          Serial.println(LoRaData);
          mqtt_client.publish("from-esp8266", LoRaData.c_str());
        } else {}
        do
        {
          mqtt_client.loop();    // Lặp lại để nhận dữ liệu từ server
          if ( (unsigned long) (millis() - time2) > 10000 ) {   //  Nếu thời gian từ lúc nhận gói tin cuối cùng đến hiện tại lớn hơn 10s
            Serial.println("Waittt!");
            time2 = millis();
          }
        } while (!messageReceived);      // Nếu chưa nhận được dữ liệu từ server thì lặp lại
      }
  }

}

// send data
void sendDataToSlave(uint8_t slaveAddress, String data) {
    LoRa.beginPacket();
    LoRa.write(slaveAddress); // Ghi địa chỉ đích vào gói
    LoRa.print(data); // Ghi dữ liệu vào gói
    LoRa.endPacket();
}

// Hàm phân tích chuỗi json
void handleJsonData(String payload) {
  // Tạo đối tượng DynamicJsonDocument
  StaticJsonDocument<2048> doc;
  // Phân tích chuỗi JSON
  DeserializationError error = deserializeJson(doc, payload);
  if (error) {
    Serial.print("JSON parse error: ");
    Serial.println(error.c_str());
    return;
  }
  String combinedString = "";
  String type ="";
  String data ="";
  // Truy cập dữ liệu từ JSON
  if (!doc.is<JsonArray>()) {  // Nếu JSON không phải là mảng
    Serial.println("JSON is not an array!");
    type = doc["type"].as<String>(); // Lấy giá trị của loại led
    int station  = doc["station"];         // Lấy giá trị của id trạm 
    data = doc["data"].as<String>();        // Lấy giá trị của data
    String code = doc["code"]; 
    float price = doc["price"]; 
    combinedString += String(code) + ": " + String(price) + "  ";
    combinedString.toUpperCase();
    
  } else {
    // Truy cập dữ liệu từ JSON
    for (JsonObject item : doc.as<JsonArray>()) {  // Duyệt qua từng phần tử trong mảng JSON
      type = item["type"].as<String>(); // Lấy giá trị của loại led
      // int station  = item["station"];         // Lấy giá trị của id trạm 
      String data = item["data"].as<String>();        // Lấy giá trị của data
      String code = item["code"]; 
      String price = item["price"]; 
      String priceWithCurrency = price + "VND";

      if (code == "BRENT_CRUDE_USD")
      {
        priceWithCurrency = price + "USD";
      }
      combinedString += String(code) + ": " + String(priceWithCurrency) + "  ";
      combinedString.toUpperCase();
      // In dữ liệu ra Serial Monitor
     
    }
  }
  // In dữ liệu ra Serial Monitor
  // Serial.println("Received JSON:");
  // Serial.println(payload);

  if (type != NULL && type == "infor") {
      Serial.print("Send data to Slave 2: ");
      Serial.println(data);
      sendDataToSlave(ADDRESS_SLAVE2, data);
  } else if (type != NULL && type == "price") {
    Serial.print("Send data to Slave 1: ");
    Serial.println(combinedString);
    sendDataToSlave(ADDRESS_SLAVE1, combinedString);
  } else{}
  combinedString = "";
}
