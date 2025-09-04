/*


on boot use dev boot if to set initial values
this code runs as a =n ap so useer can connect via wifi and set up the settings - at the moment ony 2 are available but the rest are to be added. 





*/



#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>


int dev_setup = 0;

const char* ap_ssid = "ESP32-Setup";
const char* ap_password = "12345678";

WebServer server(80);
Preferences preferences;

bool wifiConfigured = false;
bool formSubmitted = false;

void handleRoot() {
  preferences.begin("wifi_config", true);
  String savedSSID = preferences.getString("ssid", "");
  String savedPass = preferences.getString("pass", "");
  preferences.end();

  String html = R"rawliteral(
    <!DOCTYPE html>
    <html lang="en">
    <head>
      <meta name="viewport" content="width=device-width, initial-scale=1">
      <title>Wi-Fi Setup</title>
      <style>
        body {
          font-family: Arial, sans-serif;
          background-color: #f2f2f2;
          margin: 0;
          padding: 0;
          display: flex;
          justify-content: center;
          align-items: center;
          height: 100vh;
        }

        .container {
          background-color: white;
          padding: 20px 30px;
          border-radius: 10px;
          box-shadow: 0 0 10px rgba(0,0,0,0.1);
          max-width: 400px;
          width: 90%;
        }

        h2 {
          text-align: center;
          color: #333;
        }

        label {
          display: block;
          margin-top: 15px;
          font-weight: bold;
          color: #555;
        }

        input[type="text"],
        input[type="password"] {
          width: 100%;
          padding: 10px;
          margin-top: 5px;
          border: 1px solid #ccc;
          border-radius: 5px;
          box-sizing: border-box;
        }

        input[type="submit"] {
          width: 100%;
          margin-top: 20px;
          padding: 12px;
          background-color: #4CAF50;
          color: white;
          border: none;
          border-radius: 5px;
          font-size: 16px;
          cursor: pointer;
        }

        input[type="submit"]:hover {
          background-color: #45a049;
        }

        .toggle {
          margin-top: 10px;
          font-size: 14px;
          color: #333;
        }

        @media (max-width: 480px) {
          .container {
            padding: 15px 20px;
          }

          input[type="submit"] {
            font-size: 14px;
          }
        }
      </style>
      <script>
        function togglePassword() {
          const passField = document.getElementById("pass");
          passField.type = passField.type === "password" ? "text" : "password";
        }
      </script>
    </head>
    <body>
      <div class="container">
        <h2>Wi-Fi Setup</h2>
        <form action="/submit" method="POST">
          <label for="ssid">Wi-Fi SSID:</label>
          <input type="text" id="ssid" name="ssid" value=")rawliteral" + savedSSID + R"rawliteral(" required>

          <label for="pass">Wi-Fi Password:</label>
          <input type="password" id="pass" name="pass" value=")rawliteral" + savedPass + R"rawliteral(" required>

          <label class="toggle">
            <input type="checkbox" onclick="togglePassword()"> Show Password
          </label>

          <input type="submit" value="Save & Continue">
        </form>
      </div>
    </body>
    </html>
  )rawliteral";

  server.send(200, "text/html", html);
}

void handleSubmit() {
  if (server.method() == HTTP_POST) {
    String ssid = server.arg("ssid");
    String pass = server.arg("pass");

    preferences.begin("wifi_config", false);
    preferences.putString("ssid", ssid);
    preferences.putString("pass", pass);
    preferences.end();

    server.send(200, "text/html", "<html><body><h2>Credentials Saved</h2><p>Attempting connection...</p></body></html>");
    delay(1500);  // Let response send

    server.close();
    WiFi.softAPdisconnect(true);
    Serial.println("AP stopped. Connecting to Wi-Fi...");

    formSubmitted = true;
  }
}

bool connectToWiFi() {
  preferences.begin("wifi_config", true);
  String ssid = preferences.getString("ssid", "");
  String pass = preferences.getString("pass", "");
  preferences.end();

  if (ssid == "") {
    Serial.println("No saved SSID.");
    return false;
  }

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid.c_str(), pass.c_str());

  Serial.print("Connecting to Wi-Fi (");
  Serial.print(ssid);
  Serial.print(")");

  unsigned long start = millis();
  const unsigned long timeout = 15000;

  while (WiFi.status() != WL_CONNECTED && millis() - start < timeout) {
    delay(500);
    Serial.print(".");
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n✅ Connected! IP Address: " + WiFi.localIP().toString());
    wifiConfigured = true;
    return true;
  } else {
    Serial.println("\n❌ Failed to connect to Wi-Fi.");
    return false;
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000); // Give time for Serial to start



  if (dev_setup == 1) {
    // set the initial values of the settings in preferences below

  }

  if (!connectToWiFi()) {
    // Fallback to Access Point
    Serial.println("Starting AP mode...");
    WiFi.softAP(ap_ssid, ap_password);
    Serial.println("AP IP: " + WiFi.softAPIP().toString());

    server.on("/", HTTP_GET, handleRoot);
    server.on("/submit", HTTP_POST, handleSubmit);
    server.begin();
  }
}

void loop() {
  if (!wifiConfigured && !formSubmitted) {
    server.handleClient();
  } else if (formSubmitted && !wifiConfigured) {
    // Attempt to connect again after form submission
    if (connectToWiFi()) {
      wifiConfigured = true;
    } else {
      Serial.println("Retrying in AP mode...");
      // You could optionally re-enter AP here
    }
  } else if (wifiConfigured) {
    // 🔄 Your main application logic goes here
    Serial.println("🌐 Main application running...");
    delay(10000);
  }
}
