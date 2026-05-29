#include <WiFi.h>
#include <WebServer.h>

// Wi-Fi Credentials
const char* ssid = "ESP32_PacMan";
const char* password = "12345678";

WebServer server(80);

// Joystick Pins
#define LEFT_JOY_X   34
#define RIGHT_JOY_Y  35

// Smooth analog reading
int smoothRead(int pin) {
  long total = 0;
  for (int i = 0; i < 8; i++) {
    total += analogRead(pin);
    delayMicroseconds(200);
  }
  return total / 8;
}

// HTML Webpage
const char* htmlPage = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta charset="UTF-8">
<title>ESP32 Pac-Man</title>
<style>
body {
    text-align: center;
    background: black;
    color: yellow;
    font-family: Arial, sans-serif;
}
canvas {
    background: black;
    border: 3px solid yellow;
}
#popup {
    display: none;
    position: fixed;
    top: 40%;
    left: 50%;
    transform: translate(-50%, -50%);
    background: black;
    border: 3px solid yellow;
    padding: 20px;
    font-size: 24px;
}
</style>
</head>
<body>
<h2>ESP32 Pac-Man</h2>
<p>Left Joystick: Left/Right | Right Joystick: Up/Down</p>
<canvas id="gameCanvas" width="400" height="420"></canvas>
<div id="popup">Congratulations! You Won!</div>

<script>
const canvas = document.getElementById("gameCanvas");
const ctx = canvas.getContext("2d");

const tileSize = 20;
const rows = 20;
const cols = 20;

let pacman = { x: 1, y: 1, dx: 0, dy: 0 };
let nextDirection = { dx: 0, dy: 0 };
let score = 0;
let gameWon = false;

const MOVE_INTERVAL = 180;
let lastMoveTime = 0;

const thresholdLow = 1400;
const thresholdHigh = 2600;
const centerValue = 2048;

// Generate Maze
let map = [];
for (let r = 0; r < rows; r++) {
    map[r] = [];
    for (let c = 0; c < cols; c++) {
        if (r === 0 || r === rows - 1 || c === 0 || c === cols - 1 ||
            (r % 4 === 0 && c % 4 !== 1)) {
            map[r][c] = 1;
        } else {
            map[r][c] = 0;
        }
    }
}

function fetchJoystick() {
    fetch("/joystick")
        .then(response => response.text())
        .then(data => {
            const [x, y] = data.split(",").map(Number);

            const dxMag = Math.abs(x - centerValue);
            const dyMag = Math.abs(y - centerValue);

            if (dxMag > dyMag) {
                if (x < thresholdLow) nextDirection = { dx: -1, dy: 0 };
                else if (x > thresholdHigh) nextDirection = { dx: 1, dy: 0 };
            } else {
                if (y < thresholdLow) nextDirection = { dx: 0, dy: -1 };
                else if (y > thresholdHigh) nextDirection = { dx: 0, dy: 1 };
            }
        });
}

function canMove(x, y) {
    return map[y] && map[y][x] !== 1;
}

function update() {
    if (gameWon) return;

    let nextX = pacman.x + nextDirection.dx;
    let nextY = pacman.y + nextDirection.dy;

    if (canMove(nextX, nextY)) {
        pacman.dx = nextDirection.dx;
        pacman.dy = nextDirection.dy;
    }

    let moveX = pacman.x + pacman.dx;
    let moveY = pacman.y + pacman.dy;

    if (canMove(moveX, moveY)) {
        pacman.x = moveX;
        pacman.y = moveY;

        if (map[moveY][moveX] === 0) {
            map[moveY][moveX] = 2;
            score += 10;
        }
    }

    if (score >= 2720) {
        document.getElementById("popup").style.display = "block";
        gameWon = true;
    }
}

function drawMap() {
    for (let r = 0; r < rows; r++) {
        for (let c = 0; c < cols; c++) {
            if (map[r][c] === 1) {
                ctx.fillStyle = "blue";
                ctx.fillRect(c * tileSize, r * tileSize, tileSize, tileSize);
            } else if (map[r][c] === 0) {
                ctx.fillStyle = "white";
                ctx.beginPath();
                ctx.arc(
                    c * tileSize + tileSize / 2,
                    r * tileSize + tileSize / 2,
                    3, 0, Math.PI * 2
                );
                ctx.fill();
            }
        }
    }
}

function drawPacman() {
    ctx.fillStyle = "yellow";
    ctx.beginPath();
    ctx.arc(
        pacman.x * tileSize + tileSize / 2,
        pacman.y * tileSize + tileSize / 2,
        tileSize / 2 - 2,
        0.2 * Math.PI,
        1.8 * Math.PI
    );
    ctx.lineTo(
        pacman.x * tileSize + tileSize / 2,
        pacman.y * tileSize + tileSize / 2
    );
    ctx.fill();
}

function drawScore() {
    ctx.fillStyle = "yellow";
    ctx.font = "16px Arial";
    ctx.fillText("Score: " + score, 10, 415);
}

function gameLoop(timestamp) {
    if (!gameWon && timestamp - lastMoveTime > MOVE_INTERVAL) {
        update();
        lastMoveTime = timestamp;
    }

    ctx.clearRect(0, 0, canvas.width, canvas.height);
    drawMap();
    drawPacman();
    drawScore();
    requestAnimationFrame(gameLoop);
}

setInterval(fetchJoystick, 80);
requestAnimationFrame(gameLoop);
</script>
</body>
</html>
)rawliteral";

// Serve Web Page
void handleRoot() {
  server.send(200, "text/html", htmlPage);
}

// Send Joystick Values
void handleJoystick() {
  int xValue = smoothRead(LEFT_JOY_X);
  int yValue = smoothRead(RIGHT_JOY_Y);
  server.send(200, "text/plain",
              String(xValue) + "," + String(yValue));
}

// Required Arduino Function
void setup() {
  Serial.begin(115200);

  analogReadResolution(12);
  analogSetAttenuation(ADC_11db);

  pinMode(LEFT_JOY_X, INPUT);
  pinMode(RIGHT_JOY_Y, INPUT);

  WiFi.softAP(ssid, password);
  Serial.println("WiFi Started");
  Serial.print("IP Address: ");
  Serial.println(WiFi.softAPIP());

  server.on("/", handleRoot);
  server.on("/joystick", handleJoystick);
  server.begin();
}

// Required Arduino Function
void loop() {
  server.handleClient();
}