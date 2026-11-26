// Settings page served by the device: open http://blob.local (or its IP)
// from a phone/laptop on the same WiFi.
#include <WebServer.h>
#include <ArduinoJson.h>
#include "App.h"

static WebServer server(80);

static const char PAGE[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Display Buddy</title>
<style>
:root{--bg:#11131a;--card:#1c1f2a;--text:#f2f3f7;--dim:#8a90a2;--accent:#5ee6b0}
*{box-sizing:border-box}body{margin:0;font:16px/1.4 system-ui,sans-serif;background:var(--bg);color:var(--text)}
main{max-width:520px;margin:0 auto;padding:20px}
h1{font-size:24px;margin:8px 0 18px}h2{font-size:15px;color:var(--dim);text-transform:uppercase;letter-spacing:.06em;margin:0 0 12px}
section{background:var(--card);border-radius:14px;padding:16px;margin-bottom:16px}
label{display:flex;justify-content:space-between;align-items:center;gap:12px;padding:8px 0}
input[type=text],input[type=number]{background:#11131a;border:1px solid #3a3f50;color:var(--text);border-radius:8px;padding:8px 10px;font:inherit;width:100%}
input[type=number]{width:90px}input[type=color]{width:56px;height:36px;border:0;background:none;padding:0}
.seg{display:flex;background:#11131a;border-radius:8px;padding:3px}
.seg button{border:0;background:none;color:var(--dim);padding:6px 14px;border-radius:6px;font:inherit;cursor:pointer}
.seg button.on{background:var(--accent);color:#11131a;font-weight:600}
.swatches{display:flex;gap:8px;flex-wrap:wrap;margin-top:6px}
.swatches span{width:30px;height:30px;border-radius:50%;cursor:pointer;border:2px solid transparent}
button.main{width:100%;background:var(--accent);color:#11131a;border:0;border-radius:10px;padding:12px;font:600 16px system-ui;cursor:pointer}
.todo{display:flex;align-items:center;gap:10px;padding:6px 0}.todo span{flex:1}.todo.done span{color:var(--dim);text-decoration:line-through}
.todo button{background:none;border:0;color:var(--dim);font-size:18px;cursor:pointer}
.row{display:flex;gap:8px}.hint{color:var(--dim);font-size:13px}#msg{text-align:center;color:var(--accent);min-height:20px}
</style></head><body><main>
<h1>Display Buddy</h1>

<section><h2>Location</h2>
<label>City <input type="text" id="city" placeholder="Leave empty to auto-detect" style="max-width:260px"></label>
<div class="hint">Now showing: <b id="place">-</b>. The clock follows this city's time zone.</div>
</section>

<section><h2>Display</h2>
<label>Clock <div class="seg" id="clock"><button data-v="24">24h</button><button data-v="12">12h</button></div></label>
<label>Temperature <div class="seg" id="units"><button data-v="C">&deg;C</button><button data-v="F">&deg;F</button></div></label>
<label>Brightness <input type="range" id="brightness" min="10" max="255"></label>
<label>Dim at night (22:00-07:00) <input type="checkbox" id="nightDim"></label>
</section>

<section><h2>Your Blob</h2>
<label>Name <input type="text" id="blobName" maxlength="19" style="max-width:200px"></label>
<label>Colour <input type="color" id="blobColor"></label>
<div class="swatches" id="sw"></div>
</section>

<section><h2>Focus timer</h2>
<label>Focus minutes <input type="number" id="focusMin" min="1" max="120"></label>
<label>Break minutes <input type="number" id="breakMin" min="1" max="60"></label>
</section>

<button class="main" id="save">Save settings</button>
<p id="msg"></p>

<section><h2>To-do list</h2>
<div id="todos"></div>
<div class="row" style="margin-top:8px"><input type="text" id="newTodo" maxlength="47" placeholder="Add a to-do..."><button class="main" id="add" style="width:auto;padding:8px 16px">Add</button></div>
<div class="hint" style="margin-top:6px">Up to 8. Tap one on the screen to tick it off.</div>
</section>
</main>
<script>
const $=id=>document.getElementById(id);
const COLORS=['#5ee6b0','#7db7ff','#ff7aa8','#ffb45c','#c59bff','#ffe066','#ff6b6b','#9be15d','#f2f3f7'];
let s={};
function seg(id,val){[...$(id).children].forEach(b=>b.classList.toggle('on',b.dataset.v==val))}
function segVal(id){return $(id).querySelector('.on').dataset.v}
['clock','units'].forEach(id=>$(id).onclick=e=>{if(e.target.dataset.v)seg(id,e.target.dataset.v)});
COLORS.forEach(c=>{const d=document.createElement('span');d.style.background=c;d.onclick=()=>{$('blobColor').value=c;accent(c)};$('sw').appendChild(d)});
function accent(c){document.documentElement.style.setProperty('--accent',c)}
$('blobColor').oninput=e=>accent(e.target.value);
function flash(t){$('msg').textContent=t;setTimeout(()=>$('msg').textContent='',2500)}
function render(st){
  s=st.settings;$('city').value=s.city;$('place').textContent=s.place||'detecting...';
  seg('clock',s.use24h?'24':'12');seg('units',s.fahrenheit?'F':'C');
  $('brightness').value=s.brightness;$('nightDim').checked=s.nightDim;
  $('blobName').value=s.blobName;$('blobColor').value=s.blobColor;accent(s.blobColor);
  $('focusMin').value=s.focusMin;$('breakMin').value=s.breakMin;
  const box=$('todos');box.innerHTML='';
  st.todos.forEach((t,i)=>{const r=document.createElement('div');r.className='todo'+(t.done?' done':'');
    r.innerHTML='<input type="checkbox"'+(t.done?' checked':'')+'><span></span><button title="Delete">&times;</button>';
    r.querySelector('span').textContent=t.text;
    r.querySelector('input').onchange=()=>todo({action:'toggle',i});
    r.querySelector('button').onclick=()=>todo({action:'delete',i});box.appendChild(r)});
  if(!st.todos.length)box.innerHTML='<div class="hint">No to-dos yet.</div>';
}
async function load(){render(await (await fetch('/api/state')).json())}
async function post(url,body){const r=await fetch(url,{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(body)});render(await r.json())}
function todo(b){return post('/api/todos',b)}
$('save').onclick=async()=>{await post('/api/settings',{city:$('city').value.trim(),use24h:segVal('clock')=='24',
  fahrenheit:segVal('units')=='F',brightness:+$('brightness').value,nightDim:$('nightDim').checked,
  blobName:$('blobName').value.trim()||'Blob',blobColor:$('blobColor').value,focusMin:+$('focusMin').value,breakMin:+$('breakMin').value});
  flash('Saved!');setTimeout(load,4000)};
$('add').onclick=()=>{const t=$('newTodo').value.trim();if(t){todo({action:'add',text:t});$('newTodo').value=''}};
$('newTodo').onkeydown=e=>{if(e.key=='Enter')$('add').click()};
load();
</script></body></html>)HTML";

static void sendState() {
  JsonDocument doc;
  JsonObject s = doc["settings"].to<JsonObject>();
  char color[8];
  snprintf(color, sizeof(color), "#%06X", (unsigned)(gSettings.blobColor & 0xFFFFFF));
  xSemaphoreTake(gDataMutex, portMAX_DELAY);
  s["city"] = gSettings.city;
  s["place"] = gSettings.place;
  xSemaphoreGive(gDataMutex);
  s["use24h"] = gSettings.use24h;
  s["fahrenheit"] = gSettings.fahrenheit;
  s["brightness"] = gSettings.brightness;
  s["nightDim"] = gSettings.nightDim;
  s["blobName"] = gSettings.blobName;
  s["blobColor"] = color;
  s["focusMin"] = gSettings.focusMin;
  s["breakMin"] = gSettings.breakMin;
  JsonArray t = doc["todos"].to<JsonArray>();
  for (int i = 0; i < gTodos.count; i++) {
    JsonObject o = t.add<JsonObject>();
    o["text"] = gTodos.items[i].text;
    o["done"] = gTodos.items[i].done;
  }
  String out;
  serializeJson(doc, out);
  server.send(200, "application/json", out);
}

static bool readBody(JsonDocument& doc) {
  if (!server.hasArg("plain") || deserializeJson(doc, server.arg("plain"))) {
    server.send(400, "text/plain", "bad json");
    return false;
  }
  return true;
}

static void handleSettings() {
  JsonDocument doc;
  if (!readBody(doc)) return;
  const char* city = doc["city"] | "";
  xSemaphoreTake(gDataMutex, portMAX_DELAY);
  bool cityChanged = strcmp(city, gSettings.city) != 0;
  snprintf(gSettings.city, sizeof(gSettings.city), "%s", city);
  if (cityChanged) gSettings.place[0] = 0;
  xSemaphoreGive(gDataMutex);
  gSettings.use24h = doc["use24h"] | gSettings.use24h;
  gSettings.fahrenheit = doc["fahrenheit"] | gSettings.fahrenheit;
  gSettings.brightness = constrain((int)(doc["brightness"] | 200), 10, 255);
  gSettings.nightDim = doc["nightDim"] | gSettings.nightDim;
  snprintf(gSettings.blobName, sizeof(gSettings.blobName), "%s", (const char*)(doc["blobName"] | "Blob"));
  const char* col = doc["blobColor"] | "#5EE6B0";
  if (col[0] == '#') gSettings.blobColor = strtoul(col + 1, nullptr, 16) & 0xFFFFFF;
  gSettings.focusMin = constrain((int)(doc["focusMin"] | 25), 1, 120);
  gSettings.breakMin = constrain((int)(doc["breakMin"] | 5), 1, 60);
  xSemaphoreTake(gDataMutex, portMAX_DELAY);
  saveSettings();
  xSemaphoreGive(gDataMutex);
  applyBlobColor();
  if (cityChanged) netRequestLocationUpdate();
  showToast("Settings saved");
  sendState();
}

static void handleTodos() {
  JsonDocument doc;
  if (!readBody(doc)) return;
  const char* action = doc["action"] | "";
  int i = doc["i"] | -1;
  if (!strcmp(action, "add") && gTodos.count < MAX_TODOS) {
    Todo& t = gTodos.items[gTodos.count++];
    snprintf(t.text, sizeof(t.text), "%s", (const char*)(doc["text"] | ""));
    t.done = false;
  } else if (!strcmp(action, "toggle") && i >= 0 && i < gTodos.count) {
    gTodos.items[i].done = !gTodos.items[i].done;
  } else if (!strcmp(action, "delete") && i >= 0 && i < gTodos.count) {
    for (int k = i; k < gTodos.count - 1; k++) gTodos.items[k] = gTodos.items[k + 1];
    gTodos.count--;
  }
  saveTodos();
  sendState();
}

void webBegin() {
  server.on("/", HTTP_GET, [] { server.send_P(200, "text/html", PAGE); });
  server.on("/api/state", HTTP_GET, sendState);
  server.on("/api/settings", HTTP_POST, handleSettings);
  server.on("/api/todos", HTTP_POST, handleTodos);
  server.onNotFound([] { server.send(404, "text/plain", "not found"); });
  server.begin();
}

void webLoop() { server.handleClient(); }
