#include "web.h"
#include "globals.h"
#include "storage.h"

// Return effect metadata as JSON. Includes both EN and RU names.
// Вернуть метаданные эффектов в JSON. Включает имена EN и RU.
String getEffectMetaJSON() {
  String s = "[";
  for (int i = 0; i < NUM_EFFECTS; i++) {
    if (i) s += ",";
    s += "{\"nameEn\":\"";
    s += effectMeta[i].nameEn;
    s += "\",\"nameRu\":\"";
    s += effectMeta[i].nameRu;
    s += "\",\"color\":";
    s += effectMeta[i].usesColor ? "true" : "false";
    s += ",\"palette\":";
    s += effectMeta[i].usesPalette ? "true" : "false";
    s += ",\"speed\":";
    s += effectMeta[i].usesSpeed ? "true" : "false";
    s += ",\"scale\":";
    s += effectMeta[i].usesScale ? "true" : "false";
    s += ",\"fade\":";
    s += effectMeta[i].usesFade ? "true" : "false";
    s += ",\"dir\":";
    s += effectMeta[i].usesDir ? "true" : "false";
    s += "}";
  }
  s += "]";
  return s;
}

// Build HTML list of saved WiFi networks for server-side rendering
// Собрать HTML список сохранённых WiFi сетей для серверного рендеринга
static String buildWifiListHTML() {
  uint8_t c = storageWifiCount();
  if (c == 0) return "<div>No saved networks</div>";
  String s = "";
  for (uint8_t i = 0; i < c; i++) {
    WifiCred w = storageGetWifi(i);
    s += "<li><span>";
    s += w.ssid;
    s += "</span><button class='del' onclick='removeNet(";
    s += String(i);
    s += ")'>X</button></li>";
  }
  return s;
}

