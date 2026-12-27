#include <Arduino.h>
#include <SPI.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <Preferences.h>

#include "cube.h"
#include "draw.h"
#include "effect.h"
#include "launch_effect.h"

// Define your SPI pins (adjust if needed)
#define SPI_SCK 18
#define SPI_MISO 19
#define SPI_MOSI 23
#define SPI_SS 5
//#define ShiftRegister_RCK 10
#define CubeBrightness 17

// AP credentials and webserver
const char* ap_ssid = "LedCube";
const char* ap_password = "";  //The AP password must be at least 8 characters, or the ESP32 will create an open network
WebServer server(80);
DNSServer dnsServer;
const byte DNS_PORT = 53;
IPAddress apIP(192, 168, 4, 1);

// interupt timer
hw_timer_t* timer = NULL;
void IRAM_ATTR onTimer();

SPIClass spi(VSPI);

// Cube buffer
// Data from this array is loaded onto the cube for each duty cycle
volatile uint8_t cube[CUBE_SIZE][CUBE_SIZE];

// Framebuffer
// Animations that take a lot of time to compute are temporarily
// stored to this array, then loaded into cube[8][8] when the image
// is ready to be displayed
volatile uint8_t fb[CUBE_SIZE][CUBE_SIZE];

uint8_t current_layer = 0;

// Shared variable — declare volatile since it's written on one core, read on another
volatile uint8_t brightness = 33;
volatile uint8_t framerate = 10;
volatile uint16_t framedelay_ms = 100;
volatile int patternIndex = 0;
volatile bool changePattern = false;

// Automatic pattern change
volatile bool autoChange = false;            // cycle through patterns automatically
volatile bool randomOrder = false;           // false = follow the list, true = random
volatile uint8_t changeInterval = 5;         // seconds between changes (1..15)
volatile int userPattern = 0;                // last pattern picked by the user (this one is saved)
volatile unsigned long lastPatternChange = 0;  // millis() of the last pattern change

volatile bool clientAuthenticated = false;

char effectText[EFFECT_TEXT_MAX_LENGTH + 1] = "Happy2027!";

// ---- Persistent settings (stored in flash via NVS / Preferences) ----
// The ESP32 has no real EEPROM; Preferences stores key/value pairs in a
// wear-levelled flash partition, which is the recommended replacement.
Preferences prefs;
volatile bool settingsDirty = false;           // something changed, not saved yet
volatile unsigned long settingsChangedAt = 0;  // millis() of the last change
const unsigned long SAVE_DELAY_MS = 3000;      // save after 3 s without changes

// Mark settings as changed. They are written to flash a few seconds later,
// so dragging the slider does not cause a flash write for every step.
void markSettingsDirty() {
  settingsChangedAt = millis();
  settingsDirty = true;
}

// Write all user settings to flash (only values that differ from what is stored).
// For the pattern we save the one the user picked, not the one that automatic
// switching happens to be showing, so the flash is not written every few seconds.
void saveSettings() {
  uint8_t pat = (uint8_t)userPattern;
  uint8_t fps = framerate;
  uint8_t bri = brightness;
  bool    aut = autoChange;
  bool    rnd = randomOrder;
  uint8_t itv = changeInterval;
  String text(effectText);

  prefs.begin("ledcube", false);  // false = read/write
  if (prefs.getUChar("pattern", 255) != pat)  prefs.putUChar("pattern", pat);
  if (prefs.getUChar("framerate", 0) != fps)  prefs.putUChar("framerate", fps);
  if (prefs.getUChar("brightness", 0) != bri) prefs.putUChar("brightness", bri);
  if (prefs.getBool("auto", !aut) != aut)     prefs.putBool("auto", aut);
  if (prefs.getBool("random", !rnd) != rnd)   prefs.putBool("random", rnd);
  if (prefs.getUChar("interval", 0) != itv)   prefs.putUChar("interval", itv);
  if (prefs.getString("text", text) != text)  prefs.putString("text", text);
  prefs.end();

  Serial.print("Settings saved: pattern=");
  Serial.print(pat);
  Serial.print(", framerate=");
  Serial.print(fps);
  Serial.print(", brightness=");
  Serial.print(bri);
  Serial.print(", auto=");
  Serial.print(aut);
  Serial.print(", random=");
  Serial.print(rnd);
  Serial.print(", interval=");
  Serial.println(itv);
}

