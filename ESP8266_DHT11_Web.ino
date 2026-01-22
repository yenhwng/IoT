#include <ESP8266WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>

// Định nghĩa thông tin WiFi
const char *ssid = "Kkyen";
const char *password = "Kkyen2907";
// const char* ssid = "502";
// const char* password = "26270915";
// const char* ssid = "Canteen";
// const char* password = "camonquykhach";

// Định nghĩa thông tin MQTT Broker
const char *mqtt_server = "172.20.10.3"; // Địa chỉ IP của MQTT Broker
const int mqtt_port = 1884;              // Cổng của MQTT Broker
const char *mqtt_user = "tky";           // Username của MQTT Broker
const char *mqtt_pass = "tky";           // Password của MQTT Broker

// Định nghĩa các chân cho cảm biến và thiết bị
#define DHTPIN D2     // Chân cảm biến DHT11 nối với D2
#define DHTTYPE DHT11 // Loại cảm biến DHT11
#define LDRPIN A0     // Chân cảm biến ánh sáng nối với A0, cường độ ánh sáng càng cao giá trị càng nhỏ
#define LED1 D5       // Chân LED1 nối với D5
#define FANPIN D6     // Chân điều khiển quạt nối với D6
#define ACIN D7       // Chân điều khiển điều hòa nối với D7
#define LED2 D3       // Chân LED2 nối với D3
#define LED3 D4       // Chân LED3 nối với D4

DHT dht(DHTPIN, DHTTYPE); // Khởi tạo cảm biến DHT11
WiFiClient espClient;
PubSubClient mqttClient(espClient);

unsigned long lastMsg = 0; // Biến lưu thời gian gửi dữ liệu cuối cùng
char msg[50];
int ledState1 = LOW; // Biến trạng thái của thiết bị
int fanState = LOW;
int acState = LOW;
int ledState2 = LOW;
int ledState3 = LOW;

// Kết nối WiFi
void setup_wifi()
{
  delay(10);
  Serial.println();
  Serial.print("Connecting to ");
  Serial.println(ssid);

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
    Serial.print(".");
  }

  Serial.println("");
  Serial.println("WiFi connected");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
}

// Callback nhận dữ liệu từ MQTT Broker
void callback(char *topic, byte *payload, unsigned int length)
{
  // Nhận tin nhắn từ MQTT
  String message;
  for (int i = 0; i < length; i++)
  {
    message += (char)payload[i];
  }
  Serial.print("Message received on topic: ");
  Serial.print(topic);
  Serial.print(". Message: ");
  Serial.println(message);

  // Kiểm tra và điều khiển thiết bị theo topic và payload
  if (String(topic) == "home/led1")
  {
    if (message == "ON")
    {
      ledState1 = HIGH;
      mqttClient.publish("led1", "{ \"state\": \"ON\" }"); // Gửi phản hồi qua MQTT đèn LED1 đã bật
    }
    else if (message == "OFF")
    {
      ledState1 = LOW;
      mqttClient.publish("led1", "{ \"state\": \"OFF\" }"); // Gửi phản hồi qua MQTT đèn LED1 đã tắt
    }
    digitalWrite(LED1, ledState1);
  }
  else if (String(topic) == "home/led2")
  { // Điều khiển LED2
    if (message == "ON")
    {
      ledState2 = HIGH;
      mqttClient.publish("led2", "{ \"state\": \"ON\" }"); // Gửi phản hồi qua MQTT đèn LED2 đã bật
    }
    else if (message == "OFF")
    {
      ledState2 = LOW;
      mqttClient.publish("led2", "{ \"state\": \"OFF\" }"); // Gửi phản hồi qua MQTT đèn LED2 đã tắt
    }
    digitalWrite(LED2, ledState2);
  }
  else if (String(topic) == "home/led3")
  { // Điều khiển LED3
    if (message == "ON")
    {
      ledState3 = HIGH;
      mqttClient.publish("led3", "{ \"state\": \"ON\" }"); // Gửi phản hồi qua MQTT đèn LED3 đã bật
    }
    else if (message == "OFF")
    {
      ledState3 = LOW;
      mqttClient.publish("led3", "{ \"state\": \"OFF\" }"); // Gửi phản hồi qua MQTT đèn LED3 đã tắt
    }
    digitalWrite(LED3, ledState3);
  }
  else if (String(topic) == "home/fan")
  {
    if (message == "ON")
    {
      fanState = HIGH;
      mqttClient.publish("fan", "{ \"state\": \"ON\" }"); // Gửi phản hồi qua MQTT quạt đã bật
    }
    else if (message == "OFF")
    {
      fanState = LOW;
      mqttClient.publish("fan", "{ \"state\": \"OFF\" }"); // Gửi phản hồi qua MQTT quạt đã tắt
    }
    digitalWrite(FANPIN, fanState);
  }
  else if (String(topic) == "home/ac")
  {
    Serial.println(message);
    if (message == "ON")
    {
      acState = HIGH;
      mqttClient.publish("ac", "{ \"state\": \"ON\" }"); // Gửi phản hồi qua MQTT điều hòa đã bật
    }
    else if (message == "OFF")
    {
      acState = LOW;
      mqttClient.publish("ac", "{ \"state\": \"OFF\" }"); // Gửi phản hồi qua MQTT điều hòa đã tắt
    }
    digitalWrite(ACIN, acState);
  }
  else if (String(topic) == "home/all")
  {
    if (message == "ON")
    {
      ledState1 = HIGH;
      ledState2 = HIGH;
      ledState3 = HIGH;
      fanState = HIGH;
      acState = HIGH;
    }
    else if (message == "OFF")
    {
      ledState1 = LOW;
      ledState2 = LOW;
      ledState3 = LOW;
      fanState = LOW;
      acState = LOW;
    }
    digitalWrite(LED1, ledState1);
    digitalWrite(LED2, ledState2);
    digitalWrite(LED3, ledState3);
    digitalWrite(FANPIN, fanState);
    digitalWrite(ACIN, acState);
  }
}

