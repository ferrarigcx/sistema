#include "DHT.h"
#include <WiFi.h>
#include <WebServer.h>

// ==================== SENSORES ====================
#define DHTPIN 15
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

#define PIN_SOLO 34
#define PIN_LDR 35

// ==================== ATUADORES ====================
#define PIN_BOMBA 23
#define PIN_LED_BOMBA 17
#define PIN_LED_ALERTA 19
#define PIN_LED1 26
#define PIN_LED2 27
#define PIN_LED3 14

// ==================== WIFI ===========================
const char* ssid = "Estufa Inteligente SE";
const char* password = "estufa123";

WebServer server(80);

bool irrigando = false;
unsigned long ultimaLeitura = 0;
const unsigned long intervaloLeitura = 2000;

// Variáveis globais para armazenar o estado atualizado para a API web
float temperaturaAtual = 0;
float umidadeArAtual = 0;
int soloRawAtual = 0;
int soloPercent = 0;
int luzRawAtual = 0;
bool bombaLigada = false;

// ==================== PAGINA WEB (MODERNA) ====================
const char PAGINA[] PROGMEM = "<!DOCTYPE html>\
<html lang=\"pt-BR\">\
<head>\
<meta charset=\"utf-8\">\
<meta name=\"viewport\" content=\"width=device-width, initial-scale=1, viewport-fit=cover\">\
<title>Smart Greenhouse</title>\
<style>\
  :root {\
    color-scheme: light;\
    --bg: #EEF3EA;\
    --card: #FFFFFF;\
    --ink: #1B2B22;\
    --muted: #6B7C70;\
    --line: #DCE5D8;\
    --green: #2F7D4F;\
    --green-soft: #DDEFE3;\
    --dark: #16342A;\
    --dark-2: #1F4A3A;\
    --water: #7FD3B0;\
    --warn: #B3402F;\
    --warn-soft: #FBE4DF;\
    --gray: #98A59C;\
  }\
  * { box-sizing: border-box; }\
  html, body { margin: 0; }\
  body {\
    background: var(--bg);\
    color: var(--ink);\
    font-family: \"Segoe UI\", system-ui, -apple-system, Roboto, sans-serif;\
    min-height: 100vh;\
    padding-left: max(16px, env(safe-area-inset-left, 0px));\
    padding-right: max(16px, env(safe-area-inset-right, 0px));\
    position: relative;\
    overflow-x: hidden;\
  }\
  .deco { position: fixed; border-radius: 50%; pointer-events: none; z-index: 0; }\
  .deco.a { width: 260px; height: 260px; background: #DCEBD6; top: -90px; right: -80px; }\
  .deco.b { width: 200px; height: 200px; background: #E4EEDD; bottom: 60px; left: -90px; }\
  .app { position: relative; z-index: 1; max-width: 460px; margin: 0 auto; padding-block: 20px 110px; display: flex; flex-direction: column; gap: 16px; }\
  header { display: flex; align-items: center; gap: 12px; }\
  .avatar { width: 44px; height: 44px; border-radius: 14px; background: var(--green); display: grid; place-items: center; flex: none; }\
  .avatar svg { width: 24px; height: 24px; }\
  .titles { min-width: 0; flex: 1; }\
  .titles h1 { margin: 0; font-size: 19px; line-height: 1.2; letter-spacing: -0.01em; }\
  .titles p { margin: 2px 0 0; font-size: 12.5px; color: var(--muted); }\
  .chip { display: inline-flex; align-items: center; gap: 6px; font-size: 12px; font-weight: 600; padding: 6px 10px; border-radius: 999px; background: var(--green-soft); color: var(--green); white-space: nowrap; }\
  .chip i { width: 8px; height: 8px; border-radius: 50%; background: var(--green); animation: pulse 2s infinite; }\
  .chip.off { background: var(--warn-soft); color: var(--warn); }\
  .chip.off i { background: var(--warn); animation: none; }\
  @keyframes pulse { 50% { opacity: .35; } }\
  .hero { position: relative; overflow: hidden; background: var(--dark); color: #fff; border-radius: 28px; padding: 22px 20px 26px; display: flex; flex-direction: column; align-items: center; gap: 10px; }\
  .hero .label { font-size: 12px; letter-spacing: .12em; text-transform: uppercase; color: #A9CDBB; align-self: flex-start; }\
  .waves { position: absolute; left: 0; right: 0; bottom: 0; height: 70px; opacity: .35; }\
  .waves svg { position: absolute; bottom: 0; width: 200%; height: 100%; animation: wave 9s linear infinite; }\
  .waves svg + svg { animation-duration: 14s; animation-direction: reverse; opacity: .6; }\
  @keyframes wave { to { transform: translateX(-50%); } }\
  .ring { position: relative; width: 190px; height: 190px; z-index: 1; }\
  .ring svg { width: 100%; height: 100%; transform: rotate(-90deg); }\
  .ring .track { stroke: var(--dark-2); }\
  .ring .bar { stroke: var(--water); stroke-linecap: round; transition: stroke-dashoffset .9s ease; }\
  .ring .center { position: absolute; inset: 0; display: grid; place-content: center; text-align: center; }\
  .ring .big { font-size: 46px; font-weight: 700; letter-spacing: -0.03em; line-height: 1; font-variant-numeric: tabular-nums; }\
  .ring .big small { font-size: 20px; font-weight: 500; margin-left: 2px; color: #A9CDBB; }\
  .ring .sub { font-size: 12px; color: #A9CDBB; margin-top: 6px; }\
  .state { position: relative; z-index: 1; font-size: 14px; font-weight: 600; padding: 6px 14px; border-radius: 999px; background: rgba(127,211,176,.16); color: var(--water); }\
  .grid { display: grid; grid-template-columns: repeat(3, minmax(0, 1fr)); gap: 10px; }\
  .mini { background: var(--card); border: 1px solid var(--line); border-radius: 20px; padding: 14px 10px; display: flex; flex-direction: column; align-items: center; gap: 6px; text-align: center; min-width: 0; }\
  .mini svg { width: 26px; height: 26px; stroke: var(--green); fill: none; stroke-width: 1.8; stroke-linecap: round; stroke-linejoin: round; }\
  .mini .v { font-size: 20px; font-weight: 700; font-variant-numeric: tabular-nums; letter-spacing: -0.02em; }\
  .mini .v small { font-size: 12px; font-weight: 500; color: var(--muted); }\
  .mini .k { font-size: 11.5px; color: var(--muted); }\
  .mini.pump.on { background: var(--green); border-color: var(--green); }\
  .mini.pump.on svg { stroke: #fff; }\
  .mini.pump.on .v, .mini.pump.on .k { color: #fff; }\
  .grid2 { display: grid; grid-template-columns: minmax(0, 1fr); gap: 10px; }\
  .info { background: var(--card); border: 1px solid var(--line); border-radius: 20px; padding: 14px; display: flex; align-items: center; gap: 12px; min-width: 0; }\
  .info .ic { width: 42px; height: 42px; border-radius: 14px; background: var(--green-soft); display: grid; place-items: center; flex: none; }\
  .info .ic svg { width: 22px; height: 22px; stroke: var(--green); fill: none; stroke-width: 1.8; stroke-linecap: round; stroke-linejoin: round; }\
  .info .txt { min-width: 0; }\
  .info .v { font-size: 20px; font-weight: 700; font-variant-numeric: tabular-nums; letter-spacing: -0.02em; line-height: 1.15; }\
  .info .v small { font-size: 12px; font-weight: 500; color: var(--muted); }\
  .info .k { font-size: 11.5px; color: var(--muted); margin-top: 2px; }\
  .leds { display: flex; gap: 8px; margin-left: auto; }\
  .leds i { width: 14px; height: 14px; border-radius: 50%; background: var(--line); transition: background .4s, box-shadow .4s; }\
  .leds i.on { background: #F2B63A; box-shadow: 0 0 0 4px rgba(242,182,58,.25); }\
  .error { background: var(--warn-soft); color: var(--warn); border-radius: 16px; padding: 12px 14px; font-size: 13px; line-height: 1.4; }\
  .updated { text-align: center; font-size: 12px; color: var(--muted); }\
  nav { position: fixed; left: 0; right: 0; bottom: 0; z-index: 5; display: flex; justify-content: center; padding: 10px 16px calc(12px + env(safe-area-inset-bottom, 0px)); background: linear-gradient(to top, var(--bg) 60%, rgba(238,243,234,0)); }\
  nav .tab { display: flex; flex-direction: column; align-items: center; gap: 3px; background: var(--card); border: 1px solid var(--line); border-radius: 20px; padding: 10px 28px; font-size: 12px; font-weight: 600; color: var(--green); box-shadow: 0 6px 20px rgba(22,52,42,.08); }\
  nav .tab svg { width: 22px; height: 22px; stroke: var(--green); fill: none; stroke-width: 1.9; stroke-linecap: round; stroke-linejoin: round; }\
</style>\
</head>\
<body>\
<div class=\"deco a\"></div><div class=\"deco b\"></div>\
<div class=\"app\">\
  <header>\
    <div class=\"avatar\">\
      <svg viewBox=\"0 0 24 24\" fill=\"none\" stroke=\"#fff\" stroke-width=\"2\" stroke-linecap=\"round\" stroke-linejoin=\"round\"><path d=\"M12 21v-9\"/><path d=\"M12 12c0-4 3-6 7-6 0 4-3 6-7 6z\"/><path d=\"M12 14c0-3-2.5-5-6-5 0 3.2 2.5 5 6 5z\"/></svg>\
    </div>\
    <div class=\"titles\">\
      <h1>Smart Greenhouse</h1>\
      <p>Minha estufa</p>\
    </div>\
    <span class=\"chip\" id=\"chip\"><i></i><span id=\"chipTxt\">Conectando…</span></span>\
  </header>\
  <section class=\"hero\">\
    <div class=\"label\">Umidade do solo</div>\
    <div class=\"waves\" aria-hidden=\"true\">\
      <svg viewBox=\"0 0 400 70\" preserveAspectRatio=\"none\"><path d=\"M0 35 Q50 10 100 35 T200 35 T300 35 T400 35 V70 H0Z\" fill=\"#7FD3B0\"/></svg>\
      <svg viewBox=\"0 0 400 70\" preserveAspectRatio=\"none\"><path d=\"M0 40 Q50 18 100 40 T200 40 T300 40 T400 40 V70 H0Z\" fill=\"#4FA987\"/></svg>\
    </div>\
    <div class=\"ring\">\
      <svg viewBox=\"0 0 190 190\">\
        <circle class=\"track\" cx=\"95\" cy=\"95\" r=\"77\" fill=\"none\" stroke-width=\"15\"/>\
        <circle class=\"bar\" id=\"bar\" cx=\"95\" cy=\"95\" r=\"77\" fill=\"none\" stroke-width=\"15\" stroke-dasharray=\"483.8\" stroke-dashoffset=\"483.8\"/>\
      </svg>\
      <div class=\"center\">\
        <div class=\"big\"><span id=\"solo\">--</span><small>%</small></div>\
        <div class=\"sub\" id=\"soloSub\">do solo</div>\
      </div>\
    </div>\
    <div class=\"state\" id=\"state\">Aguardando dados</div>\
  </section>\
  <section class=\"grid\">\
    <div class=\"mini\">\
      <svg viewBox=\"0 0 24 24\"><path d=\"M14 14.8V5a2 2 0 1 0-4 0v9.8a4 4 0 1 0 4 0z\"/></svg>\
      <div class=\"v\"><span id=\"temp\">--</span><small>°C</small></div>\
      <div class=\"k\">Ar</div>\
    </div>\
    <div class=\"mini\">\
      <svg viewBox=\"0 0 24 24\"><path d=\"M12 3s6 6.2 6 10.5A6 6 0 0 1 6 13.5C6 9.2 12 3 12 3z\"/></svg>\
      <div class=\"v\"><span id=\"umar\">--</span><small>%</small></div>\
      <div class=\"k\">Umid. ar</div>\
    </div>\
    <div class=\"mini pump\" id=\"pump\">\
      <svg viewBox=\"0 0 24 24\"><path d=\"M13 2 4 14h7l-1 8 9-12h-7z\"/></svg>\
      <div class=\"v\" id=\"pumpV\">--</div>\
      <div class=\"k\">Bomba</div>\
    </div>\
  </section>\
  <section class=\"grid2\">\
    <div class=\"info\">\
      <div class=\"ic\"><svg viewBox=\"0 0 24 24\"><circle cx=\"12\" cy=\"12\" r=\"4\"/><path d=\"M12 2v2M12 20v2M4.9 4.9l1.4 1.4M17.7 17.7l1.4 1.4M2 12h2M20 12h2M4.9 19.1l1.4-1.4M17.7 6.3l1.4-1.4\"/></svg></div>\
      <div class=\"txt\">\
        <div class=\"v\"><span id=\"luz\">--</span><small>%</small></div>\
        <div class=\"k\">Luz · <span id=\"ledsTxt\">--</span></div>\
      </div>\
      <div class=\"leds\" id=\"leds\"><i></i><i></i><i></i></div>\
    </div>\
  </section>\
  <div class=\"error\" id=\"err\" hidden></div>\
  <div class=\"updated\" id=\"upd\">&nbsp;</div>\
</div>\
<script>\
  const INTERVALO = 3000;\
  const TIMEOUT = 2500;\
  const CIRC = 483.8;\
  const $ = (id) => document.getElementById(id);\
  let falhas = 0;\
  function rotulo(p) {\
    if (p < 40) return 'Solo seco';\
    if (p <= 70) return 'Solo ideal';\
    return 'Solo úmido';\
  }\
  function buscar() {\
    const ctl = new AbortController();\
    const t = setTimeout(() => ctl.abort(), TIMEOUT);\
    return fetch('/api/status', { signal: ctl.signal, cache: 'no-store' })\
      .then((r) => { if (!r.ok) throw new Error('HTTP ' + r.status); return r.json(); })\
      .finally(() => clearTimeout(t));\
  }\
  function mostrar(d) {\
    const solo = Math.max(0, Math.min(100, Number(d.soilMoisture) || 0));\
    $('solo').textContent = Math.round(solo);\
    $('bar').style.strokeDashoffset = CIRC * (1 - solo / 100);\
    $('state').textContent = rotulo(solo);\
    $('temp').textContent = (Number(d.temperature) || 0).toFixed(1);\
    $('umar').textContent = Math.round(Number(d.airHumidity) || 0);\
    const on = !!d.pumpOn;\
    $('pump').classList.toggle('on', on);\
    $('pumpV').textContent = on ? 'Ligada' : 'Desligada';\
    $('pumpV').style.fontSize = '14px';\
    $('chip').classList.remove('off');\
    $('soloSub').textContent = d.soilRaw !== undefined ? 'leitura ' + d.soilRaw : 'do solo';\
    const luz = Number(d.light) || 0;\
    const leds = luz < 410 ? 0 : luz <= 1365 ? 1 : luz <= 2730 ? 2 : 3;\
    $('luz').textContent = Math.round(luz / 4095 * 100);\
    $('ledsTxt').textContent = leds + (leds === 1 ? ' LED' : ' LEDs');\
    document.querySelectorAll('#leds i').forEach((el, i) => el.classList.toggle('on', i < leds));\
    $('chipTxt').textContent = 'Conectado';\
    $('err').hidden = true;\
    $('upd').textContent = 'Atualizado às ' + new Date().toLocaleTimeString('pt-BR');\
    falhas = 0;\
  }\
  function erro() {\
    falhas++;\
    $('chip').classList.add('off');\
    $('chipTxt').textContent = 'Sem conexão';\
    $('err').hidden = false;\
    $('err').textContent = 'Não consegui falar com a estufa. Confira se o celular está na rede Wi-Fi da estufa e tente de novo.';\
    if (falhas >= 2) {\
      ['solo', 'temp', 'umar'].forEach((i) => ($(i).textContent = '--'));\
      $('bar').style.strokeDashoffset = CIRC;\
      $('state').textContent = 'Aguardando dados';\
      $('pumpV').textContent = '--';\
      $('pump').classList.remove('on');\
      $('soloSub').textContent = 'do solo';\
      $('luz').textContent = '--';\
      $('ledsTxt').textContent = '--';\
      document.querySelectorAll('#leds i').forEach((el) => el.classList.remove('on'));\
    }\
  }\
  function ciclo() { buscar().then(mostrar).catch(erro); }\
  ciclo();\
  setInterval(ciclo, INTERVALO);\
</script>\
</body>\
</html>";

