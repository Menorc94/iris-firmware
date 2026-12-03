#pragma once
// Pagina web del portale di configurazione (servita da portal.cpp su http://192.168.4.1)
static const char PORTAL_HTML[] PROGMEM = R"HTML(<!doctype html>
<html lang="it"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="theme-color" content="#0b0e11">
<title>Iris</title>
<style>
:root{--bg:#0b0e11;--card:#14191f;--field:#0f1317;--line:#252d36;--txt:#eef1f4;--dim:#8a939c;--acc:#00ae42;--acc2:#3dff8a;--err:#ff6b6f;--r:14px}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
html,body{margin:0;background:radial-gradient(120% 60% at 50% -10%,#0f2a1c 0%,var(--bg) 60%) fixed;color:var(--txt);
 font:16px/1.45 -apple-system,BlinkMacSystemFont,"Segoe UI",Roboto,sans-serif;min-height:100%}
main{max-width:440px;margin:0 auto;padding:28px 18px calc(28px + env(safe-area-inset-bottom))}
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
</style></head><body><main>
<header>
<svg class="logo" viewBox="0 0 100 100"><defs><radialGradient id="g" cx=".45" cy=".4"><stop offset="0" stop-color="#3dff8a"/><stop offset="1" stop-color="#00602a"/></radialGradient></defs>
<path d="M6 50Q50 6 94 50Q50 94 6 50Z" fill="#edeff2" stroke="#00ae42" stroke-width="4"/><circle cx="50" cy="50" r="20" fill="url(#g)"/><circle cx="50" cy="50" r="9" fill="#000"/><circle cx="44" cy="44" r="4" fill="#fff"/></svg>
<h1>Iris</h1><p>Collega lo schermo alla tua stampante</p></header>

<div class="card" id="form">
 <div class="sec">Wi-Fi</div>
 <div class="net" id="netbox"><div class="bars" id="netbars"><i></i><i></i><i></i><i></i></div>
  <div class="n"><b id="netname">Ricerca reti…</b><small id="netsub"></small></div><button class="chg" id="chg" type="button">Cambia</button></div>
 <div id="picker" class="hidden"><div class="list" id="nets"></div>
  <div class="row"><button class="ghost" id="rescan" type="button">Aggiorna</button><button class="ghost" id="other" type="button">Altra rete…</button></div>
  <input id="manual" class="hidden gap" placeholder="Nome della rete" autocomplete="off"></div>
 <label for="wpass">Password Wi-Fi</label>
 <div class="f"><input id="wpass" type="password" autocomplete="current-password" autocapitalize="none" autocorrect="off" spellcheck="false"><button class="eye" type="button" data-t="wpass">Mostra</button></div>

 <div class="sec gap">Account Bambu Lab</div>
 <label for="email">Email</label><input id="email" type="email" inputmode="email" autocomplete="username" autocapitalize="none" autocorrect="off" spellcheck="false">
 <label for="bpass">Password</label>
 <div class="f"><input id="bpass" type="password" autocomplete="current-password" autocapitalize="none" autocorrect="off" spellcheck="false"><button class="eye" type="button" data-t="bpass">Mostra</button></div>

 <div class="code hidden" id="codebox"><label for="code" style="margin-top:0;color:#bfe9cf">Codice ricevuto via email</label>
  <input id="code" inputmode="numeric" autocomplete="one-time-code" maxlength="8"></div>
 <div class="hidden" id="printers"><div class="sec gap">Quale stampante?</div><div class="list" id="plist"></div></div>

 <button class="main" id="go" type="button"><div class="spin"></div><span id="golbl">Collega</span></button>
 <div class="status" id="status"></div>

 <details id="opts"><summary>Altre opzioni</summary>
  <label for="region">Server Bambu Lab</label><select id="region"><option value="global">Globale (Europa, America…)</option><option value="china">Cina</option></select>
  <p><b>Usi un'app di autenticazione?</b> Iris non può completare quella verifica: copia il token da un computer.</p>
  <ol><li>Apri <b>bambulab.com</b> sul computer e accedi.</li><li>Premi <b>F12</b> → <b>Application</b> (Firefox: <b>Archiviazione</b>) → <b>Cookie</b> → <b>https://bambulab.com</b>.</li>
  <li>Copia il valore della riga <b>token</b> e incollalo qui. Dura circa 3 mesi.</li></ol>
  <textarea id="token" rows="3" placeholder="Token (facoltativo)" autocomplete="off" spellcheck="false"></textarea>
 </details>
</div>

<div class="card done hidden" id="done"><div class="check"><svg viewBox="0 0 24 24" fill="none" stroke="#fff" stroke-width="3" stroke-linecap="round" stroke-linejoin="round"><path d="M5 12.5l4.5 4.5L19 7.5"/></svg></div>
<h2>Collegato!</h2><p id="donep">Lo schermo sta mostrando l'orologio. Puoi chiudere questa pagina.</p></div>
</main><script>
const $=i=>document.getElementById(i),F=["wpass","email","bpass","region"];let ssid="",nets=[],stage="idle",poll=null,fails=0;
async function api(u,b){const c=new AbortController(),t=setTimeout(()=>c.abort(),6000);
 try{const r=await fetch(u,{signal:c.signal,cache:"no-store",...(b?{method:"POST",headers:{"Content-Type":"application/json"},body:JSON.stringify(b)}:{})});return await r.json()}finally{clearTimeout(t)}}
const esc=s=>String(s).replace(/[&<>"]/g,c=>({"&":"&amp;","<":"&lt;",">":"&gt;",'"':"&quot;"}[c]));
const lvl=r=>r>-55?4:r>-67?3:r>-78?2:1,bars=r=>'<div class="bars">'+[1,2,3,4].map(i=>`<i class="${i<=lvl(r)?"on":""}"></i>`).join("")+"</div>";
const TRIM=["email","bpass"];   // spazi all'inizio/fine tolti (la password Wi-Fi resta com'è)
function data(){const d={ssid};F.forEach(k=>d[k]=TRIM.includes(k)?$(k).value.trim():$(k).value);return d}
// Salva subito nel browser (localStorage) e, con un attimo di ritardo, anche sulla scheda
function store(){try{localStorage.setItem("iris",JSON.stringify(data()))}catch(e){}}
let st;function save(){store();clearTimeout(st);st=setTimeout(()=>api("/api/draft",data()).catch(()=>{}),400)}
addEventListener("pagehide",store);document.addEventListener("visibilitychange",()=>{if(document.hidden)store()});
TRIM.forEach(k=>$(k).addEventListener("blur",()=>{$(k).value=$(k).value.trim();save()}));
function showNet(){const n=nets.find(x=>x.ssid==ssid);$("netname").textContent=ssid||"Nessuna rete";
 $("netsub").textContent=n?(n.lock?"Protetta":"Aperta")+" · segnale "+["","debole","discreto","buono","ottimo"][lvl(n.rssi)]:ssid?"Rete inserita a mano":"";
 [...$("netbars").children].forEach((b,i)=>b.className=n&&i<lvl(n.rssi)?"on":"");
 $("nets").innerHTML=nets.map(n=>`<div class="it${n.ssid==ssid?" sel":""}" data-s="${esc(n.ssid)}">${bars(n.rssi)}<span>${esc(n.ssid)}</span><small>${n.lock?"🔒":""}</small></div>`).join("")||'<div class="it"><span>Nessuna rete trovata</span></div>';
 document.querySelectorAll("#nets .it[data-s]").forEach(e=>e.onclick=()=>{ssid=e.dataset.s;$("picker").classList.add("hidden");showNet();save();$("wpass").focus()})}
async function loadNets(rescan){try{let r=await api("/api/networks"+(rescan?"?rescan=1":""));
 while(r.scanning){await new Promise(z=>setTimeout(z,1200));r=await api("/api/networks")}nets=r.list;if(!ssid&&nets.length)ssid=nets[0].ssid;showNet()}catch(e){}}
$("chg").onclick=()=>$("picker").classList.toggle("hidden");
$("rescan").onclick=()=>{$("netname").textContent="Ricerca reti…";loadNets(true)};
$("other").onclick=()=>{$("manual").classList.remove("hidden");$("manual").focus()};
$("manual").oninput=e=>{ssid=e.target.value.trim();showNet();save()};
document.querySelectorAll(".eye").forEach(b=>b.onclick=()=>{const i=$(b.dataset.t);i.type=i.type=="password"?"text":"password";b.textContent=i.type=="password"?"Mostra":"Nascondi"});
F.forEach(k=>$(k).addEventListener("input",save));
function ui(s){stage=s.stage;const busy=["wifi","login","code_check","printers"].includes(stage);
 $("go").classList.toggle("busy",busy);$("go").disabled=busy;
 $("status").textContent=s.msg||"";$("status").className="status"+(stage=="error"?" err":"");
 $("codebox").classList.toggle("hidden",!(stage=="code"||stage=="code_check"));
 $("golbl").textContent=stage=="code"||stage=="code_check"?"Conferma codice":stage=="error"?"Riprova":busy?"Collegamento…":"Collega";
 if(stage=="code"&&document.activeElement!=$("code"))$("code").focus();
 $("printers").classList.toggle("hidden",stage!="choose");
 if(stage=="choose")$("plist").innerHTML=s.printers.map(p=>`<div class="it" data-s="${esc(p.dev_id)}"><span>${esc(p.name)}</span><small>${esc(p.dev_product_name||"")} ${p.online?"· online":""}</small></div>`).join(""),
  document.querySelectorAll("#plist .it").forEach(e=>e.onclick=()=>api("/api/choose",{serial:e.dataset.s}).then(watch));
 if(s.token_hint)$("opts").open=true;
 if(stage=="done"){$("form").classList.add("hidden");$("done").classList.remove("hidden");if(s.printer)$("donep").textContent="Iris segue "+s.printer+". Lo schermo mostra l'orologio: puoi chiudere questa pagina."}
 if(!busy&&stage!="code"&&stage!="choose"){clearInterval(poll);poll=null}}
function watch(){if(poll)return;poll=setInterval(async()=>{try{ui(await api("/api/status"));fails=0}
 catch(e){if(++fails>2)$("status").textContent="Riconnessione all'hotspot Iris…"}},1000)}
$("go").onclick=async()=>{const d=data();$("status").className="status";
 try{if(stage=="code"){const r=await api("/api/code",{code:$("code").value});if(!r.ok){$("status").textContent=r.error;$("status").className="status err";return}}
 else{d.token=$("token").value.trim();const r=await api("/api/connect",d);if(!r.ok){$("status").textContent=r.error;$("status").className="status err";return}}
 $("go").classList.add("busy");watch()}catch(e){$("status").textContent="Non raggiungo lo schermo: verifica di essere collegato all'hotspot Iris";$("status").className="status err"}};
(async()=>{let d={};try{d=await api("/api/draft")}catch(e){}let l={};try{l=JSON.parse(localStorage.getItem("iris")||"{}")}catch(e){}
 // Il browser ha la precedenza (è quello che hai scritto tu); la scheda serve se il browser ha perso i dati
 ssid=l.ssid||d.ssid||"";F.forEach(k=>$(k).value=l[k]||d[k]||$(k).value);showNet();loadNets(false);
 try{const s=await api("/api/status");if(s.stage!="idle"){ui(s);watch()}}catch(e){}})();
</script></body></html>)HTML";
