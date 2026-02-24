#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <SPI.h>
#include <Adafruit_BME280.h>
#include <WiFi.h>
#include <time.h>

const char *ssid = "ssid";
const char *password = "password";

#define TFT_CS 7
#define TFT_RST 2
#define TFT_DC 3
#define TFT_SCLK 4
#define TFT_MOSI 6
Adafruit_ST7735 tft(TFT_CS, TFT_DC, TFT_MOSI, TFT_SCLK, TFT_RST);

#define SDA_PIN 20
#define SCL_PIN 21
Adafruit_BME280 bme;

GFXcanvas16 canvas(160, 128);

#define GRAPH_POINTS 40
float tempHistory[GRAPH_POINTS];
int graphIndex = 0;

#define COLOR_BG 0x0000    // Черный
#define COLOR_TIME 0xFFE0  // Ярко-желтый
#define COLOR_TEMP 0xFD20  // Оранжево-красный
#define COLOR_HUM 0x7E40   // Бирюзовый
#define COLOR_PRESS 0x9F60 // Салатовый
#define COLOR_GRAPH 0xFD80 // Оранжевый
#define COLOR_FRAME 0x2945 // Темно-серый

String getTime()
{
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo))
  {
    return "--:--";
  }
  char timeStr[6];
  strftime(timeStr, sizeof(timeStr), "%H:%M", &timeinfo);
  return String(timeStr);
}

void drawTime()
{
  String timeStr = getTime();

  canvas.fillRect(0, 0, 160, 39, COLOR_BG);

  for (int i = 0; i < 39; i += 2)
  {
    canvas.drawFastHLine(0, i, 160, 0x18E3); // Очень темный фон
  }

  canvas.setTextSize(1);
  canvas.setTextColor(0x7BEF); // Серый
  canvas.setCursor(5, 5);
  canvas.print("MSK");

  canvas.setTextSize(3);

  canvas.setTextColor(0x3186); // Темно-серая тень
  int16_t x1, y1;
  uint16_t w, h;
  canvas.getTextBounds(timeStr, 0, 0, &x1, &y1, &w, &h);
  int x = (160 - w) / 2;
  int y = (39 - h) / 2 + 5;

  canvas.setCursor(x + 2, y + 2);
  canvas.print(timeStr);

  canvas.setTextColor(COLOR_TIME);
  canvas.setCursor(x, y);
  canvas.print(timeStr);
}

void drawTempBlock(float t)
{
  canvas.fillRect(0, 40, 75, 45, COLOR_BG);

  canvas.setTextSize(3);
  canvas.setTextColor(COLOR_TEMP);
  canvas.setCursor(10, 55);

  char tempStr[10];
  sprintf(tempStr, "%d", (int)t);
  canvas.print(tempStr);

  int baseX = 10 + strlen(tempStr) * 18;

  canvas.setCursor(baseX, 50);
  canvas.setTextSize(1);
  canvas.print("o");
  canvas.setCursor(baseX + 8, 54);
  canvas.setTextSize(2);
  canvas.print("C");
}

void drawRightInfo(float h, float p)
{
  canvas.fillRect(75, 40, 85, 45, COLOR_BG);

  canvas.setTextSize(1);
  canvas.setTextColor(COLOR_HUM);
  canvas.setCursor(80, 40);
  canvas.print("HUM");

  canvas.setTextSize(2);
  canvas.setCursor(80, 49);
  canvas.print(h, 0);
  canvas.print("%");

  canvas.setTextSize(1);
  canvas.setTextColor(COLOR_PRESS);
  canvas.setCursor(80, 66);
  canvas.print("PRESS");

  canvas.setTextSize(2);
  canvas.setCursor(80, 75);
  canvas.print(p, 0);

  canvas.setTextSize(1);
  canvas.print("hPa");
}