void paginaDashboard() {
  server.send(200, "text/html; charset=utf-8", PAGINA);
}

void paginaStatus() {
  String json = "{";
  json += "\"soilMoisture\":" + String(soloPercent) + ",";
  json += "\"soilRaw\":" + String(soloRawAtual) + ",";
  json += "\"temperature\":" + String(temperaturaAtual, 1) + ",";
  json += "\"airHumidity\":" + String(umidadeArAtual, 0) + ",";
  json += "\"pumpOn\":" + String(bombaLigada ? "true" : "false") + ",";
  json += "\"light\":" + String(luzRawAtual);
  json += "}";
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", json);
}

void setup() {
  Serial.begin(115200);
  dht.begin();

  pinMode(PIN_LDR, INPUT);

  digitalWrite(PIN_BOMBA, HIGH);
  pinMode(PIN_BOMBA, OUTPUT_OPEN_DRAIN);

  pinMode(PIN_LED_BOMBA, OUTPUT);
  pinMode(PIN_LED_ALERTA, OUTPUT);
  pinMode(PIN_LED1, OUTPUT);
  pinMode(PIN_LED2, OUTPUT);
  pinMode(PIN_LED3, OUTPUT);

  digitalWrite(PIN_BOMBA, HIGH);
  digitalWrite(PIN_LED_BOMBA, LOW);
  digitalWrite(PIN_LED_ALERTA, LOW);
  digitalWrite(PIN_LED1, LOW);
  digitalWrite(PIN_LED2, LOW);
  digitalWrite(PIN_LED3, LOW);

  WiFi.mode(WIFI_AP);
  WiFi.softAP(ssid, password);

  Serial.print("Rede Wi-Fi: ");
  Serial.println(ssid);

  Serial.print("IP do ESP32: ");
  Serial.println(WiFi.softAPIP());

  server.on("/", paginaDashboard);
  server.on("/api/status", paginaStatus);
  server.begin();

  Serial.println("Dashboard web iniciado!");
}