// Read all user settings from flash. Invalid or missing values fall back
// to the defaults declared above.
void loadSettings() {
  prefs.begin("ledcube", true);   // true = read-only
  uint8_t pat = prefs.getUChar("pattern", patternIndex);
  uint8_t fps = prefs.getUChar("framerate", framerate);
  uint8_t bri = prefs.getUChar("brightness", brightness);
  bool    aut = prefs.getBool("auto", autoChange);
  bool    rnd = prefs.getBool("random", randomOrder);
  uint8_t itv = prefs.getUChar("interval", changeInterval);
  String text = prefs.getString("text", effectText);
  prefs.end();

  brightness = bri;   // applied to the PWM pin later in setup()
  if (pat < EFFECTS_TOTAL) patternIndex = pat;
  userPattern = patternIndex;
  if (fps >= 1 && fps <= 100) {
    framerate = fps;
    framedelay_ms = (uint16_t)(1000 / framerate);
  }
  autoChange = aut;
  randomOrder = rnd;
  if (itv >= 1 && itv <= 15) changeInterval = itv;
  text.substring(0, EFFECT_TEXT_MAX_LENGTH).toCharArray(effectText, EFFECT_TEXT_MAX_LENGTH + 1);
  lastPatternChange = millis();

  Serial.print("Settings loaded: pattern=");
  Serial.print(patternIndex);
  Serial.print(", framerate=");
  Serial.print(framerate);
  Serial.print(", brightness=");
  Serial.print(brightness);
  Serial.print(", auto=");
  Serial.print(autoChange);
  Serial.print(", random=");
  Serial.print(randomOrder);
  Serial.print(", interval=");
  Serial.println(changeInterval);
}

// Called regularly from the server task: when automatic mode is on and the
// interval has elapsed, switch to the next (or a random) pattern.
void autoPatternTick() {
  if (!autoChange) return;
  if (millis() - lastPatternChange < (unsigned long)changeInterval * 1000UL) return;
  lastPatternChange = millis();

  int next;
  if (randomOrder) {
    do {
      next = random(EFFECTS_TOTAL);
    } while (next == patternIndex);       // never repeat the current pattern
  } else {
    next = (patternIndex + 1) % EFFECTS_TOTAL;
  }

  patternIndex = next;
  changePattern = true;                   // makes the running effect stop
  Serial.print("Auto pattern change to index: ");
  Serial.println(next);
}

