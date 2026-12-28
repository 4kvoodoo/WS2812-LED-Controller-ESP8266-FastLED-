#include <Arduino.h>
#include <pgmspace.h>
#include "wifi_setup.h"
#include "globals.h"
#include "storage.h"
#include "handlers.h"
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <DNSServer.h>

static ESP8266WebServer* setupServer = nullptr;
static DNSServer* dnsServer = nullptr;
static bool setupActive = false;

// Setup page with AP info
// Страница настройки с информацией о AP
static const char SETUP_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html>
<head>
  <meta charset='UTF-8'>
  <meta name='viewport' content='width=device-width,initial-scale=1'>
  <title>WiFi Setup</title>
  <style>
    body{font-family:Arial;background:#111;color:#eee;text-align:center;padding:20px;}
    .box{background:#222;padding:20px;border-radius:12px;max-width:420px;margin:auto;}
    input,select{width:100%;margin:6px 0;padding:10px;border-radius:6px;border:none;font-size:16px;}
    button{background:#0af;color:#fff;border:none;padding:10px 20px;border-radius:6px;margin:6px;cursor:pointer;font-size:16px;width:100%;}
    button:hover{background:#08c;}
    a{color:#0af;}
    ul{list-style:none;padding:0;}
    li{background:#333;margin:4px 0;padding:8px;border-radius:6px;cursor:pointer;}
    .top{position:fixed;top:12px;left:12px;font-size:28px;color:#0af;text-decoration:none;}
    .passrow{display:flex;gap:6px;align-items:center;}
    .passrow input{flex:1;}
    .eye{background:#333;color:#0af;padding:10px 14px;border-radius:6px;cursor:pointer;font-size:16px;width:auto;}
  </style>
</head>
<body>
  <a class='top' href='/'>⚙</a>
  <div class='box'>
    <h2 data-en='WiFi Setup' data-ru='Настройка WiFi'>WiFi Setup</h2>
    <p data-en='Connect to network' data-ru='Подключитесь к сети'>Connect to network <b>__AP_SSID__</b></p>
    <label>SSID:</label>
    <input type='text' id='ssid' placeholder='Network name'>
    <label data-en='Password:' data-ru='Пароль:'>Password:</label>
    <div class='passrow'>
      <input type='password' id='pass' placeholder='Password'>
      <button class='eye' type='button' onclick='togglePass()'>👁</button>
    </div>
    <button onclick='save()' data-en='Save and reboot' data-ru='Сохранить и перезагрузить'>Save and reboot</button>
    <p><a href='#' onclick='scan()' data-en='Scan networks' data-ru='Сканировать сети'>Scan networks</a></p>
    <ul id='nets'></ul>
  </div>
  <script>
    let LANG = __LANG__;
    function t(en, ru){ return LANG === 1 ? ru : en; }
    function applyLang(){
      document.querySelectorAll('[data-en]').forEach(el => {
        el.textContent = LANG === 1 ? el.getAttribute('data-ru') : el.getAttribute('data-en');
      });
    }
    function togglePass(){
      let p = document.getElementById('pass');
      if (p.type === 'password') p.type = 'text';
      else p.type = 'password';
    }
    function save(){
      let s = document.getElementById('ssid').value;
      let p = document.getElementById('pass').value;
      if(!s){alert(t('Enter SSID','Введите SSID'));return;}
      fetch('/wifi/save?ssid='+encodeURIComponent(s)+'&pass='+encodeURIComponent(p))
        .then(()=>{document.body.innerHTML='<h2>'+t('Saved. Rebooting...','Сохранено. Перезагрузка...')+'</h2>';setTimeout(()=>location.reload(),3000);});
    }
    function scan(){
      fetch('/wifi/scan').then(r=>r.text()).then(t=>{
        let arr = JSON.parse(t);
        let ul = document.getElementById('nets');
        ul.innerHTML = '';
        for(let i=0;i<arr.length;i++){
          let li = document.createElement('li');
          li.textContent = arr[i].ssid + ' (' + arr[i].rssi + ')';
          li.onclick = ()=>{document.getElementById('ssid').value = arr[i].ssid;};
          ul.appendChild(li);
        }
      });
    }
    applyLang();
  </script>
</body>
</html>)rawliteral";

// Local handler for setup root page
// Локальный обработчик корневой страницы настройки
static void handleSetupRoot() {
  String html = SETUP_HTML;
  html.replace("__AP_SSID__", AP_SSID);
  html.replace("__LANG__", String(language));
  setupServer->send(200, "text/html", html);
}

// Local handler: save WiFi credentials and reboot
// Локальный обработчик: сохранить учётные данные WiFi и перезагрузить
static void handleSetupSave() {
  String s = setupServer->arg("ssid");
  String p = setupServer->arg("pass");
  if (s.length() == 0) {
    setupServer->send(400, "text/plain", "empty ssid");
    return;
  }
  // Update existing network or add new
  // Обновить существующую сеть или добавить новую
  storageUpdateWifi(s, p);

  // Save settings before reboot
  // Сохранить настройки перед перезагрузкой
  storageSaveSettings();

  setupServer->send(200, "text/plain", "OK");
  delay(100);
  ESP.restart();
}

// 404 / captive portal fallback
// 404 / fallback для captive portal
static void handleSetupNotFound() {
  if (setupServer->uri() == "/" || setupServer->uri() == "/wifisetup") {
    handleSetupRoot();
    return;
  }
  setupServer->send(404, "text/plain", "Not found");
}

void wifiSetupBegin() {
  if (setupActive) return;
  setupActive = true;

  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASSWORD);
  Serial.print("AP started, IP: ");
  Serial.println(WiFi.softAPIP());

  dnsServer = new DNSServer();
  dnsServer->start(53, "*", WiFi.softAPIP());

  setupServer = new ESP8266WebServer(80);

  // Register all main handlers on setup server BEFORE onNotFound
  // Зарегистрировать все основные обработчики на setup-сервере ДО onNotFound
  handlersRegister(setupServer);

  // WiFi setup specific routes
  // Маршруты настройки WiFi
  setupServer->on("/wifisetup", handleSetupRoot);
  setupServer->on("/wifi/save", handleSetupSave);

  setupServer->onNotFound(handleSetupNotFound);
  setupServer->begin();
}

void wifiSetupLoop() {
  if (!setupActive) return;
  dnsServer->processNextRequest();
  setupServer->handleClient();
}

bool wifiSetupIsActive() {
  return setupActive;
}