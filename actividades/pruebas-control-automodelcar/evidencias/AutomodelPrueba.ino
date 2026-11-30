// Teleoperacion del prototipo de 4 motores por WiFi (ESP32)
// La ESP32 crea su propia red y sirve la pagina de control.
//   Red:    AMC-Prototipo    Clave: amc12345
//   Pagina: http://192.168.4.1
// Seguridad: si pasan 400 ms sin recibir ordenes, los motores se detienen.

#include <WiFi.h>
#include <WebServer.h>

const bool USAR_PWM = true;   // si algo no se mueve, prueba con false (velocidad maxima)
const char* SSID_AP  = "AMC-Prototipo";
const char* CLAVE_AP = "amc12345";

struct Canal { int en, in1, in2, ch; bool inv; };

// inv = true invierte el sentido de giro de ese motor (por cables o montaje en espejo).
// Regla: en "adelante", todas las ruedas deben girar hacia adelante.
//             EN  IN1 IN2 canal  inv
Canal DI = {25, 26, 27, 0, false};   // delantero izquierdo
Canal DD = {18, 32, 33, 1, true};    // delantero derecho
Canal TI = {13, 14, 16, 2, false};   // trasero izquierdo
Canal TD = {17, 19,  5, 3, true};    // trasero derecho

WebServer server(80);
unsigned long ultimaOrden = 0;
bool parado = true;