void esperar(unsigned long ms) {
  unsigned long inicio = millis();
  while (millis() - inicio < ms) {
    server.handleClient();
    delay(5);
  }
}

void piscarAlertaVerde() {
  Serial.println(F("Preparando para ligar a bomba..."));

  for (int i = 0; i < 5; i++) {
    digitalWrite(PIN_LED_ALERTA, HIGH);
    esperar(500);
    digitalWrite(PIN_LED_ALERTA, LOW);
    esperar(500);
  }
}

void loop() {
  server.handleClient();

  if (millis() - ultimaLeitura < intervaloLeitura) {
    return;
  }

  ultimaLeitura = millis();

  float temp = dht.readTemperature();
  float humidadeAr = dht.readHumidity();
  int umiSolo = analogRead(PIN_SOLO);
  int nivelLuz = analogRead(PIN_LDR);

  if (!isnan(temp)) temperaturaAtual = temp;
  if (!isnan(humidadeAr)) umidadeArAtual = humidadeAr;
  soloRawAtual = umiSolo;
  luzRawAtual = nivelLuz;
  soloPercent = map(umiSolo, 4095, 0, 0, 100);
  soloPercent = constrain(soloPercent, 0, 100);

  Serial.print("SOLO: ");
  Serial.print(umiSolo);
  Serial.print(" | LUZ: ");
  Serial.println(nivelLuz);

  if (umiSolo > 2500) {
    Serial.print(F("Umidade do solo baixa ("));
    Serial.print(umiSolo);
    Serial.println(F("). Solo seco!"));

    if (!irrigando) {
      piscarAlertaVerde();
      irrigando = true;
    }

    digitalWrite(PIN_BOMBA, LOW);
    digitalWrite(PIN_LED_BOMBA, HIGH);
    bombaLigada = true;

    Serial.println(F("Status da bomba: LIGADA"));

  } else {
    digitalWrite(PIN_BOMBA, HIGH);
    digitalWrite(PIN_LED_BOMBA, LOW);
    digitalWrite(PIN_LED_ALERTA, LOW);
    irrigando = false;
    bombaLigada = false;

    Serial.print(F("Umidade do solo OK ("));
    Serial.print(umiSolo);
    Serial.println(F(")."));

    Serial.println(F("Status da bomba: DESLIGADA"));
  }

  if (nivelLuz < 410) {
    digitalWrite(PIN_LED1, LOW);
    digitalWrite(PIN_LED2, LOW);
    digitalWrite(PIN_LED3, LOW);
  } else if (nivelLuz <= 1365) {
    digitalWrite(PIN_LED1, HIGH);
    digitalWrite(PIN_LED2, LOW);
    digitalWrite(PIN_LED3, LOW);
  } else if (nivelLuz <= 2730) {
    digitalWrite(PIN_LED1, HIGH);
    digitalWrite(PIN_LED2, HIGH);
    digitalWrite(PIN_LED3, LOW);
  } else {
    digitalWrite(PIN_LED1, HIGH);
    digitalWrite(PIN_LED2, HIGH);
    digitalWrite(PIN_LED3, HIGH);
  }
}
