// Pagina di stato su http://iris.local (o sull'IP), attiva quando Iris è collegato al Wi-Fi di casa.
// Solo lettura: mostra Wi-Fi, stampante, stampa, bobine e sensore. Il pulsante "Configura" apre
// l'hotspot Iris come quello sullo schermo. Quando l'hotspot è aperto la porta 80 la usa il portale.
#include "webstatus.h"
#include "model.h"
#include "net.h"
#include "config.h"
#include "i18n.h"
#include "settings.h"
#include "widget.h"
#include <WebServer.h>
#include <ArduinoJson.h>

static WebServer s_srv(80);
static bool s_on = false, s_routes = false;

static const char PAGE[] PROGMEM = R"HTML(<!doctype html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>Iris</title><style>
:root{--bg:#15171D;--card:#1F222A;--pill:#0C0D10;--t:#fff;--d:#8E9099;--c:#5DE0E6;--ok:#5DCAA5;--r:#E24B4A}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--t);font:16px/1.4 system-ui,sans-serif;padding:20px 16px}
main{max-width:460px;margin:0 auto}h1{font-size:26px;margin:0 0 4px;display:flex;gap:10px;align-items:center}
.sub{color:var(--d);margin:0 0 18px}.card{background:var(--card);border-radius:16px;padding:14px 16px;margin:10px 0}
.row{display:flex;justify-content:space-between;gap:12px;padding:4px 0}.k{color:var(--d)}.v{text-align:right;font-weight:700;overflow-wrap:anywhere}
.dot{display:inline-block;width:10px;height:10px;border-radius:50%;margin-right:6px}.sp{display:inline-block;width:12px;height:12px;border-radius:50%;margin-right:8px;vertical-align:-1px}
.bar{height:8px;background:var(--pill);border-radius:4px;overflow:hidden;margin-top:8px}.bar i{display:block;height:100%;background:var(--c)}
button{width:100%;border:0;border-radius:24px;padding:13px;font:700 16px system-ui;background:#378ADD;color:#fff;margin-top:14px}
.note{color:var(--d);font-size:13px;text-align:center;margin-top:8px}.low{color:var(--r)}
.sw{position:relative;width:50px;height:28px;flex:none}.sw input{opacity:0;width:0;height:0}.sw i{position:absolute;inset:0;background:#2A2D36;border-radius:14px;transition:.2s}.sw i:before{content:"";position:absolute;width:22px;height:22px;left:3px;top:3px;background:#fff;border-radius:50%;transition:.2s}.sw input:checked+i{background:#1D9E75}.sw input:checked+i:before{transform:translateX(22px)}
.ch{font:700 15px ui-monospace,monospace;color:var(--c);overflow-wrap:anywhere;user-select:all;padding:6px 0}.wn{color:var(--d);font-size:13px;margin:6px 0 0}
</style><script src="/i18n.js"></script></head><body><main>
<h1><svg width="30" height="30" viewBox="0 0 30 30"><path d="M2 15Q15 3 28 15Q15 27 2 15Z" fill="none" stroke="#5DE0E6" stroke-width="2.5"/><circle cx="15" cy="15" r="5" fill="#5DE0E6"/></svg>Iris</h1>
<p class="sub" id="ver"></p>
<div class="card" id="net"></div><div class="card" id="print"></div><div class="card" id="spools"></div><div class="card" id="env"></div>
<div class="card"><div class="row" style="align-items:center"><b data-t="st_widget"></b><label class="sw"><input type="checkbox" id="wg"><i></i></label></div>
<div class="k" data-t="st_channel"></div><div class="ch" id="ch"></div><div id="wls"></div><p class="wn" data-t="st_widget_note"></p></div>
<button id="cfg" data-t="st_setup"></button><p class="note" data-t="st_note"></p>
</main><script>
// Scritte da i18n_strings.h (/i18n.js), nella lingua dello schermo
const TT=typeof I18N!="undefined"?I18N:{lang:"it",t:{}},L=TT.lang,t=k=>{const e=TT.t[k];return e?e[L=="en"?1:0]:k};
document.documentElement.lang=L;document.querySelectorAll("[data-t]").forEach(e=>e.innerHTML=t(e.dataset.t));
const $=i=>document.getElementById(i),esc=s=>String(s).replace(/[&<>"]/g,c=>({"&":"&amp;","<":"&lt;",">":"&gt;",'"':"&quot;"}[c]));
const row=(k,v,c="")=>`<div class="row"><span class="k">${k}</span><span class="v ${c}">${v}</span></div>`;
const dot=ok=>`<span class="dot" style="background:${ok?"#5DCAA5":"#E24B4A"}"></span>`;
const g=n=>n>=1000?(n/1000).toFixed(2).replace(".",",")+" kg":Math.round(n)+" g";
async function load(){try{const d=await(await fetch("/api/state")).json();
$("ver").textContent="iris.local · "+d.ip+" · "+d.version;
$("net").innerHTML=row("Wi-Fi",dot(true)+esc(d.ssid))+row(t("st_printer"),dot(d.online)+esc(d.printer||"--"))+row(t("st_state"),esc(d.msg));
const p=d.print;$("print").innerHTML=p.active?row(t("st_print"),esc(p.file))+row(t("st_progress"),p.percent+"%")+row(t("st_layer"),p.layer+"/"+p.layers)+row(t("st_left"),p.min>=60?Math.floor(p.min/60)+" h "+String(p.min%60).padStart(2,"0")+" min":p.min+" min")+row(t("st_temps"),p.nozzle+"° · "+p.bed+"°")+`<div class="bar"><i style="width:${p.percent}%"></i></div>`:row(t("st_print"),t("st_none"))+row(t("st_temps"),p.nozzle+"° · "+p.bed+"°");
$("spools").innerHTML=d.spools.length?d.spools.map(s=>row(`<span class="sp" style="background:#${s.color}"></span>${esc(s.slot)}`,esc(s.type)+" · "+(s.known?g(s.grams):"? g")+(s.active?" ◀":""),s.known&&s.grams<d.low?"low":"")).join(""):row(t("st_spools"),t("st_none"));
const w=d.widget;$("ch").textContent=w.channel;if(document.activeElement!==$("wg"))$("wg").checked=w.on;
$("wls").innerHTML=w.on?row(t("st_last_sent"),w.code&&w.code!=200?`<span class="low">${t("st_failed")} (${w.code})</span>`:w.last?new Date(w.last*1000).toLocaleTimeString(L,{hour:"2-digit",minute:"2-digit"}):t("st_never")):"";
$("env").innerHTML=d.sensor?row(t("st_temp"),d.temp.toFixed(1).replace(".",",")+" °C")+row(t("st_hum"),Math.round(d.hum)+"%")+(d.press?row(t("st_press"),Math.round(d.press)+" hPa"):""):row(t("st_sensor"),dot(false)+t("st_not_connected"));
}catch(e){}}
$("cfg").onclick=async()=>{if(confirm(t("st_ask_portal"))){await fetch("/api/portal",{method:"POST"});$("cfg").textContent=t("st_portal_open")}};
$("wg").onchange=async e=>{await fetch("/api/widget",{method:"POST",body:e.target.checked?"1":"0"});load()};
load();setInterval(load,5000);
</script></body></html>)HTML";

static void h_state() {
  JsonDocument d;
  model_lock();
  const Model &m = model();
  d["version"] = FW_VERSION;
  d["ip"] = m.ip;
  d["ssid"] = m.wifi_ssid;
  d["printer"] = m.printer_name;
  d["online"] = m.net == NET_ONLINE;
  d["msg"] = m.net_msg;
  d["low"] = CFG_LOW_GRAMS;
  JsonObject p = d["print"].to<JsonObject>();
  const PrintInfo &pi = m.print;
  p["active"] = pi.state == PS_RUNNING || pi.state == PS_PREPARE || pi.state == PS_PAUSE;
  p["file"] = pi.file;
  p["percent"] = pi.percent;
  p["layer"] = pi.layer;
  p["layers"] = pi.total_layers;
  p["min"] = pi.remaining_min;
  p["nozzle"] = (int)lroundf(pi.nozzle);
  p["bed"] = (int)lroundf(pi.bed);
  JsonArray sp = d["spools"].to<JsonArray>();
  static const char *AMS[] = {"A1", "A2", "A3", "A4"};
  for (int i = 0; i < SLOT_COUNT; i++) {
    const Slot &s = m.slot[i];
    bool relevant = m.ams_present ? i < 4 : i == SLOT_EXT;
    if (!relevant || !s.present) continue;
    JsonObject o = sp.add<JsonObject>();
    o["slot"] = i == SLOT_EXT ? T(S_EXTERNAL) : AMS[i];
    o["type"] = String(s.type) + " " + color_name(s.color);
    char c[8];
    snprintf(c, sizeof(c), "%06lX", (unsigned long)(s.color & 0xFFFFFF));
    o["color"] = String(c);   // copia: il buffer è temporaneo
    o["known"] = s.known;
    o["grams"] = s.grams;
    o["active"] = m.active_slot == i;
  }
  d["sensor"] = m.sensor_ok;
  if (m.sensor_ok) {
    if (!isnan(m.temp)) d["temp"] = m.temp;
    if (!isnan(m.hum)) d["hum"] = m.hum;
    if (!isnan(m.pressure)) d["press"] = m.pressure;
  }
  model_unlock();
  WidgetStatus ws = widget_status();
  JsonObject w = d["widget"].to<JsonObject>();
  w["on"] = ws.enabled;
  w["channel"] = settings().ntfy_topic;
  w["last"] = ws.last_ok;
  w["code"] = ws.last_code;
  String out;
  serializeJson(d, out);
  s_srv.sendHeader("Cache-Control", "no-store");
  s_srv.send(200, "application/json", out);
}

void webstatus_loop(bool should_run) {
  if (should_run && !s_on) {
    if (!s_routes) {
      s_routes = true;
      s_srv.on("/", [] { s_srv.send_P(200, "text/html; charset=utf-8", PAGE); });
      s_srv.on("/api/state", h_state);
      s_srv.on("/i18n.js", [] {
        s_srv.sendHeader("Cache-Control", "no-store");
        s_srv.send(200, "application/javascript; charset=utf-8", i18n_web_js());
      });
      s_srv.on("/api/portal", HTTP_POST, [] {
        s_srv.send(200, "text/plain", "ok");
        net_request_portal(true);
      });
      // Interruttore "Widget iPhone": corpo "1" acceso, "0" spento
      s_srv.on("/api/widget", HTTP_POST, [] {
        widget_set_enabled(s_srv.arg("plain") == "1");
        s_srv.send(200, "text/plain", "ok");
      });
      s_srv.onNotFound([] { s_srv.send(404, "text/plain", T(S_NOT_FOUND)); });
    }
    s_srv.begin();
    s_on = true;
    Serial.println("[web] pagina di stato su http://iris.local");
  } else if (!should_run && s_on) {
    s_srv.stop();
    s_on = false;
  }
  if (s_on) s_srv.handleClient();
}