const char htmlPage[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>ESP32 Control Panel</title>
  <style>
    body { font-family: Arial; text-align: center; margin-top: 50px; }
    input[type=range] { width: 80%; }
    select { font-size: 16px; padding: 5px; }
    .control { margin-bottom: 40px; }
    label.check { font-size: 18px; }
    input[type=checkbox] { width: 22px; height: 22px; vertical-align: middle; margin-right: 8px; }
  </style>
</head>
<body>
  <h2>Control Panel</h2>

  <div class="control">
    <p>Brightness: <span id="brightnessValue">-</span></p>
    <input type="range" min="0" max="255" value="0" id="brightnessSlider"
           oninput="updateValue('brightness', this.value)"
           onchange="sendValue('brightness', this.value)">
  </div>

  <div class="control">
    <p>Framerate: <span id="framerateValue">-</span> fps</p>
    <input type="range" min="1" max="100" value="0" id="framerateSlider"
           oninput="updateValue('framerate', this.value)"
           onchange="sendValue('framerate', this.value)">
  </div>

  <div class="control">
    <p>Pattern</p>
    <select id="patternSelect" onchange="patternChanged(this.value)">
      <option value="0">Rain</option>
      <option value="1">Random Z Up-Down</option>
      <option value="2">Random filler</option>
      <option value="3">Elevators</option>
      <option value="4">Squeegly worm</option>
      <option value="5">Flashing</option>
      <option value="6">Bouncing boxes</option>
      <option value="7">Plane Boing</option>
      <option value="8">8</option>
      <option value="9">9</option>
      <option value="10">10</option>
      <option value="11">Squeegly worm reverse</option>
      <option value="12">Flying text</option>
      <option value="13">Game of Life</option>
      <option value="14">Beam up, beam down</option>
      <option value="15">Growing snake</option>
      <option value="16">Rotating arrow CW</option>
      <option value="17">Spiral</option>
      <option value="18">Running arrow</option>
      <option value="19">Rotating emoii</option>
      <option value="20">Running text</option>
      <option value="21">Wave</option>
      <option value="22">Rotating arrow CCW</option>
      <option value="23">Sparkle</option>
      <option value="24">Snake</option>
      <option value="25">Fireworks</option>
      <option value="26">Quad ripple</option>
      <option value="27">Christmas tree</option>
    </select>
  </div>

  <div class="control" id="effectTextControl" style="display:none">
    <p>Effect text</p>
    <input type="text" id="effectText" maxlength="20" autocomplete="off">
    <button type="button" onclick="saveEffectText()">Save text</button>
  </div>

  <div class="control">
    <label class="check">
      <input type="checkbox" id="autoCheck"
             onchange="sendValue('auto', this.checked ? 1 : 0)">Automatic pattern change
    </label>
  </div>

  <div class="control">
    <label class="check">
      <input type="checkbox" id="randomCheck"
             onchange="sendValue('random', this.checked ? 1 : 0)">Random order
    </label>
  </div>

  <div class="control">
    <p>Change pattern every: <span id="intervalValue">-</span> s</p>
    <input type="range" min="1" max="15" value="5" id="intervalSlider"
           oninput="updateValue('interval', this.value)"
           onchange="sendValue('interval', this.value)">
  </div>

  <script>
    function updateValue(name, val) {
      var el = document.getElementById(name + 'Value');
      if (el) el.innerText = val;
    }
    function sendValue(name, val) {
      var xhr = new XMLHttpRequest();
      xhr.open("GET", "/set?param=" + name + "&value=" + val, true);
      xhr.send();
    }
    function updateEffectTextVisibility(pattern) {
      document.getElementById('effectTextControl').style.display =
        (pattern == 12 || pattern == 20) ? 'block' : 'none';
    }
    function patternChanged(value) {
      updateEffectTextVisibility(value);
      sendValue('pattern', value);
    }
    function saveEffectText() {
      var text = document.getElementById('effectText').value;
      var xhr = new XMLHttpRequest();
      xhr.open("GET", "/set?param=text&value=" + encodeURIComponent(text), true);
      xhr.onload = function() {
        if (xhr.status != 200) alert("Text must be 20 characters or fewer");
      };
      xhr.send();
    }
    // Fetch current values from the ESP32 and populate the controls on page load
    function loadCurrentValues() {
      fetch('/values')
        .then(response => response.json())
        .then(data => {
          document.getElementById('brightnessSlider').value = data.brightness;
          document.getElementById('brightnessValue').innerText = data.brightness;

          document.getElementById('framerateSlider').value = data.framerate;
          document.getElementById('framerateValue').innerText = data.framerate;

          document.getElementById('patternSelect').value = data.pattern;
          document.getElementById('effectText').value = data.effectText;
          updateEffectTextVisibility(data.pattern);

          document.getElementById('autoCheck').checked = (data.auto == 1);
          document.getElementById('randomCheck').checked = (data.random == 1);
          document.getElementById('intervalSlider').value = data.interval;
          document.getElementById('intervalValue').innerText = data.interval;
        })
        .catch(err => console.error('Failed to load current values:', err));
    }
    // While automatic change is on, keep the pattern list in sync with the cube
    function followPattern() {
      fetch('/values')
        .then(response => response.json())
        .then(data => {
          var sel = document.getElementById('patternSelect');
          if (data.auto == 1 && document.activeElement !== sel) sel.value = data.pattern;
          if (data.auto == 1) updateEffectTextVisibility(data.pattern);
        })
        .catch(err => {});
    }
    window.onload = function() {
      loadCurrentValues();
      setInterval(followPattern, 2000);
    };
  </script>
</body>
</html>
)rawliteral";

