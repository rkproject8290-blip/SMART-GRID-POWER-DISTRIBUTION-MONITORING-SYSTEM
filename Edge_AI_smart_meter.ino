/*****************************************************************************************
* PROJECT NAME  : SMART GRID POWER DISTRIBUTION & MONITORING SYSTEM
* ---------------------------------------------------------------------------------------
* MODULE        : Edge-AI Autonomous Smart Energy Meter IOT Based
* PROJECT MAKER : Rahul Kalwa
* INSTITUTE     : Choudhary Roopram Pvt. ITI, Rawatsar
* EVENT         : Rajasthan Startup Quest 2026 
* THEME         : Innovate Rajasthan: Ideas for Viksit Bharat
* TRACK         : Industrial, Smart Manufacturing & Sustainability
* CONTROLLER    : ESP32 Development Board
* CODE UPDATE   : 29-11-2026 
*****************************************************************************************/



// Blynk Cloud se connect karne ke liye zaroori details

#define BLYNK_TEMPLATE_ID "TMPL3rjIrR-XR"                    // Blynk project ki unique Template ID
#define BLYNK_TEMPLATE_NAME "SMART ENRGY METER"             // Blynk project ka naam
#define BLYNK_AUTH_TOKEN "u8a6ge0imMuCz9wM7VYwyCX_pPhr4EqG" // Blynk device ka secret token

// Zaroori Libraries (Pre-written codes) ko shamil karna

#include <WiFi.h>               // ESP32 ko WiFi se connect karne ke liye
#include <BlynkSimpleEsp32.h>   // ESP32 ko Blynk app se jodne ke liye
#include <WebServer.h>          // ESP32 par local web dashboard chalane ke liye
#include <WebSocketsServer.h>   // Bina page refresh kiye live data bhejne ke liye
#include <PZEM004Tv30.h>        // PZEM-004T energy sensor se reading lene ke liye
#include <LiquidCrystal_I2C.h>  // I2C module ke through LCD display chalane ke liye
#include <Wire.h>               // I2C communication (SDA/SCL pins) chalane ke liye

// WiFi Network ki details
char ssid[] = "Rahul_kalwa";          // Aapke WiFi hotspot/router ka naam
char pass[] = "44332211";       // Aapke WiFi ka password


// PZEM Sensor ke liye ESP32 ki Serial2 pins define karna
#define RXD2 16                 // ESP32 ka GPIO 16 pin (PZEM ke TX se judega)
#define TXD2 17                 // ESP32 ka GPIO 17 pin (PZEM ke RX se judega)

// Hardware aur Servers ke objects banana
PZEM004Tv30 pzem(Serial2, RXD2, TXD2); // PZEM sensor ko Serial2 pins par set karna
LiquidCrystal_I2C lcd(0x27,16,2);      // 16x2 LCD display ka address (0x27) set karna



WebServer server(80);                  // Web server ko default HTTP port 80 par set karna
WebSocketsServer webSocket = WebSocketsServer(81); // WebSocket ko port 81 par set karna


// Sensor ki readings store karne ke liye variables
float voltage, current, power, energy, frequency; // Voltage, Current, Power, Energy aur Frequency store karne ke liye
BlynkTimer timer;
int screen=0;


float voltageCalibration = 1.144;   // ⭐ Voltage Calibration