void drawBeautifulGraph()
{
  int graphX = 5;
  int graphY = 92;
  int graphW = 150;
  int graphH = 33;

  int innerX = graphX + 1;
  int innerY = graphY + 1;
  int innerW = graphW - 2;
  int innerH = graphH - 3;

  float tMin = 0;
  float tMax = 35;

  canvas.fillRect(graphX, graphY, graphW, graphH, COLOR_BG);

  canvas.drawRect(graphX, graphY - 1, graphW, graphH + 2, COLOR_FRAME);
  canvas.drawRect(graphX - 1, graphY - 2, graphW + 2, graphH + 4, COLOR_FRAME);

  for (int i = 1; i <= 2; i++)
  {
    int y = innerY + i * innerH / 3;
    canvas.drawFastHLine(innerX, y, innerW, 0x2945);
  }

  for (int i = 0; i < GRAPH_POINTS - 1; i++)
  {
    int idx1 = (graphIndex + i) % GRAPH_POINTS;
    int idx2 = (graphIndex + i + 1) % GRAPH_POINTS;

    float t1 = constrain(tempHistory[idx1], tMin, tMax);
    float t2 = constrain(tempHistory[idx2], tMin, tMax);

    int x1 = innerX + i * (innerW - 1) / (GRAPH_POINTS - 1);
    int x2 = innerX + (i + 1) * (innerW - 1) / (GRAPH_POINTS - 1);

    int y1 = innerY + innerH - (int)((t1 - tMin) / (tMax - tMin) * innerH);
    int y2 = innerY + innerH - (int)((t2 - tMin) / (tMax - tMin) * innerH);

    for (int thick = -1; thick <= 1; thick++)
    {
      canvas.drawLine(x1, y1 + thick, x2, y2 + thick, COLOR_GRAPH);
    }
    canvas.drawLine(x1, y1, x2, y2, COLOR_GRAPH);
  }
}

void drawWiFiStatus()
{
  if (WiFi.status() == WL_CONNECTED)
  {
    for (int i = 0; i < 3; i++)
    {
      int r = 5 + i * 3;
      canvas.drawCircle(145, 15, r, 0x07E0);
    }
  }
  else
  {
    canvas.drawLine(142, 12, 148, 18, 0xF800);
    canvas.drawLine(148, 12, 142, 18, 0xF800);
  }
}

void setup()
{
  Serial.begin(115200);

  Wire.begin(SDA_PIN, SCL_PIN);

  tft.initR(INITR_BLACKTAB);
  tft.setRotation(1);
  tft.fillScreen(ST77XX_BLACK);

  if (!bme.begin(0x76))
  {
    tft.println("BME280 ERROR");
    Serial.println("BME280 ERROR");
    while (1);
  }

  WiFi.setTxPower(WIFI_POWER_8_5dBm);
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi...");
  tft.println("Connecting to WiFi...");
  while (WiFi.status() != WL_CONNECTED)
  {
    delay(1000);
    Serial.print(".");
  }

  configTime(3 * 3600, 0, "pool.ntp.org", "ru.pool.ntp.org");

  Serial.print("\nWaiting for NTP time sync...");
  tft.println("Waiting for NTP time sync...");
  struct tm timeinfo;
  int attempts = 0;
  while (!getLocalTime(&timeinfo) && attempts < 20)
  {
    Serial.print(".");
    delay(1000);
    attempts++;
  }

  if (attempts < 20)
  {
    Serial.println("\nTime synchronized (MSK)");
    tft.println("Time synchronized (MSK)");
  }
  else
  {
    Serial.println("\nFailed to sync time");
    tft.println("Failed to sync time");
  }

  float t = bme.readTemperature();
  float h = bme.readHumidity();
  float p = bme.readPressure() / 100.0;

  tempHistory[graphIndex] = t;
  graphIndex = (graphIndex + 1) % GRAPH_POINTS;

  canvas.fillScreen(COLOR_BG);

  drawTime();
  drawTempBlock(t);
  drawRightInfo(h, p);
  drawBeautifulGraph();
  drawWiFiStatus();
}

void loop()
{
  float t = bme.readTemperature();
  float h = bme.readHumidity();
  float p = bme.readPressure() / 100.0;

  tempHistory[graphIndex] = t;
  graphIndex = (graphIndex + 1) % GRAPH_POINTS;

  canvas.fillScreen(COLOR_BG);

  drawTime();
  drawTempBlock(t);
  drawRightInfo(h, p);
  drawBeautifulGraph();
  drawWiFiStatus();

  tft.drawRGBBitmap(0, 0, canvas.getBuffer(), 160, 128);

  delay(5000);
}