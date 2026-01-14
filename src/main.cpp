main.cpp
 
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
 
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
 
#include "JoystickInput.h"
 
/* ================= WIFI ================= */
const char* ssid     = "PJ-EVENT";
const char* password = "event@PJA23";
 
/* ================= SERVER ================= */
WebServer server(80);
 
/* ================= STORAGE ================= */
Preferences prefs;
#define MAX_SCORES 5
 
int scores[MAX_SCORES];
int lastScore = 0;
 
/* ================= DISPLAY ================= */
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
#define OLED_ADDR     0x3C
 
#define SDA_PIN 11
#define SCL_PIN 10
 
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
 
/* ================= GAME CONFIG ================= */
#define CELL_SIZE 8
#define GRID_W (SCREEN_WIDTH / CELL_SIZE)
#define GRID_H (SCREEN_HEIGHT / CELL_SIZE)
 
#define MAX_SNAKE_LEN 128
#define GAME_TICK_MS 120
 
struct Point {
  int16_t x;
  int16_t y;
};
 
Point snake[MAX_SNAKE_LEN];
int snakeLen = 3;
Point food;
 
Dir currentDir = RIGHT;
Dir nextDir    = RIGHT;
 
unsigned long lastTick = 0;
bool gameOver = false;
bool scoreSubmitted = false;
 
/* ================= LEADERBOARD ================= */
 
void loadScores() {
  prefs.begin("scores", true);
  for (int i = 0; i < MAX_SCORES; i++) {
    scores[i] = prefs.getInt(("s" + String(i)).c_str(), 0);
  }
  prefs.end();
}
 
void saveScores() {
  prefs.begin("scores", false);
  for (int i = 0; i < MAX_SCORES; i++) {
    prefs.putInt(("s" + String(i)).c_str(), scores[i]);
  }
  prefs.end();
}
 
void sortScores() {
  for (int i = 0; i < MAX_SCORES - 1; i++) {
    for (int j = i + 1; j < MAX_SCORES; j++) {
      if (scores[j] > scores[i]) {
        int t = scores[i];
        scores[i] = scores[j];
        scores[j] = t;
      }
    }
  }
}
 
bool addScore(int score) {
  if (score <= scores[MAX_SCORES - 1]) return false;
  scores[MAX_SCORES - 1] = score;
  sortScores();
  saveScores();
  return true;
}
 
void resetScores() {
  prefs.begin("scores", false);
  prefs.clear();
  prefs.end();
  for (int i = 0; i < MAX_SCORES; i++) scores[i] = 0;
  lastScore = 0;
}
 
/* ================= WEB ================= */
 