String htmlPage(){


return R"====(
<!DOCTYPE html>
<html>
<head>
<meta name="viewport" content="width=device-width, initial-scale=1">


<title>RAHUL KALWA SMART ENERGY METER</title>


<style>
body{
margin:0;
font-family:Arial;
background:linear-gradient(135deg,#020617,#0f172a,#020617);
color:white;
text-align:center;
}
h1{
padding:15px;
font-size:22px;
}
.container{
display:grid;
grid-template-columns:repeat(auto-fit,minmax(140px,1fr));
gap:12px;
padding:15px;
}
.card{
background:#1e293b;
padding:18px;
border-radius:14px;
font-size:18px;
box-shadow:0 0 15px rgba(0,255,255,0.3);
transition:0.3s;
}
.card:hover{
transform:scale(1.05);
box-shadow:0 0 25px cyan;
}
</style>
</head>


<body>


<h1>⚡ RAHUL KALWA SMART ENERGY METER ⚡</h1>


<div class="container">
<div class="card">Voltage<br><span id="v">0</span> V</div>
<div class="card">Current<br><span id="i">0</span> A</div>
<div class="card">Power<br><span id="p">0</span> W</div>
<div class="card">Energy<br><span id="e">0</span> kWh</div>
<div class="card">Frequency<br><span id="f">0</span> Hz</div>
</div>


<script>


let ws = new WebSocket("ws://" + location.hostname + ":81");


ws.onmessage=function(event){


let data = JSON.parse(event.data);


document.getElementById("v").innerHTML=data.voltage;
document.getElementById("i").innerHTML=data.current;
document.getElementById("p").innerHTML=data.power;
document.getElementById("e").innerHTML=data.energy;
document.getElementById("f").innerHTML=data.frequency;


}


</script>


</body>
</html>
)====";


}


void sendData(){


voltage = pzem.voltage() * voltageCalibration;
current = pzem.current();
power = pzem.power();
energy = pzem.energy();
frequency = pzem.frequency();


String json="{";


json+="\"voltage\":"+String(voltage,1)+",";
json+="\"current\":"+String(current,2)+",";
json+="\"power\":"+String(power,1)+",";
json+="\"energy\":"+String(energy,3)+",";
json+="\"frequency\":"+String(frequency,1);


json+="}";


webSocket.broadcastTXT(json);


Blynk.virtualWrite(V0,voltage);
Blynk.virtualWrite(V1,current);
Blynk.virtualWrite(V2,power);
Blynk.virtualWrite(V3,energy);
Blynk.virtualWrite(V4,frequency);


}


void updateLCD(){


static unsigned long lcdTimer=0;


if(millis()-lcdTimer<2000) return;


lcdTimer=millis();


if(screen==0){


lcd.clear();


lcd.setCursor(0,0);
lcd.print("V:");
lcd.print(voltage,1);


lcd.setCursor(9,0);
lcd.print("I:");
lcd.print(current,2);


lcd.setCursor(0,1);
lcd.print("W:");
lcd.print(power,0);


lcd.setCursor(9,1);
lcd.print("Hz:");
lcd.print(frequency,1);


screen=1;


}


else{


lcd.clear();


lcd.setCursor(0,0);
lcd.print("Energy:");


lcd.setCursor(0,1);
lcd.print(energy,3);
lcd.print(" kWh");


screen=0;


}


}


void handleRoot(){
server.send(200,"text/html",htmlPage());
}


void setup(){


Serial.begin(115200);


Wire.begin(21,22);


lcd.init();
lcd.backlight();


lcd.setCursor(0,0);
lcd.print("RAHUL KALWA");
lcd.setCursor(0,1);
lcd.print("SMART ENERGY");


delay(3000);


WiFi.begin(ssid,pass);


lcd.clear();
lcd.print("Connecting WiFi");


while(WiFi.status()!=WL_CONNECTED){
delay(500);
}


lcd.clear();
lcd.print("WiFi Connected");
delay(1000);


lcd.clear();
lcd.setCursor(0,0);
lcd.print("IP Address");


lcd.setCursor(0,1);
lcd.print(WiFi.localIP());


delay(5000);


Serial2.begin(9600,SERIAL_8N1,RXD2,TXD2);


Blynk.begin(BLYNK_AUTH_TOKEN,ssid,pass);


server.on("/",handleRoot);
server.begin();


webSocket.begin();


timer.setInterval(2000L,sendData);


}


void loop(){


Blynk.run();
timer.run();


server.handleClient();
webSocket.loop();


updateLCD();


}




