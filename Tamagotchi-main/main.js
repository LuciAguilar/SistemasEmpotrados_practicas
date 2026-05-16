// ---- WebSocket (pon tu IP real!) ----
const ws = new WebSocket('ws://192.168.100.31:81/'); // CAMBIA POR LA IP DE TU ESP32

ws.onmessage = (event) => {
  let data = JSON.parse(event.data);
  document.getElementById('caraLCD').innerText = data.cara || "(-_-)";
  document.getElementById('hunger-val').innerText = data.hambre + "/100";
  document.getElementById('energy-val').innerText = data.energia + "/100";
  document.getElementById('happy-val').innerText = data.felicidad + "/100";

  // Corregido: el ESP32 manda "true"/"false" como STRING dentro del JSON,
  // asi que comparamos contra el string. Tambien aceptamos booleano por si acaso.
  const dormido = (data.dormido === "true" || data.dormido === true);
  document.getElementById('sleepBtn').innerText = dormido ? "DESPERTAR" : "DORMIR";

  document.getElementById('bubble-msg').innerText = data.mensaje || "¡Cuídame!";
};

ws.onopen  = () => { console.log('Dashboard conectado!'); };
ws.onerror = (e) => { console.error('WS error:', e); };
ws.onclose = () => { console.log('WebSocket cerrado'); };

function toggleSleep() {
  ws.send('sleep');
}