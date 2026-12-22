
#include <WiFi.h>
#include <WebServer.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <Wire.h>
#include <DHT.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>


const char* ssid = "";
const char* password = "";


const char* botToken = "";
const char* chatID = "";

const char* gmailUser = "tumkayasalih219@gmail.com";
const char* gmailAppPassword = "";
const char* emailReceiver = "tumkayasalih219@gmail.com";


#define DHTPIN 4
#define DHTTYPE DHT11
#define BUZZER_PIN 5

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1

DHT dht(DHTPIN, DHTTYPE);
Adafruit_SSD1306 display(
  SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET
);

WebServer server(80);
WiFiClientSecure client;

float sicaklik = NAN;
float nem = NAN;

bool oledHazir = false;
bool alarmDurumu = false;


unsigned long sonOkumaZamani = 0;
unsigned long sonAlarmZamani = 0;

const unsigned long okumaAraligi = 2000;
const unsigned long alarmBekleme = 300000;

String urlEncode(String str) {
  String encoded = "";

  for (int i = 0; i < str.length(); i++) {
    char c = str.charAt(i);

    if (isalnum((unsigned char)c) ||
        c == '-' || c == '_' || c == '.' || c == '~') {
      encoded += c;
    } else {
      char hex[4];
      sprintf(hex, "%%%02X", (unsigned char)c);
      encoded += hex;
    }
  }

  return encoded;
}

void telegramMesajGonder(String mesaj) {

  client.setInsecure();

  HTTPClient https;

  String url = "https://api.telegram.org/bot";
  url += botToken;
  url += "/sendMessage?chat_id=";
  url += chatID;
  url += "&text=" + urlEncode(mesaj);

  if (https.begin(client, url)) {
    int httpCode = https.GET();

    Serial.print("Telegram HTTP kodu: ");
    Serial.println(httpCode);

    https.end();
  }
}

String base64Encode(String input) {
  const char* chars =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

  String output = "";
  int val = 0, valb = -6;

  for (unsigned char c : input) {
    val = (val << 8) + c;
    valb += 8;

    while (valb >= 0) {
      output += chars[(val >> valb) & 0x3F];
      valb -= 6;
    }
  }

  if (valb > -6)
    output += chars[((val << 8) >> (valb + 8)) & 0x3F];

  while (output.length() % 4)
    output += '=';

  return output;
}

bool smtpResponse(WiFiClientSecure &smtp, int expectedCode) {
  unsigned long start = millis();
  String response = "";

  while (millis() - start < 10000) {
    while (smtp.available()) {
      char c = smtp.read();
      response += c;

      if (c == '\n') {
        Serial.print(response);

        if (response.length() >= 4 &&
            response[3] == ' ') {
          int code = response.substring(0, 3).toInt();
          return code == expectedCode;
        }

        response = "";
      }
    }
    delay(10);
  }

  Serial.println("SMTP cevap zaman asimi!");
  return false;
}

bool smtpCommand(WiFiClientSecure &smtp,
                 String command, int expectedCode) {
  smtp.println(command);
  return smtpResponse(smtp, expectedCode);
}

void emailGonder() {
  WiFiClientSecure smtp;
  smtp.setInsecure();

  Serial.println("Gmail SMTP baglantisi...");

  if (!smtp.connect("smtp.gmail.com", 465)) {
    Serial.println("SMTP baglantisi basarisiz!");
    return;
  }

  if (!smtpResponse(smtp, 220)) {
    smtp.stop();
    return;
  }

  if (!smtpCommand(smtp, "EHLO esp32", 250)) {
    smtp.stop();
    return;
  }

  if (!smtpCommand(smtp, "AUTH LOGIN", 334)) {
    smtp.stop();
    return;
  }

  if (!smtpCommand(smtp, base64Encode(gmailUser), 334)) {
    smtp.stop();
    return;
  }

  if (!smtpCommand(smtp, base64Encode(gmailAppPassword), 235)) {
    Serial.println("Gmail kimlik dogrulamasi basarisiz!");
    smtp.stop();
    return;
  }

  if (!smtpCommand(smtp, "MAIL FROM:<" + String(gmailUser) + ">", 250)) {
    smtp.stop();
    return;
  }

  if (!smtpCommand(smtp, "RCPT TO:<" + String(emailReceiver) + ">", 250)) {
    smtp.stop();
    return;
  }

  if (!smtpCommand(smtp, "DATA", 354)) {
    smtp.stop();
    return;
  }

  smtp.print("From: Hava Istasyonu <");
  smtp.print(gmailUser);
  smtp.println(">");

  smtp.print("To: ");
  smtp.println(emailReceiver);

  smtp.println("Subject: ESP32 HAVA ISTASYONU ALARM");
  smtp.println("Content-Type: text/plain; charset=UTF-8");
  smtp.println();
  smtp.println("ALARM! Sicaklik veya nem siniri asildi.");
  smtp.println("ESP32 hava istasyonunuz alarm durumunda.");
  smtp.println(".");
  
  if (!smtpResponse(smtp, 250)) {
    smtp.stop();
    return;
  }

  smtpCommand(smtp, "QUIT", 221);
  smtp.stop();

  Serial.println("E-posta basariyla gonderildi!");
}