// Serve the main page
void handleRoot() {
  //clientAuthenticated = true; // mark as "logged in" once they load the page
  server.send(200, "text/html", htmlPage);
}

String jsonEscape(const char *text) {
  String escaped;
  escaped.reserve(EFFECT_TEXT_MAX_LENGTH * 2);
  for (const char *p = text; *p; p++) {
    if (*p == '"' || *p == '\\') {
      escaped += '\\';
      escaped += *p;
    } else if (*p == '\n') {
      escaped += "\\n";
    } else if (*p == '\r') {
      escaped += "\\r";
    } else if (*p == '\t') {
      escaped += "\\t";
    } else {
      escaped += *p;
    }
  }
  return escaped;
}

// Returns current state as JSON, e.g.
// {"brightness":128,"framerate":60,"pattern":2,"auto":0,"random":0,"interval":5,"effectText":"..."}
void handleValues() {

  String json = "{\"brightness\":" + String(brightness) +
                ",\"framerate\":" + String(framerate) +
                ",\"pattern\":" + String(patternIndex) +
                ",\"auto\":" + String(autoChange ? 1 : 0) +
                ",\"random\":" + String(randomOrder ? 1 : 0) +
                ",\"interval\":" + String(changeInterval) +
                ",\"effectText\":\"" + jsonEscape(effectText) + "\"}";

  server.send(200, "application/json", json);
  Serial.println(json);
}

void handleSet() {
  if (server.hasArg("param") && server.hasArg("value")) {
    String param = server.arg("param");
    int val = server.arg("value").toInt();

    if (param == "text") {
      String text = server.arg("value");
      if (text.length() > EFFECT_TEXT_MAX_LENGTH) {
        server.send(400, "text/plain", "Text is too long");
        return;
      }
      text.toCharArray(effectText, EFFECT_TEXT_MAX_LENGTH + 1);
      prefs.begin("ledcube", false);
      prefs.putString("text", text);
      prefs.end();
      changePattern = true;
      Serial.print("Effect text updated to: ");
      Serial.println(effectText);
    } else if (param == "brightness") {
      brightness = constrain(val, 0, 255);
      Serial.print("Brightness updated to: ");
      Serial.println(brightness);
      analogWrite(CubeBrightness, 255-brightness);
      markSettingsDirty();
    } else if (param == "framerate") {
      if (val < 1 || val > 100) {   // avoid division by zero / nonsense values
        server.send(400, "text/plain", "Bad framerate");
        return;
      }
      framerate = val;
      Serial.print("Framerate updated to: ");
      Serial.println(framerate);
      framedelay_ms = (uint16_t)(1000 / framerate);
      Serial.print("Framedelay updated to: ");
      Serial.println(framedelay_ms);
      markSettingsDirty();
    } else if (param == "pattern") {
      if (val >= 0 && val < EFFECTS_TOTAL) { // basic validation
        userPattern = val;                   // this is the one that gets saved
        lastPatternChange = millis();        // a manual pick gets a full interval
        markSettingsDirty();
        if( patternIndex != val)
        {
          patternIndex = val;
          changePattern = true;
          Serial.print("Pattern updated to index: ");
          Serial.println(val);
        }
      }
    } else if (param == "auto") {
      autoChange = (val != 0);
      if (autoChange) {
        lastPatternChange = millis();        // start counting from now
      } else {
        userPattern = patternIndex;          // the pattern now showing stays, and is saved
      }
      Serial.print("Automatic change: ");
      Serial.println(autoChange);
      markSettingsDirty();
    } else if (param == "random") {
      randomOrder = (val != 0);
      Serial.print("Random order: ");
      Serial.println(randomOrder);
      markSettingsDirty();
    } else if (param == "interval") {
      if (val < 1 || val > 15) {
        server.send(400, "text/plain", "Bad interval");
        return;
      }
      changeInterval = val;
      Serial.print("Change interval (s): ");
      Serial.println(changeInterval);
      markSettingsDirty();
    }
  }
  server.send(200, "text/plain", "OK");
}