// Kết nối đến MQTT Broker và đăng ký các topic
void reconnect()
{
  while (!mqttClient.connected())
  {
    Serial.print("Attempting MQTT connection...");

    // Thêm username và password khi kết nối đến MQTT Broker
    if (mqttClient.connect("ESP8266Client", mqtt_user, mqtt_pass))
    {
      Serial.println("connected");
      // Đăng ký các topic điều khiển
      mqttClient.subscribe("home/led1");
      mqttClient.subscribe("home/fan");
      mqttClient.subscribe("home/ac");
      mqttClient.subscribe("home/all");
      mqttClient.subscribe("home/led2");
      mqttClient.subscribe("home/led3");
    }
    else
    {
      Serial.print("failed, rc=");
      Serial.print(mqttClient.state());
      Serial.println(" try again in 5 seconds");
      delay(5000);
    }
  }
}

// Khởi tạo các thành phần, kết nối WiFi và MQTT
void setup()
{
  Serial.begin(115200);
  setup_wifi();
  Serial.println("NodeMCU connected!"); // Thông điệp xác nhận.

  mqttClient.setServer(mqtt_server, mqtt_port);
  mqttClient.setCallback(callback);

  dht.begin(); // Khởi động cảm biến DHT11

  // Cài đặt các chân output cho thiết bị
  pinMode(LED1, OUTPUT);
  pinMode(LED2, OUTPUT);
  pinMode(LED3, OUTPUT);
  pinMode(FANPIN, OUTPUT);
  pinMode(ACIN, OUTPUT);

  // Tắt các thiết bị ban đầu
  digitalWrite(LED1, LOW);
  digitalWrite(LED2, LOW);
  digitalWrite(LED3, LOW);
  digitalWrite(FANPIN, LOW);
  digitalWrite(ACIN, LOW);
}

void loop()
{
  // delay(1000); // Đợi 1 giây trước khi gửi dữ liệu tiếp theo
  if (!mqttClient.connected())
  {
    reconnect();
  }
  mqttClient.loop();

  // Gửi dữ liệu cảm biến định kỳ mỗi 2 giây
  unsigned long now = millis();
  if (now - lastMsg > 2000)
  {
    lastMsg = now;

    // Đọc dữ liệu từ cảm biến DHT11
    float temperature = dht.readTemperature();
    float humidity = dht.readHumidity();
    int lightLevel = analogRead(LDRPIN); // Đọc giá trị ánh sáng
    int newS = random(1, 101);           // Lấy ngẫu nhiên từ 1-100

    // Kiểm tra lỗi cảm biến
    if (isnan(temperature) || isnan(humidity))
    {
      Serial.println("Failed to read from DHT sensor!");
      return;
    }

    // Chuyển đổi giá trị ánh sáng sang lux
    float voltage = (lightLevel / 1023.0) * 5.0;
    float lux = (500 / voltage) - 50;

    // Gửi dữ liệu nhiệt độ, độ ẩm và ánh sáng qua MQTT
    char jsonBuffer[100];
    snprintf(jsonBuffer, sizeof(jsonBuffer), "{\"temperature\": %d, \"humidity\": %d, \"lighting\": %d,  \"new\": %d}", (int)temperature, (int)humidity, (int)lux, newS);
    mqttClient.publish("topic", jsonBuffer);

    // Hiển thị dữ liệu trên serial monitor
    Serial.print("Temperature: ");
    Serial.print(temperature);
    Serial.print(" °C, Humidity: ");
    Serial.print(humidity);
    Serial.print(" %, Light: ");
    Serial.println(lux);
    Serial.print(" %, New: ");
    Serial.println(newS);
  }
}
