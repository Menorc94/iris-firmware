#pragma once
// Pagina web del portale di configurazione (servita da portal.cpp su http://192.168.4.1).
// Niente scritte qui: data-t="chiave" (testo), data-tp="chiave" (placeholder) e t("chiave") nello
// script prendono il testo da i18n_strings.h (righe W(...)), servito dalla scheda come /i18n.js.
// In cima la scelta Italiano / English: vale subito anche per lo schermo (POST /api/lang).
static const char PORTAL_HTML[] PROGMEM = R"HTML(<!doctype html>
<html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="theme-color" content="#0b0e11">
<title>Iris</title>
<style>
:root{--bg:#0b0e11;--card:#14191f;--field:#0f1317;--line:#252d36;--txt:#eef1f4;--dim:#8a939c;--acc:#00ae42;--acc2:#3dff8a;--err:#ff6b6f;--r:14px}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
html,body{margin:0;background:radial-gradient(120% 60% at 50% -10%,#0f2a1c 0%,var(--bg) 60%) fixed;color:var(--txt);
 font:16px/1.45 -apple-system,BlinkMacSystemFont,"Segoe UI",Roboto,sans-serif;min-height:100%}
main{max-width:440px;margin:0 auto;padding:18px 18px calc(28px + env(safe-area-inset-bottom))}
.lang{display:flex;gap:4px;margin:0 auto 14px;padding:4px;background:var(--card);border:1px solid var(--line);border-radius:14px;width:max-content}
.lang button{border:0;background:none;color:var(--dim);padding:9px 18px;border-radius:10px;font-size:15px;font-weight:700}
.lang button.on{background:var(--acc);color:#fff}
header{text-align:center;margin-bottom:22px}
.logo{width:76px;height:76px;margin:0 auto 10px;filter:drop-shadow(0 0 18px rgba(0,174,66,.45))}
h1{font-size:26px;margin:0;letter-spacing:.5px}header p{margin:4px 0 0;color:var(--dim);font-size:15px}
.card{background:var(--card);border:1px solid var(--line);border-radius:22px;padding:20px;box-shadow:0 20px 50px rgba(0,0,0,.35)}
.sec{font-size:12px;font-weight:700;letter-spacing:1.2px;text-transform:uppercase;color:var(--dim);margin:2px 0 10px}
.sec+.sec,.gap{margin-top:22px}
label{display:block;font-size:13px;color:var(--dim);margin:12px 0 6px}
.f{position:relative}
input,select,textarea{width:100%;padding:14px;border-radius:var(--r);border:1px solid var(--line);background:var(--field);color:var(--txt);font-size:16px;outline:none;transition:border-color .15s,box-shadow .15s}
input:focus,select:focus,textarea:focus{border-color:var(--acc);box-shadow:0 0 0 3px rgba(0,174,66,.18)}
.f input{padding-right:52px}
.eye{position:absolute;right:6px;top:50%;transform:translateY(-50%);border:0;background:none;color:var(--dim);padding:10px;font-size:13px}
.net{display:flex;align-items:center;gap:12px;padding:12px 14px;border:1px solid var(--line);border-radius:var(--r);background:var(--field)}
.net .n{flex:1;min-width:0}.net b{display:block;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}.net small{color:var(--dim)}
.chg{border:0;background:#1d242c;color:var(--txt);padding:8px 12px;border-radius:10px;font-size:14px}
.bars{display:flex;gap:2px;align-items:flex-end;height:16px}.bars i{width:4px;background:var(--line);border-radius:1px}
.bars i:nth-child(1){height:5px}.bars i:nth-child(2){height:9px}.bars i:nth-child(3){height:13px}.bars i:nth-child(4){height:16px}
.bars i.on{background:var(--acc2)}
.list{margin-top:8px;border:1px solid var(--line);border-radius:var(--r);overflow:hidden;max-height:260px;overflow-y:auto}
.it{display:flex;align-items:center;gap:12px;padding:12px 14px;border-top:1px solid var(--line);cursor:pointer}.it:first-child{border-top:0}
.it.sel{background:#10261a}.it span{flex:1;min-width:0;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
.it small{color:var(--dim)}
.row{display:flex;gap:8px;margin-top:8px}.row button{flex:1}
.ghost{border:1px solid var(--line);background:none;color:var(--txt);padding:10px;border-radius:12px;font-size:14px}
.main{margin-top:22px;width:100%;padding:16px;border:0;border-radius:16px;font-size:17px;font-weight:700;color:#fff;
 background:linear-gradient(135deg,#00c24a,#00953a);box-shadow:0 10px 26px rgba(0,174,66,.35);display:flex;justify-content:center;align-items:center;gap:10px}
.main:disabled{opacity:.75}
.spin{width:18px;height:18px;border:2.5px solid rgba(255,255,255,.35);border-top-color:#fff;border-radius:50%;animation:r .8s linear infinite;display:none}
.busy .spin{display:block}@keyframes r{to{transform:rotate(360deg)}}
.status{margin-top:14px;font-size:15px;color:var(--dim);text-align:center;min-height:1.4em}.status.err{color:var(--err)}
.code{margin-top:18px;padding:16px;border-radius:16px;background:#10261a;border:1px solid #1f5a35;animation:in .3s}
.code input{font-size:24px;letter-spacing:8px;text-align:center}
@keyframes in{from{opacity:0;transform:translateY(-6px)}}
.hidden{display:none!important}
details{margin-top:18px;color:var(--dim);font-size:14px}summary{cursor:pointer;padding:6px 0}
details ol{padding-left:20px}details li{margin-bottom:6px}details b{color:var(--txt)}
.done{text-align:center;padding:26px 6px}
.check{width:96px;height:96px;margin:0 auto 16px;border-radius:50%;background:radial-gradient(circle,#00c24a,#007a2f);display:grid;place-items:center;animation:pop .5s cubic-bezier(.2,1.6,.4,1);box-shadow:0 0 40px rgba(0,174,66,.5)}
.check svg{width:48px;height:48px}@keyframes pop{from{transform:scale(.3);opacity:0}}
.done h2{margin:0 0 6px;font-size:24px}.done p{color:var(--dim);margin:0}
</style><script src="/i18n.js"></script></head><body><main>
<div class="lang" id="lang"><button type="button" data-l="it">Italiano</button><button type="button" data-l="en">English</button></div>
<header>
<svg class="logo" viewBox="0 0 100 100"><defs><radialGradient id="g" cx=".45" cy=".4"><stop offset="0" stop-color="#3dff8a"/><stop offset="1" stop-color="#00602a"/></radialGradient></defs>
<path d="M6 50Q50 6 94 50Q50 94 6 50Z" fill="#edeff2" stroke="#00ae42" stroke-width="4"/><circle cx="50" cy="50" r="20" fill="url(#g)"/><circle cx="50" cy="50" r="9" fill="#000"/><circle cx="44" cy="44" r="4" fill="#fff"/></svg>
<h1>Iris</h1><p data-t="subtitle"></p></header>

<div class="card" id="form">
 <div class="sec">Wi-Fi</div>
 <div class="net" id="netbox"><div class="bars" id="netbars"><i></i><i></i><i></i><i></i></div>
  <div class="n"><b id="netname"></b><small id="netsub"></small></div><button class="chg" id="chg" type="button" data-t="change"></button></div>
 <div id="picker" class="hidden"><div class="list" id="nets"></div>
  <div class="row"><button class="ghost" id="rescan" type="button" data-t="rescan"></button><button class="ghost" id="other" type="button" data-t="other"></button></div>
  <input id="manual" class="hidden gap" data-tp="net_name" autocomplete="off"></div>
 <label for="wpass" data-t="wifi_pass"></label>
 <div class="f"><input id="wpass" type="password" autocomplete="current-password" autocapitalize="none" autocorrect="off" spellcheck="false"><button class="eye" type="button" data-f="wpass"></button></div>

 <div class="sec gap" data-t="account"></div>
 <label for="email" data-t="email"></label><input id="email" type="email" inputmode="email" autocomplete="username" autocapitalize="none" autocorrect="off" spellcheck="false">
 <label for="bpass" data-t="password"></label>
 <div class="f"><input id="bpass" type="password" autocomplete="current-password" autocapitalize="none" autocorrect="off" spellcheck="false"><button class="eye" type="button" data-f="bpass"></button></div>

 <div class="code hidden" id="codebox"><label for="code" style="margin-top:0;color:#bfe9cf" data-t="code_label"></label>
  <input id="code" inputmode="numeric" autocomplete="one-time-code" maxlength="8"></div>
 <div class="hidden" id="printers"><div class="sec gap" data-t="which_printer"></div><div class="list" id="plist"></div></div>

 <button class="main" id="go" type="button"><div class="spin"></div><span id="golbl"></span></button>
 <div class="status" id="status"></div>

 <details id="opts"><summary data-t="more"></summary>
  <label for="region" data-t="server"></label><select id="region"><option value="global" data-t="region_global"></option><option value="china" data-t="region_china"></option></select>
  <p data-t="tfa_intro"></p>
  <ol><li data-t="tfa_1"></li><li data-t="tfa_2"></li><li data-t="tfa_3"></li></ol>
  <textarea id="token" rows="3" data-tp="token_ph" autocomplete="off" spellcheck="false"></textarea>
 </details>
</div>

<div class="card done hidden" id="done"><div class="check"><svg viewBox="0 0 24 24" fill="none" stroke="#fff" stroke-width="3" stroke-linecap="round" stroke-linejoin="round"><path d="M5 12.5l4.5 4.5L19 7.5"/></svg></div>
<h2 data-t="done_title"></h2><p id="donep" data-t="done_text"></p></div>
</main><script>
const $=i=>document.getElementById(i),F=["wpass","email","bpass","region"];let ssid="",nets=[],stage="idle",poll=null,fails=0,last=null,scanning=true;
// Traduzioni dalla scheda (/i18n.js). Lingua iniziale = quella dello schermo.
const TT=typeof I18N!="undefined"?I18N:{lang:"it",t:{}};let L=TT.lang||"it";
const t=k=>{const e=TT.t[k];return e?e[L=="en"?1:0]:k};
function tr(){document.documentElement.lang=L;
 document.querySelectorAll("[data-t]").forEach(e=>e.innerHTML=t(e.dataset.t));
 document.querySelectorAll("[data-tp]").forEach(e=>e.placeholder=t(e.dataset.tp));
 document.querySelectorAll(".eye").forEach(b=>b.textContent=t($(b.dataset.f).type=="password"?"show":"hide"));
 document.querySelectorAll("#lang button").forEach(b=>b.classList.toggle("on",b.dataset.l==L));
 showNet();$("golbl").textContent=t("connect");if(last)ui(last)}
document.querySelectorAll("#lang button").forEach(b=>b.onclick=()=>{if(L==b.dataset.l)return;L=b.dataset.l;tr();api("/api/lang",{lang:L}).catch(()=>{})});
async function api(u,b){const c=new AbortController(),tm=setTimeout(()=>c.abort(),6000);
 try{const r=await fetch(u,{signal:c.signal,cache:"no-store",...(b?{method:"POST",headers:{"Content-Type":"application/json"},body:JSON.stringify(b)}:{})});return await r.json()}finally{clearTimeout(tm)}}
const esc=s=>String(s).replace(/[&<>"]/g,c=>({"&":"&amp;","<":"&lt;",">":"&gt;",'"':"&quot;"}[c]));
const lvl=r=>r>-55?4:r>-67?3:r>-78?2:1,bars=r=>'<div class="bars">'+[1,2,3,4].map(i=>`<i class="${i<=lvl(r)?"on":""}"></i>`).join("")+"</div>";
const TRIM=["email","bpass"];   // spazi all'inizio/fine tolti (la password Wi-Fi resta com'è)
function data(){const d={ssid};F.forEach(k=>d[k]=TRIM.includes(k)?$(k).value.trim():$(k).value);return d}
// Salva subito nel browser (localStorage) e, con un attimo di ritardo, anche sulla scheda
function store(){try{localStorage.setItem("iris",JSON.stringify(data()))}catch(e){}}
let st;function save(){store();clearTimeout(st);st=setTimeout(()=>api("/api/draft",data()).catch(()=>{}),400)}
addEventListener("pagehide",store);document.addEventListener("visibilitychange",()=>{if(document.hidden)store()});
TRIM.forEach(k=>$(k).addEventListener("blur",()=>{$(k).value=$(k).value.trim();save()}));
function showNet(){const n=nets.find(x=>x.ssid==ssid);$("netname").textContent=ssid||(scanning?t("searching"):t("no_network"));
 $("netsub").textContent=n?t(n.lock?"secured":"open_net")+" · "+t("signal")+" "+t("sig_"+lvl(n.rssi)):ssid?t("manual_net"):"";
 [...$("netbars").children].forEach((b,i)=>b.className=n&&i<lvl(n.rssi)?"on":"");
 $("nets").innerHTML=nets.map(n=>`<div class="it${n.ssid==ssid?" sel":""}" data-s="${esc(n.ssid)}">${bars(n.rssi)}<span>${esc(n.ssid)}</span><small>${n.lock?"🔒":""}</small></div>`).join("")||'<div class="it"><span>'+t("no_networks")+'</span></div>';
 document.querySelectorAll("#nets .it[data-s]").forEach(e=>e.onclick=()=>{ssid=e.dataset.s;$("picker").classList.add("hidden");showNet();save();$("wpass").focus()})}
async function loadNets(rescan){scanning=true;try{let r=await api("/api/networks"+(rescan?"?rescan=1":""));
 while(r.scanning){await new Promise(z=>setTimeout(z,1200));r=await api("/api/networks")}nets=r.list;if(!ssid&&nets.length)ssid=nets[0].ssid}catch(e){}scanning=false;showNet()}
$("chg").onclick=()=>$("picker").classList.toggle("hidden");
$("rescan").onclick=()=>{$("netname").textContent=t("searching");loadNets(true)};
$("other").onclick=()=>{$("manual").classList.remove("hidden");$("manual").focus()};
$("manual").oninput=e=>{ssid=e.target.value.trim();showNet();save()};
document.querySelectorAll(".eye").forEach(b=>b.onclick=()=>{const i=$(b.dataset.f);i.type=i.type=="password"?"text":"password";b.textContent=t(i.type=="password"?"show":"hide")});
F.forEach(k=>$(k).addEventListener("input",save));
function ui(s){last=s;stage=s.stage;const busy=["wifi","login","code_check","printers"].includes(stage);
 $("go").classList.toggle("busy",busy);$("go").disabled=busy;
 $("status").textContent=s.msg||"";$("status").className="status"+(stage=="error"?" err":"");
 $("codebox").classList.toggle("hidden",!(stage=="code"||stage=="code_check"));
 $("golbl").textContent=t(stage=="code"||stage=="code_check"?"confirm_code":stage=="error"?"retry":busy?"connecting":"connect");
 if(stage=="code"&&document.activeElement!=$("code"))$("code").focus();
 $("printers").classList.toggle("hidden",stage!="choose");
 if(stage=="choose")$("plist").innerHTML=s.printers.map(p=>`<div class="it" data-s="${esc(p.dev_id)}"><span>${esc(p.name)}</span><small>${esc(p.dev_product_name||"")} ${p.online?"· online":""}</small></div>`).join(""),
  document.querySelectorAll("#plist .it").forEach(e=>e.onclick=()=>api("/api/choose",{serial:e.dataset.s}).then(watch));
 if(s.token_hint)$("opts").open=true;
 if(stage=="done"){$("form").classList.add("hidden");$("done").classList.remove("hidden");if(s.printer)$("donep").textContent=t("done_printer").replace("{p}",s.printer)}
 if(!busy&&stage!="code"&&stage!="choose"){clearInterval(poll);poll=null}}
function watch(){if(poll)return;poll=setInterval(async()=>{try{ui(await api("/api/status"));fails=0}
 catch(e){if(++fails>2)$("status").textContent=t("reconnecting")}},1000)}
$("go").onclick=async()=>{const d=data();$("status").className="status";
 try{if(stage=="code"){const r=await api("/api/code",{code:$("code").value});if(!r.ok){$("status").textContent=r.error;$("status").className="status err";return}}
 else{d.token=$("token").value.trim();const r=await api("/api/connect",d);if(!r.ok){$("status").textContent=r.error;$("status").className="status err";return}}
 $("go").classList.add("busy");watch()}catch(e){$("status").textContent=t("unreachable");$("status").className="status err"}};
tr();
(async()=>{let d={};try{d=await api("/api/draft")}catch(e){}let l={};try{l=JSON.parse(localStorage.getItem("iris")||"{}")}catch(e){}
 // Il browser ha la precedenza (è quello che hai scritto tu); la scheda serve se il browser ha perso i dati
 ssid=l.ssid||d.ssid||"";F.forEach(k=>$(k).value=l[k]||d[k]||$(k).value);showNet();loadNets(false);
 try{const s=await api("/api/status");if(s.stage!="idle"){ui(s);watch()}}catch(e){}})();
</script></body></html>)HTML";
