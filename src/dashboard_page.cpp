#include "dashboard_page.h"

const char PAGE[] PROGMEM = R"HTML(
<!doctype html>
<html>
<head>
  <meta name="viewport" content="width=device-width,initial-scale=1">
  <title>Incubator Monitor</title>
  <style>
    * { box-sizing: border-box; }
    body {
      margin: 0; padding: 20px; background: #101827; color: #eef3ff;
      font-family: Arial, sans-serif;
    }
    main { max-width: 620px; margin: auto; }
    h1 { font-size: 24px; }
    .card {
      background: #1c293c; border: 1px solid #30415a; border-radius: 14px;
      padding: 18px; margin: 16px 0;
    }
    .values { display: grid; grid-template-columns: 1fr 1fr; gap: 12px; }
    .value { background: #26374e; border-radius: 10px; padding: 16px; }
    .number { display: block; color: #6ee7c1; font-size: 27px; margin-top: 8px; }
    .relay {
      display: flex; justify-content: space-between; align-items: center;
      background: #26374e; padding: 12px; border-radius: 10px; margin: 10px 0;
    }
    button {
      border: 0; border-radius: 8px; padding: 10px 16px;
      background: #34465e; color: white; font-size: 15px;
    }
    button.on { background: #13856e; }
    #status { color: #aab8cc; }
  </style>
</head>
<body>
<main>
  <h1>Smart Incubator</h1>

  <section class="card">
    <h2>Live readings</h2>
    <div class="values">
      <div class="value">Temperature
        <span class="number"><span id="temp">--</span> °C</span>
      </div>
      <div class="value">Pressure
        <span class="number"><span id="pressure">--</span> hPa</span>
      </div>
    </div>
    <p id="status">Waiting for Blue Pill data…</p>
  </section>

  <section class="card">
    <h2>Humidity probe — estimated humidity</h2>
    <div class="value">Estimated humidity
      <span class="number"><span id="humidityPercent">--</span> %</span>
    </div>
    <div class="values">
      <div class="value">PA0 ADC count
        <span class="number" id="humidityRaw">--</span>
      </div>
      <div class="value">PA0 voltage (approx.)
        <span class="number"><span id="humidityVoltage">--</span> V</span>
      </div>
    </div>
    <p id="humidityStatus">Waiting for ADC readings…</p>
    <p>Estimate = ADC / 4095 × 100; not calibrated relative humidity. Voltage assumes a 3.3 V ADC reference and is measured at PA0, after any divider.</p>
  </section>
  <section class="card">
    <h2>Autonomous control</h2>
    <p>Target band: 37.2–37.8 °C. Heating turns ON at 37.2 °C or below and OFF at 37.8 °C or above.</p>
    <p>Estimated humidity target: 58%. Mist turns ON below 58% and OFF at or above 58%.</p>
    <p>Cooling fan: 30 seconds ON, 30 seconds OFF, repeating in autonomous mode.</p>
    <p id="modeStatus">Waiting for Blue Pill control status…</p>
    <button id="modeButton" onclick="toggleTemperatureMode()" disabled>Enable autonomous mode</button>
    <p id="modeMessage"></p>
  </section>
  <section class="card">
    <h2>Relay controls</h2>
    <div class="relay"><span>Relay 1 — Light</span><button id="r1" onclick="toggleRelay(1)">OFF</button></div>
    <div class="relay"><span>Relay 2 — Mist generator</span><button id="r2" onclick="toggleRelay(2)">OFF</button></div>
    <div class="relay"><span>Relay 3 — Exhaust fan</span><button id="r3" onclick="toggleRelay(3)">OFF</button></div>
    <div class="relay"><span>Relay 4 — Cooling fan</span><button id="r4" onclick="toggleRelay(4)">OFF</button></div>
    <p id="message"></p>
  </section>
  <section class="card">
    <h2>Tray motor</h2>
    <p>Click Left or Right once for 1.5 seconds of movement. A one-second OFF pause applies before the next movement.</p>
    <button id="motorLeft" style="touch-action:none;user-select:none">◀ Left</button>
    <button id="motorRight" style="touch-action:none;user-select:none">Right ▶</button>
    <p id="motorStatus">Motor stopped</p>
  </section>
</main>

<script>
  let confirmedAuto = false;
  let modeRequestBusy = false;
  async function refresh() {
    try {
      const response = await fetch('/api/status');
      const data = await response.json();

      document.getElementById('status').textContent =
        data.sensorConnected ? 'BMP280 data received' : 'Waiting for sensor data…';

      document.getElementById('temp').textContent =
        data.sensorConnected ? Number(data.temperature).toFixed(2) : '--';

      document.getElementById('pressure').textContent =
        data.sensorConnected ? Number(data.pressure).toFixed(2) : '--';

      document.getElementById('humidityPercent').textContent =
        data.humidityAdcConnected ? Number(data.humidityPercent).toFixed(2) : '--';
      document.getElementById('humidityRaw').textContent =
        data.humidityAdcConnected ? data.humidityAdcRaw + ' / 4095' : '--';
      document.getElementById('humidityVoltage').textContent =
        data.humidityAdcConnected ? (data.humidityAdcMv / 1000).toFixed(3) : '--';
      document.getElementById('humidityStatus').textContent =
        !data.humidityAdcConnected ? 'ADC data unavailable or stale' :
        data.humidityAdcRaw >= 4090 ? 'Near ADC full scale — check input voltage' :
        'ADC data received (does not confirm probe connection)';

      confirmedAuto = data.autonomousTemperature;
      const modeButton = document.getElementById('modeButton');
      modeButton.textContent = confirmedAuto ? 'Switch to manual mode' : 'Enable autonomous mode';
      modeButton.disabled = !data.controlConnected || modeRequestBusy;
      document.getElementById('modeStatus').textContent = !data.controlConnected ?
        'Control status unavailable — current mode unknown' :
        (confirmedAuto ? 'Autonomous temperature and humidity mode' : 'Manual mode') +
        ' · Heating light: ' + (data.relays[0] ? 'ON' : 'OFF') +
        ' · Mist generator: ' + (data.relays[1] ? 'ON' : 'OFF') +
        ' · Cooling fan: ' + (data.relays[3] ? 'ON' : 'OFF') +
        (confirmedAuto && !data.controlTemperatureValid ? ' · Temperature fault/stale: heater OFF' : '') +
        (confirmedAuto && !data.controlHumidityValid ? ' · ADC fault/stale: mist OFF' : '');
      document.getElementById('r1').disabled = !data.controlConnected || confirmedAuto;
      document.getElementById('r4').disabled = !data.controlConnected || confirmedAuto;
      document.getElementById('r2').disabled = !data.controlConnected || confirmedAuto;

      data.relays.forEach((on, i) => {
        const button = document.getElementById('r' + (i + 1));
        button.textContent = on ? 'ON' : 'OFF';
        button.classList.toggle('on', on);
      });
    } catch (e) {
      document.getElementById('status').textContent = 'Dashboard connection lost';
      document.getElementById('modeButton').disabled = true;
      document.getElementById('r1').disabled = true;
      document.getElementById('r4').disabled = true;
      document.getElementById('r2').disabled = true;
    }
  }

  async function toggleTemperatureMode() {
    if (modeRequestBusy) return;
    modeRequestBusy = true;
    document.getElementById('modeButton').disabled = true;
    try {
      const response = await fetch('/api/mode?mode=' + (confirmedAuto ? 'MANUAL' : 'AUTO'), {method:'POST'});
      document.getElementById('modeMessage').textContent = await response.text();
    } catch (e) {
      document.getElementById('modeMessage').textContent = 'Mode request failed; check confirmed status';
    } finally {
      modeRequestBusy = false;
      refresh();
    }
  }

  async function toggleRelay(id) {
    const button = document.getElementById('r' + id);
    const nextState = button.textContent !== 'ON' ? 'ON' : 'OFF';

    try {
      const response = await fetch(
        '/api/relay?id=' + id + '&state=' + nextState,
        { method: 'POST' }
      );
      document.getElementById('message').textContent = await response.text();
      refresh();
    } catch (e) {
      document.getElementById('message').textContent = 'Could not send relay command';
    }
  }

  let motorRequestBusy = false;
  async function jogMotor(direction) {
    if (motorRequestBusy) return;
    motorRequestBusy = true;
    document.getElementById('motorLeft').disabled = true;
    document.getElementById('motorRight').disabled = true;
    try {
      const response = await fetch('/api/motor?direction=' + direction, {method:'POST'});
      const message = await response.text();
      if (!response.ok) throw new Error(message);
      document.getElementById('motorStatus').textContent = message;
    } catch (e) {
      document.getElementById('motorStatus').textContent =
        'Could not confirm command delivery. Blue Pill stops each jog automatically.';
    } finally {
      motorRequestBusy = false;
      document.getElementById('motorLeft').disabled = false;
      document.getElementById('motorRight').disabled = false;
    }
  }
  document.getElementById('motorLeft').addEventListener('click', () => jogMotor('LEFT'));
  document.getElementById('motorRight').addEventListener('click', () => jogMotor('RIGHT'));
  refresh();
  setInterval(refresh, 1000);
</script>
</body>
</html>
)HTML";