const char PAGINA[] PROGMEM = R"rawliteral(
<!doctype html>
<html lang="es">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1, user-scalable=no">
<title>Control AMC</title>
<style>
:root{--bg:#e8ecef;--panel:#fff;--ink:#17212b;--sub:#5b6773;--acc:#1e5bd8;--stop:#c62828;--ok:#2e8b57}
@media (prefers-color-scheme:dark){:root{--bg:#141a21;--panel:#1e2630;--ink:#eef2f6;--sub:#9aa7b4;--acc:#5b8def;--stop:#ef5350;--ok:#4cc38a}}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
html,body{height:100%;margin:0}
body{background:var(--bg);color:var(--ink);font-family:system-ui,-apple-system,"Segoe UI",Roboto,sans-serif;
 display:flex;flex-direction:column;align-items:center;justify-content:center;gap:20px;padding:16px;
 user-select:none;-webkit-user-select:none;touch-action:none}
header{display:flex;align-items:center;gap:10px;font-size:1.05rem;font-weight:600}
#pt{width:12px;height:12px;border-radius:50%;background:var(--stop)}
#pt.ok{background:var(--ok)}
.pad{display:grid;grid-template-columns:repeat(3,minmax(84px,1fr));grid-template-rows:repeat(3,minmax(84px,1fr));
 gap:10px;width:min(92vw,360px);aspect-ratio:1}
button{font:inherit;font-size:1rem;font-weight:600;color:var(--ink);background:var(--panel);
 border:2px solid var(--ink);border-radius:18px;touch-action:none;cursor:pointer}
button.on{background:var(--acc);border-color:var(--acc);color:#fff}
#bf{grid-area:1/2}#bl{grid-area:2/1}#bs{grid-area:2/2;border-color:var(--stop);color:var(--stop);border-radius:50%}
#br{grid-area:2/3}#bb{grid-area:3/2}
button:focus-visible{outline:3px solid var(--acc);outline-offset:3px}
.vel{width:min(92vw,360px);display:flex;flex-direction:column;gap:6px}
.vel label{display:flex;justify-content:space-between;color:var(--sub)}
input[type=range]{width:100%;accent-color:var(--acc);touch-action:pan-x}
small{color:var(--sub);text-align:center}
</style>
</head>
<body>
<header><span id="pt"></span><span id="est">Sin conexión</span></header>
<div class="pad">
 <button id="bf" data-k="f">Adelante</button>
 <button id="bl" data-k="l">Izquierda</button>
 <button id="bs">Alto</button>
 <button id="br" data-k="r">Derecha</button>
 <button id="bb" data-k="b">Atrás</button>
</div>
<div class="vel">
 <label for="v"><span>Velocidad</span><span id="vv">180</span></label>
 <input id="v" type="range" min="100" max="255" step="5" value="180">
</div>
<small>Mantén pulsado para mover. Teclado: W A S D o flechas, espacio para parar.</small>
<script>
const $=id=>document.getElementById(id);
const st={f:0,b:0,l:0,r:0};
const mapa={w:'f',arrowup:'f',s:'b',arrowdown:'b',a:'l',arrowleft:'l',d:'r',arrowright:'r'};
let vel=180;
function pinta(){for(const k in st)$('b'+k).classList.toggle('on',!!st[k])}
function set(k,v){st[k]=v;pinta()}
function paro(){for(const k in st)st[k]=0;pinta()}
function calc(){
 const f=st.f-st.b,t=st.r-st.l;
 if(!f&&!t)return[0,0];
 if(!f)return[t,-t];
 return[f*(t<0?0.4:1),f*(t>0?0.4:1)];
}
async function envia(){
 const[l,r]=calc();let ok=false;
 try{const res=await fetch('/m?l='+Math.round(l*vel)+'&r='+Math.round(r*vel));ok=res.ok}catch(e){}
 $('est').textContent=ok?'Conectado':'Sin conexión';
 $('pt').className=ok?'ok':'';
}
document.querySelectorAll('[data-k]').forEach(b=>{
 const k=b.dataset.k;
 b.addEventListener('pointerdown',e=>{e.preventDefault();b.setPointerCapture(e.pointerId);set(k,1)});
 ['pointerup','pointercancel'].forEach(ev=>b.addEventListener(ev,()=>set(k,0)));
});
$('bs').addEventListener('click',paro);
$('v').addEventListener('input',e=>{vel=+e.target.value;$('vv').textContent=vel});
addEventListener('keydown',e=>{
 const k=mapa[e.key.toLowerCase()];
 if(k){if(!e.repeat)set(k,1);e.preventDefault()}
 else if(e.key===' '){paro();e.preventDefault()}
});
addEventListener('keyup',e=>{const k=mapa[e.key.toLowerCase()];if(k)set(k,0)});
addEventListener('blur',paro);
document.addEventListener('contextmenu',e=>e.preventDefault());
setInterval(envia,100);
</script>
</body>
</html>
)rawliteral";

void pwmInit(int pin, int canal) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(pin, 1000, 8);
#else
  ledcSetup(canal, 1000, 8);
  ledcAttachPin(pin, canal);
#endif
}

void pwmWrite(int pin, int canal, int valor) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(pin, valor);
#else
  ledcWrite(canal, valor);
#endif
}

void iniciar(Canal &c) {
  pinMode(c.in1, OUTPUT);
  pinMode(c.in2, OUTPUT);
  if (USAR_PWM) pwmInit(c.en, c.ch); else pinMode(c.en, OUTPUT);
}

// v: -255 a 255 (negativo = hacia atras)
void mover(Canal &c, int v) {
  if (c.inv) v = -v;
  digitalWrite(c.in1, v > 0);
  digitalWrite(c.in2, v < 0);
  if (USAR_PWM) pwmWrite(c.en, c.ch, abs(v));
  else          digitalWrite(c.en, v != 0);
}

void lados(int izq, int der) {
  mover(DI, izq); mover(TI, izq);
  mover(DD, der); mover(TD, der);
}

void paginaPrincipal() { server.send(200, "text/html", PAGINA); }

void ordenMover() {
  int l = constrain(server.arg("l").toInt(), -255, 255);
  int r = constrain(server.arg("r").toInt(), -255, 255);
  lados(l, r);
  ultimaOrden = millis();
  parado = (l == 0 && r == 0);
  server.send(200, "text/plain", "ok");
}

void setup() {
  Serial.begin(115200);
  iniciar(DI); iniciar(DD); iniciar(TI); iniciar(TD);
  lados(0, 0);

  WiFi.mode(WIFI_AP);
  WiFi.softAP(SSID_AP, CLAVE_AP);
  Serial.print("Red: "); Serial.println(SSID_AP);
  Serial.print("Abre: http://"); Serial.println(WiFi.softAPIP());

  server.on("/", paginaPrincipal);
  server.on("/m", ordenMover);
  server.begin();
}

void loop() {
  server.handleClient();
  if (!parado && millis() - ultimaOrden > 400) {   // sin ordenes: alto
    lados(0, 0);
    parado = true;
  }
}