void handleNotFound() {
  if (clientAuthenticated) {
    // Pretend everything is fine so the phone stops probing
    server.send(204, "text/plain", "");
  } else {
    server.sendHeader("Location", "http://" + apIP.toString(), true);
    server.send(302, "text/plain", "");
  }
}

// Task that runs the web server, pinned to Core 0
void serverTask(void * parameter) {
  dnsServer.start(DNS_PORT, "*", apIP);

  server.on("/", handleRoot);
  server.on("/set", handleSet);
  server.on("/values", handleValues);

  server.on("/generate_204", handleNotFound);
  server.on("/gen_204", handleNotFound);
  server.on("/hotspot-detect.html", handleNotFound);
  server.on("/library/test/success.html", handleNotFound);
  server.on("/ncsi.txt", handleNotFound);
  server.on("/connecttest.txt", handleNotFound);

  server.onNotFound(handleNotFound);

  server.begin();
  Serial.println("HTTP server started on Core 0");

  for (;;) {
    dnsServer.processNextRequest();
    server.handleClient();

    autoPatternTick();

    // Save changed settings once they have been stable for SAVE_DELAY_MS
    if (settingsDirty && (millis() - settingsChangedAt) > SAVE_DELAY_MS) {
      settingsDirty = false;
      saveSettings();
    }
    vTaskDelay(1);
  }
}

void setup()
{
  Serial.begin(115200);

  // Restore the saved settings (pattern, speed, brightness, automatic change)
  loadSettings();

  // initialise SPI
  //spi.begin(SPI_SCK, SPI_MISO, SPI_MOSI, SPI_SS);
  spi.begin();
  //spi.beginTransaction(SPISettings(8000000, LSBFIRST, SPI_MODE0));
  spi.beginTransaction(SPISettings(8000000, MSBFIRST, SPI_MODE0));

  pinMode(SPI_SS, OUTPUT);
  digitalWrite(SPI_SS, HIGH);

  pinMode(CubeBrightness, OUTPUT);
  analogWrite(CubeBrightness, 255-brightness);

  // Configure timer:
  // On newer ESP32 Arduino core (3.x), timerBegin takes frequency in Hz
  timer = timerBegin(1000000);            // 1 MHz -> 1 tick = 1 microsecond
  timerAttachInterrupt(timer, &onTimer);  // Attach the interrupt handler
  timerAlarm(timer, 1000, true, 0);       // Set alarm to trigger every 1000 ticks (1000 us = 1 ms), auto-reload = true

  // Start Access Point
  WiFi.mode(WIFI_AP);
  WiFi.softAPConfig(apIP, apIP, IPAddress(255, 255, 255, 0));
  WiFi.softAP(ap_ssid, ap_password);

  Serial.print("AP IP address: ");
  Serial.println(WiFi.softAPIP());

//  WiFi.softAP(ap_ssid, ap_password);
//  IPAddress IP = WiFi.softAPIP();
//  Serial.print("AP IP address: ");
//  Serial.println(IP);

  // Pin the server task to Core 0
  xTaskCreatePinnedToCore(
    serverTask,    // Task function
    "ServerTask",  // Name
    8192,          // Stack size (bytes)
    NULL,          // Parameter
    1,             // Priority
    NULL,          // Task handle
    0              // Core ID (0 = Core 0, 1 = Core 1)
  );
}

// Interrupt Service Routine
void IRAM_ATTR onTimer()
{
  // Keep ISR short and fast

  digitalWrite(SPI_SS, LOW);
  spi.transfer((0x01 << current_layer));  //send byte for layer selector first
  for (uint8_t y = 0; y < CUBE_SIZE; y++)
    spi.transfer(cube[current_layer][y]);
  digitalWrite(SPI_SS, HIGH);  // Deselect slave

  current_layer++;
  if (current_layer == CUBE_SIZE)
    current_layer = 0;
}

void loop()
{

  changePattern = false;
  launch_effect(patternIndex);

  // Show the effects in a predefined order
  //for (int i=0; i<EFFECTS_TOTAL; i++)
  //	launch_effect(i);

  // Show the effects in a random order.
  // Comment the two lines above and uncomment this
  // if you want the effects in a random order.
  //launch_effect(rand()%EFFECTS_TOTAL);
}