// Main control page. All labels are bilingual: data-en and data-ru attributes.
// Главная страница управления. Все подписи двуязычные: атрибуты data-en и data-ru.
// Color picker removed, HSV sliders are used instead.
// Color picker убран, используются ползунки HSV.
// Palette brightness slider is shown only in palette mode.
// Ползунок яркости палитры показывается только в режиме палитры.
String getHTML() {
  String html = R"rawliteral(<!DOCTYPE html>
<html>
<head>
  <meta charset='UTF-8'>
  <meta name='viewport' content='width=device-width,initial-scale=1'>
  <title>LED Control</title>
  <style>
    body{font-family:Arial;background:#111;color:#eee;text-align:center;padding:20px;}
    select,input[type=range],input[type=number]{margin:6px;padding:6px;border-radius:6px;border:none;}
    .box{background:#222;padding:20px;border-radius:12px;max-width:460px;margin:auto;}
    hr{border:1px solid #333;margin:15px 0;}
    label{display:block;margin-top:8px;}
    #gear{position:fixed;top:12px;left:12px;font-size:28px;color:#0af;cursor:pointer;text-decoration:none;}
    #lang{position:fixed;top:12px;right:12px;font-size:16px;color:#0af;cursor:pointer;background:none;border:1px solid #0af;border-radius:6px;padding:4px 10px;}
  </style>
</head>
<body>
  <a id='gear' href='/wifi'>⚙</a>
  <button id='lang' onclick='toggleLang()'>RU</button>
  <div class='box'>
    <h2 data-en='WS2812 Control' data-ru='Управление WS2812'>WS2812 Control</h2>

    <label data-en='Effect:' data-ru='Эффект:'>Effect:</label>
    <select id='effect' onchange='setEffect(this.value)'></select>
    <hr>

    <div id='row-hsv'>
      <label><span data-en='Hue (H)' data-ru='Оттенок (H)'>Hue (H)</span>: <span id='hval'>__HUE__</span></label>
      <input type='range' id='hSlider' min='0' max='255' value='__HUE__' oninput='setH(this.value)'>
      <label><span data-en='Saturation (S)' data-ru='Насыщенность (S)'>Saturation (S)</span>: <span id='sv'>__SAT__</span></label>
      <input type='range' id='sSlider' min='0' max='255' value='__SAT__' oninput='setS(this.value)'>
      <label><span data-en='Value (V)' data-ru='Яркость цвета (V)'>Value (V)</span>: <span id='vv'>__VAL__</span></label>
      <input type='range' id='vSlider' min='0' max='255' value='__VAL__' oninput='setV(this.value)'>
      <hr>
    </div>

    <div id='row-colorMode'>
      <label data-en='Color mode:' data-ru='Цветовой режим:'>Color mode:</label>
      <select id='colorMode' onchange='setColorMode(this.value)'>
        <option value='0' __CMODE_0__ data-en='Static color' data-ru='Статичный цвет'>Static color</option>
        <option value='1' __CMODE_1__ data-en='Palette' data-ru='Палитра'>Palette</option>
      </select>
      <hr>
    </div>

    <div id='row-palette'>
      <label data-en='Palette:' data-ru='Палитра:'>Palette:</label>
      <select id='palette' onchange='setPalette(this.value)'>
        <option value='0' __PAL_0__>Rainbow</option>
        <option value='1' __PAL_1__>RainbowStripe</option>
        <option value='2' __PAL_2__>Cloud</option>
        <option value='3' __PAL_3__>Party</option>
        <option value='4' __PAL_4__>Lava</option>
        <option value='5' __PAL_5__>Ocean</option>
        <option value='6' __PAL_6__ data-en='Fireplace (warm)' data-ru='Fireplace (тёплая)'>Fireplace (warm)</option>
      </select>
      <hr>
    </div>

    <div id='row-paletteBright'>
      <label><span data-en='Palette brightness' data-ru='Яркость палитры'>Palette brightness</span>: <span id='pbval'>__PALBRIGHT__</span></label>
      <input type='range' id='pbSlider' min='0' max='255' value='__PALBRIGHT__' oninput='setPaletteBright(this.value)'>
      <hr>
    </div>

    <div id='row-speed'>
      <label><span data-en='Speed' data-ru='Скорость'>Speed</span>: <span id='spdval'>__SPEED__</span>%</label>
      <input type='range' min='1' max='200' value='__SPEED__' oninput='setSpeed(this.value)'>
      <hr>
    </div>

    <div id='row-scale'>
      <label><span data-en='Scale' data-ru='Масштаб'>Scale</span>: <span id='scval'>__SCALE__</span></label>
      <input type='range' min='1' max='50' value='__SCALE__' oninput='setScale(this.value)'>
      <hr>
    </div>

    <div id='row-fade'>
      <label><span data-en='Fade (tail)' data-ru='Плавность (шлейф)'>Fade (tail)</span>: <span id='fval'>__FADE__</span>%</label>
      <input type='range' min='0' max='100' value='__FADE__' oninput='setFade(this.value)'>
      <hr>
    </div>

    <div id='row-dir'>
      <label><input type='checkbox' id='dir' __DIR__ onchange='setDir(this.checked)'>
      <span data-en='Reverse direction' data-ru='Реверс направления'>Reverse direction</span></label>
    </div>

    <hr>
    <div id='row-leds'>
      <label><span data-en='Number of LEDs' data-ru='Количество светодиодов'>Number of LEDs</span>:</label>
      <input type='number' id='leds' min='__LEDS_MIN__' max='__LEDS_MAX__' value='__NUMLEDS__' onchange='setLeds(this.value)'>
    </div>

  </div>
  <script>
    let META = [];
    let LANG = __LANG__;

    function t(en, ru){ return LANG === 1 ? ru : en; }

    function applyLang(){
      document.querySelectorAll('[data-en]').forEach(el => {
        if (el.tagName === 'OPTION') {
          el.textContent = LANG === 1 ? el.getAttribute('data-ru') : el.getAttribute('data-en');
        } else {
          el.textContent = LANG === 1 ? el.getAttribute('data-ru') : el.getAttribute('data-en');
        }
      });
      let sel = document.getElementById('effect');
      if (sel && META.length) {
        for (let i = 0; i < META.length; i++) {
          sel.options[i].textContent = LANG === 1 ? META[i].nameRu : META[i].nameEn;
        }
      }
      document.getElementById('lang').textContent = LANG === 1 ? 'EN' : 'RU';
    }

    function toggleLang(){
      LANG = LANG === 1 ? 0 : 1;
      fetch('/lang?val=' + LANG);
      applyLang();
    }

    function q(u){fetch(u);}
    function setEffect(v){q('/effect?val='+v); updateUI(parseInt(v));}
    function setH(v){document.getElementById('hval').innerText=v;q('/hsv?h='+v+'&s='+document.getElementById('sSlider').value+'&v='+document.getElementById('vSlider').value);}
    function setS(v){document.getElementById('sv').innerText=v;q('/hsv?h='+document.getElementById('hSlider').value+'&s='+v+'&v='+document.getElementById('vSlider').value);}
    function setV(v){document.getElementById('vv').innerText=v;q('/hsv?h='+document.getElementById('hSlider').value+'&s='+document.getElementById('sSlider').value+'&v='+v);}
    function setColorMode(v){q('/colorMode?val='+v); updatePaletteVisibility(); updateUI(parseInt(document.getElementById('effect').value));}
    function setPalette(v){q('/palette?val='+v);}
    function setPaletteBright(v){document.getElementById('pbval').innerText=v;q('/paletteBright?val='+v);}
    function setSpeed(v){document.getElementById('spdval').innerText=v;q('/speed?val='+v);}
    function setScale(v){document.getElementById('scval').innerText=v;q('/scale?val='+v);}
    function setFade(v){document.getElementById('fval').innerText=v;q('/fade?val='+v);}
    function setDir(v){q('/dir?val='+(v?1:0));}
    function setLeds(v){q('/leds?val='+v);}

    function show(id, on){
      document.getElementById(id).style.display = on ? 'block' : 'none';
    }

    function updatePaletteVisibility(){
      let cm = parseInt(document.getElementById('colorMode').value);
      let m = META[parseInt(document.getElementById('effect').value)] || {};
      show('row-palette', m.palette && cm === 1);
      show('row-paletteBright', m.palette && cm === 1);
    }

    function updateUI(effIdx){
      let m = META[effIdx] || {};
      let cm = parseInt(document.getElementById('colorMode').value);
      show('row-hsv',       m.color && cm === 0);
      show('row-colorMode', m.color);
      show('row-speed',     m.speed);
      show('row-scale',     m.scale);
      show('row-fade',      m.fade);
      show('row-dir',       m.dir);
      updatePaletteVisibility();
    }

    fetch('/meta').then(r => r.text()).then(t => {
      META = JSON.parse(t);
      let sel = document.getElementById('effect');
      sel.innerHTML = '';
      for (let i = 0; i < META.length; i++) {
        let o = document.createElement('option');
        o.value = i;
        o.textContent = LANG === 1 ? META[i].nameRu : META[i].nameEn;
        if (i == __EFFECT_IDX__) o.selected = true;
        sel.appendChild(o);
      }
      applyLang();
      updateUI(__EFFECT_IDX__);
    });
  </script>
</body>
</html>)rawliteral";

  for (int i = 0; i < 2; i++) {
    html.replace("__CMODE_" + String(i) + "__", colorMode == i ? "selected" : "");
  }
  for (int i = 0; i < 7; i++) {
    html.replace("__PAL_" + String(i) + "__", paletteIndex == i ? "selected" : "");
  }
  html.replace("__EFFECT_IDX__", String(currentEffect));
  html.replace("__LANG__", String(language));

  html.replace("__HUE__", String(hue));
  html.replace("__SAT__", String(sat));
  html.replace("__VAL__", String(val));
  html.replace("__SPEED__", String(speed));
  html.replace("__SCALE__", String(scale));
  html.replace("__FADE__", String(fadePercent));
  html.replace("__DIR__", direction ? "checked" : "");

  html.replace("__LEDS_MIN__", String(LEDS_MIN));
  html.replace("__LEDS_MAX__", String(LEDS_MAX));
  html.replace("__NUMLEDS__", String(numLeds));

  html.replace("__PALBRIGHT__", String(paletteBrightness));

  return html;
}

// WiFi management page with server-side rendered saved networks list
// and static IP last octet setting
// Страница управления WiFi с серверным рендерингом списка сохранённых сетей
// и настройкой последнего октета статичного IP
String getWifiPageHTML() {
  String html = R"rawliteral(<!DOCTYPE html>
<html>
<head>
  <meta charset='UTF-8'>
  <meta name='viewport' content='width=device-width,initial-scale=1'>
  <title>WiFi Management</title>
  <style>
    body{font-family:Arial;background:#111;color:#eee;text-align:center;padding:20px;}
    .box{background:#222;padding:20px;border-radius:12px;max-width:460px;margin:auto;}
    input{width:100%;margin:6px 0;padding:10px;border-radius:6px;border:none;font-size:16px;}
    button{background:#0af;color:#fff;border:none;padding:10px 20px;border-radius:6px;margin:6px;cursor:pointer;font-size:16px;}
    button:hover{background:#08c;}
    ul{list-style:none;padding:0;}
    li{background:#333;margin:4px 0;padding:8px;border-radius:6px;display:flex;justify-content:space-between;align-items:center;}
    .del{background:#c33;padding:4px 10px;border-radius:4px;cursor:pointer;}
    a{color:#0af;display:block;margin-top:20px;}
    .passrow{display:flex;gap:6px;align-items:center;}
    .passrow input{flex:1;}
    .eye{background:#333;color:#0af;padding:10px 14px;border-radius:6px;cursor:pointer;font-size:16px;}
  </style>
</head>
<body>
  <div class='box'>
    <h2 data-en='WiFi Networks' data-ru='WiFi сети'>WiFi Networks</h2>
    <ul id='list'>__WIFI_LIST__</ul>

    <h3 data-en='Add network' data-ru='Добавить сеть'>Add network</h3>
    <input type='text' id='ssid' placeholder='SSID'>
    <div class='passrow'>
      <input type='password' id='pass' placeholder='Password'>
      <button class='eye' type='button' onclick='togglePass()'>👁</button>
    </div>
    <button onclick='add()' data-en='Add' data-ru='Добавить'>Add</button>

    <p><a href='#' onclick='scan()' data-en='Scan' data-ru='Сканировать'>Scan</a></p>
    <ul id='nets'></ul>

    <hr>
    <h3 data-en='Static IP' data-ru='Статичный IP'>Static IP</h3>
    <label><span data-en='Last octet' data-ru='Последний октет'>Last octet</span>:</label>
    <input type='number' id='staticip' min='1' max='254' value='__STATICIP__' onchange='setStaticIp(this.value)'>

    <a href='/' data-en='Back' data-ru='Назад'>Back</a>
  </div>
  <script>
    let LANG = __LANG__;
    function t(en, ru){ return LANG === 1 ? ru : en; }
    function applyLang(){
      document.querySelectorAll('[data-en]').forEach(el => {
        if (el.tagName === 'INPUT' && el.placeholder) {
          el.placeholder = LANG === 1 ? el.getAttribute('data-ru') : el.getAttribute('data-en');
        } else {
          el.textContent = LANG === 1 ? el.getAttribute('data-ru') : el.getAttribute('data-en');
        }
      });
    }

    function togglePass(){
      let p = document.getElementById('pass');
      if (p.type === 'password') p.type = 'text';
      else p.type = 'password';
    }

    function removeNet(i){
      fetch('/wifi/remove?i='+i).then(()=>location.reload());
    }

    function add(){
      let s = document.getElementById('ssid').value;
      let p = document.getElementById('pass').value;
      if(!s){alert(t('SSID is empty','SSID пуст'));return;}
      fetch('/wifi/add?ssid='+encodeURIComponent(s)+'&pass='+encodeURIComponent(p))
        .then(()=>location.reload());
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
    function setStaticIp(v){fetch('/staticip?val='+v);}
    applyLang();
  </script>
</body>
</html>)rawliteral";

  html.replace("__WIFI_LIST__", buildWifiListHTML());
  html.replace("__LANG__", String(language));
  html.replace("__STATICIP__", String(staticIpLastOctet));
  return html;
}