void handleRoot() {
  String rows;
  for (int i = 0; i < MAX_SCORES; i++) {
    rows += "<tr><td>" + String(i + 1) + "</td><td>" + String(scores[i]) + "</td></tr>";
  }
 
  String html = R"rawliteral(
<!DOCTYPE html><html><head>
<meta charset="utf-8">
<title>ESP32 Snake Scores</title>
<style>
body{background:#0f0f0f;color:#fff;font-family:Arial;text-align:center}
table{margin:auto;border-collapse:collapse;width:260px}
th,td{border:1px solid #444;padding:12px}
th{background:#1e1e1e}
.last{margin-top:20px;font-size:1.3em;color:#ffcc00}
a{color:#00ffff;text-decoration:none}
</style></head><body>
<h1>🏆 TOP 5 SNAKE SCORES</h1>
<table><tr><th>#</th><th>Score</th></tr>
)rawliteral" + rows + R"rawliteral(
</table>
<div class="last">Last Score: )rawliteral" + String(lastScore) + R"rawliteral(</div>
<a href="/reset">🔄 Reset Scores</a>
</body></html>
)rawliteral";
 
  server.send(200, "text/html", html);
}
 
void handleReset() {
  resetScores();
  server.send(200, "text/html", "<h1>Scores reset</h1><a href='/'>Back</a>");
}
 
/* ================= GAME ================= */
 
bool pointEquals(const Point& a, const Point& b) {
  return a.x == b.x && a.y == b.y;
}
 
bool isOpposite(Dir a, Dir b) {
  return (a == UP && b == DOWN) ||
         (a == DOWN && b == UP) ||
         (a == LEFT && b == RIGHT) ||
         (a == RIGHT && b == LEFT);
}
 
void spawnFood() {
  while (true) {
    food.x = random(0, GRID_W);
    food.y = random(0, GRID_H);
    bool onSnake = false;
    for (int i = 0; i < snakeLen; i++) {
      if (pointEquals(food, snake[i])) {
        onSnake = true;
        break;
      }
    }
    if (!onSnake) return;
  }
}
 
void resetGame() {
  snakeLen = 3;
snake[0] = { (int16_t)(GRID_W / 2), (int16_t)(GRID_H / 2) };
snake[1] = { (int16_t)(snake[0].x - 1), snake[0].y };
snake[2] = { (int16_t)(snake[1].x - 1), snake[1].y };
 
 
  currentDir = RIGHT;
  nextDir = RIGHT;
  gameOver = false;
  scoreSubmitted = false;
  spawnFood();
}
 
void updateGame() {
  if (gameOver) return;
 
  currentDir = nextDir;
  Point head = snake[0];
 
  if (currentDir == UP) head.y--;
  if (currentDir == DOWN) head.y++;
  if (currentDir == LEFT) head.x--;
  if (currentDir == RIGHT) head.x++;
 
  if (head.x < 0 || head.y < 0 || head.x >= GRID_W || head.y >= GRID_H) {
    gameOver = true;
    return;
  }
 
  for (int i = 0; i < snakeLen; i++) {
    if (pointEquals(head, snake[i])) {
      gameOver = true;
      return;
    }
  }
 
  for (int i = snakeLen; i > 0; i--) snake[i] = snake[i - 1];
  snake[0] = head;
 
  if (pointEquals(head, food)) {
    if (snakeLen < MAX_SNAKE_LEN - 1) snakeLen++;
    spawnFood();
  }
}
 
int getScore() {
  return snakeLen - 3;
}
 
void drawGame() {
    display.clearDisplay();
 
    // Draw snake
    for (int i = 0; i < snakeLen; i++) {
        display.fillRect(
            snake[i].x * CELL_SIZE,
            snake[i].y * CELL_SIZE,
            CELL_SIZE,
            CELL_SIZE,
            SSD1306_WHITE
        );
    }
 
    // Draw food
    display.fillRect(
        food.x * CELL_SIZE,
        food.y * CELL_SIZE,
        CELL_SIZE,
        CELL_SIZE,
        SSD1306_WHITE
    );
 
    // Game over overlay
    if (gameOver) {
        display.setTextSize(1);
        display.setTextColor(SSD1306_WHITE);
        display.setCursor(30, 20);
        display.println("GAME OVER");
 
        display.setCursor(30, 32);
        display.print("Score: ");
        display.println(getScore());
 
        display.setCursor(18, 44);
        display.println("Press joystick");
    }
 
    display.display();
}
 
/* ================= SETUP ================= */
 
void setup() {
  Serial.begin(115200);
 
  loadScores();
 
WiFi.begin(ssid, password);
unsigned long start = millis();
while (WiFi.status() != WL_CONNECTED && millis() - start < 5000) delay(500);
  Serial.println(WiFi.localIP());
 
  server.on("/", handleRoot);
  server.on("/reset", handleReset);
  server.begin();
 
  Wire.begin(SDA_PIN, SCL_PIN);
  display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR);
 
  joystickInit();
  randomSeed(micros());
  resetGame();
}
 
/* ================= LOOP ================= */
 
void loop() {
  server.handleClient();
 
  Dir dir = joystickUpdate();
  if (dir != NONE && !isOpposite(dir, currentDir)) {
    nextDir = dir;
  }
 
  if (gameOver && !scoreSubmitted) {
    lastScore = getScore();
    addScore(lastScore);
    scoreSubmitted = true;
  }
 
  if (gameOver && digitalRead(4) == LOW) {
    resetGame();
    delay(300);
  }
 
  unsigned long now = millis();
  if (now - lastTick >= GAME_TICK_MS) {
    lastTick = now;
    updateGame();
    drawGame();
  }
}