void oledGuncelle() {
  if (!oledHazir) return;

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("ESP32 HAVA ISTASYONU");

  display.drawLine(0, 12, 127, 12, SSD1306_WHITE);

  display.setCursor(0, 20);
  display.print("Sicaklik: ");

  if (isnan(sicaklik)) {
    display.println("-- C");
  } else {
    display.print(sicaklik, 1);
    display.println(" C");
  }

  display.setCursor(0, 35);
  display.print("Nem: ");

  if (isnan(nem)) {
    display.println("-- %");
  } else {
    display.print(nem, 1);
    display.println(" %");
  }

  display.setCursor(0, 51);

  if (alarmDurumu) {
    display.println("DURUM: ALARM!");
  } else {
    display.println("DURUM: NORMAL");
  }

  display.display();
}

void handleRoot() {
  String alarm = alarmDurumu ? "ALARM" : "NORMAL";
  String renk = alarmDurumu ? "#dc2626" : "#16a34a";

  String html = R"rawliteral(
  <!DOCTYPE html>
  <html lang="tr">
  <head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <meta http-equiv="refresh" content="5">
  <title>ESP32 Hava Istasyonu</title>
  <style>
  body {
    margin:0; padding:25px;
    font-family:Arial;
    background:#0f172a; color:white;
  }
  .container {max-width:900px;margin:auto}
  .cards {
    display:grid;
    grid-template-columns:repeat(auto-fit,minmax(220px,1fr));
    gap:18px;
  }
  .card {
    background:#1e293b;
    padding:25px;
    border-radius:16px;
  }
  .value {font-size:32px;font-weight:bold;margin:18px 0}
  .status {
    display:inline-block;
    background:)rawliteral";

  html += renk;

  html += R"rawliteral(;
    padding:12px 22px;
    border-radius:10px;
  }
  </style>
  </head>
  <body>
  <div class="container">
  <h1>ESP32 Hava Istasyonu</h1>
  <p>Akilli ortam izleme ve alarm sistemi</p>
  <div class="cards">
  <div class="card">
  <h3>SICAKLIK</h3>
  <div class="value">)rawliteral";

  html += isnan(sicaklik) ? "--" : String(sicaklik, 1);

  html += R"rawliteral( &deg;C</div>
  </div>
  <div class="card">
  <h3>NEM</h3>
  <div class="value">)rawliteral";

  html += isnan(nem) ? "--" : String(nem, 1);

  html += R"rawliteral( %</div>
  </div>
  <div class="card">
  <h3>SISTEM DURUMU</h3>
  <div class="value"><span class="status">)rawliteral";

  html += alarm;

  html += R"rawliteral(</span></div>
  </div>
  </div>
  <p>Veriler 5 saniyede yenilenir.</p>
  </div>
  </body>
  </html>
  )rawliteral";

  server.send(200, "text/html; charset=utf-8", html);
}

void setup() {
  Serial.begin(115200);

  
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  dht.begin();

  Wire.begin(21, 22);

  oledHazir = display.begin(
    SSD1306_SWITCHCAPVCC, 0x3C
  );

  if (oledHazir) {
    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);
    display.setTextSize(1);
    display.setCursor(0, 20);
    display.println("Sistem baslatiliyor");
    display.display();
  } else {
    Serial.println("OLED bulunamadi!");
  }

  Serial.println("Wi-Fi baglantisi...");

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWi-Fi baglandi!");
  Serial.print("IP Adresi: ");
  Serial.println(WiFi.localIP());

  server.on("/", handleRoot);
  server.begin();

  Serial.println("Web sunucusu baslatildi!");
}

void loop() {
  server.handleClient();

  if (millis() - sonOkumaZamani >= okumaAraligi) {
    sonOkumaZamani = millis();

    float yeniSicaklik = dht.readTemperature();
    float yeniNem = dht.readHumidity();

    if (!isnan(yeniSicaklik) && !isnan(yeniNem)) {
      sicaklik = yeniSicaklik;
      nem = yeniNem;

      Serial.print("Sicaklik: ");
      Serial.println(sicaklik);

      Serial.print("Nem: ");
      Serial.println(nem);

      alarmDurumu = (sicaklik > 30 || nem < 40);

      if (alarmDurumu) {
        digitalWrite(BUZZER_PIN, HIGH);
if (sonAlarmZamani == 0 ||
    millis() - sonAlarmZamani >= alarmBekleme) {

          Serial.println("ALARM! Telegram mesaji gonderiliyor.");

          telegramMesajGonder(
            "ALARM! Sicaklik veya nem siniri asildi."
          );
         emailGonder();
          sonAlarmZamani = millis();
      
        }
   } else {
  digitalWrite(BUZZER_PIN, LOW);
}

    } else {
      Serial.println("DHT11 okuma hatasi!");
      digitalWrite(BUZZER_PIN, LOW);
    }

    oledGuncelle();
  }
}
