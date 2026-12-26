// The web page the ESP32 shows. The live demo uses this same page.
#pragma once

const char DASHBOARD[] PROGMEM = R"html(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Smart Greenhouse</title>
<link rel="icon" href="data:image/svg+xml,<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 32 32'><path d='M16 29V15M16 20C7 21 4 14 4 9c8-1 12 4 12 11zM16 16c8 0 12-6 12-11-8 0-12 4-12 11z' fill='%233f9150' stroke='%231f6b3a' stroke-width='2'/></svg>">
<style>
:root { --leaf: #1f6b3a; --ink: #1c2a20; --soft: #5b6b60; --line: #d5dfd2; --warn: #b3400b; }
* { box-sizing: border-box; margin: 0; }
body { background: #eef3ea; color: var(--ink); font: 16px/1.5 system-ui, sans-serif; }
main { max-width: 860px; margin: 0 auto; padding: 28px 20px 40px; }
header { display: flex; flex-wrap: wrap; align-items: baseline; justify-content: space-between; gap: 4px 20px; margin-bottom: 20px; }
h1 { font-size: 28px; line-height: 1.2; letter-spacing: -0.02em; }
h2 { margin: 28px 0 12px; font-size: 18px; }
#link { color: var(--soft); }
#link.bad { color: var(--warn); font-weight: 600; }
.readings { display: grid; grid-template-columns: repeat(3, 1fr); gap: 1px; overflow: hidden; border: 1px solid var(--line); border-radius: 14px; background: var(--line); }
.reading { padding: 16px 18px; background: #fff; }
.reading span { color: var(--soft); font-size: 15px; }
.reading strong { display: block; font-size: 30px; font-weight: 650; line-height: 1.25; font-variant-numeric: tabular-nums; }
.reading small { color: var(--soft); font-size: 14px; }
.reading.alert strong, .reading.alert small { color: var(--warn); }
.control { display: flex; flex-wrap: wrap; align-items: center; justify-content: space-between; gap: 10px 20px; padding: 14px 18px; border: 1px solid var(--line); border-radius: 14px; background: #fff; }
.control + .control { margin-top: 10px; }
.control p { color: var(--soft); font-size: 15px; }
.control b { font-size: 17px; }
.choices { display: flex; border: 1px solid var(--leaf); border-radius: 10px; overflow: hidden; }
.choices button { min-width: 72px; min-height: 44px; padding: 0 16px; border: 0; background: #fff; color: var(--leaf); font: inherit; cursor: pointer; }
.choices button + button { border-left: 1px solid var(--leaf); }
.choices button[aria-pressed="true"] { background: var(--leaf); color: #fff; }
.choices button:focus-visible { outline: 3px solid #f0a202; outline-offset: -3px; }
#problem { min-height: 24px; margin-top: 12px; color: var(--warn); }
@media (max-width: 560px) { .readings { grid-template-columns: 1fr 1fr; } .choices { width: 100%; } .choices button { flex: 1; min-width: 0; } }
</style>
</head>
<body>
<main>
<header>
<h1>Smart Greenhouse</h1>
<p id="link" aria-live="polite">Connecting...</p>
</header>

<section class="readings" aria-label="Sensors">
<div class="reading" id="temperature"><span>Temperature</span><strong>--</strong><small></small></div>
<div class="reading" id="humidity"><span>Humidity</span><strong>--</strong><small></small></div>
<div class="reading" id="soil"><span>Soil moisture</span><strong>--</strong><small></small></div>
<div class="reading" id="water"><span>Water tank</span><strong>--</strong><small></small></div>
<div class="reading" id="rain"><span>Rain</span><strong>--</strong><small></small></div>
<div class="reading" id="gas"><span>Gas</span><strong>--</strong><small></small></div>
</section>

<h2>Controls</h2>
<div class="control">
<div><b>Fan</b><p id="fanStatus">--</p></div>
<div class="choices" id="fan" role="group" aria-label="Fan"><button data-command="A">Auto</button><button data-command="F">On</button><button data-command="f">Off</button></div>
</div>
<div class="control">
<div><b>Water pump</b><p id="pumpStatus">--</p></div>
<div class="choices" id="pump" role="group" aria-label="Water pump"><button data-command="Q">Auto</button><button data-command="P">On</button><button data-command="p">Off</button></div>
</div>
<div class="control">
<div><b>Shade</b><p id="shadeStatus">--</p></div>
<div class="choices" id="shade" role="group" aria-label="Shade"><button data-command="S">Cover</button><button data-command="s">Pull back</button></div>
</div>
<p id="problem" aria-live="polite"></p>
</main>

<script>
const find = (id) => document.getElementById(id);

function show(id, value, unit, note, alert) {
  const box = find(id);
  box.querySelector("strong").textContent = value === null ? "--" : value + unit;
  box.querySelector("small").textContent = value === null ? "Sensor not answering" : note;
  box.classList.toggle("alert", value === null || alert);
}

function press(group, command) {
  for (const button of find(group).children) {
    button.setAttribute("aria-pressed", button.dataset.command === command);
  }
}

function status(on, auto) {
  return (on ? "Running" : "Stopped") + (auto ? ", controlled by the sensors" : ", until you choose Auto");
}

function render(data) {
  find("link").textContent = data.online ? "Live, updates every 2 seconds" : "The sensors are not answering";
  find("link").className = data.online ? "" : "bad";
  if (!data.online) return;

  const { temperature, humidity, soil, water, rain, gas } = data;
  show("temperature", temperature, " °C", temperature > 30 ? "Too hot" : "Fine", temperature > 30);
  show("humidity", humidity, " %", "In the air", false);
  show("soil", soil, " %", soil < 40 ? "Too dry" : "Moist enough", soil < 40);
  show("water", water, " %", water < 15 ? "Fill the tank" : "Left in the tank", water < 15);
  show("rain", rain, " %", rain > 50 ? "It is raining" : "Dry outside", false);
  show("gas", gas, "", gas > 400 ? "Too high" : "Safe", gas > 400);

  find("fanStatus").textContent = status(data.fanOn, data.fanAuto);
  find("pumpStatus").textContent = status(data.pumpOn, data.pumpAuto);
  find("shadeStatus").textContent = data.shadeOut ? "Covering the plants" : "Pulled back";
  press("fan", data.fanAuto ? "A" : data.fanOn ? "F" : "f");
  press("pump", data.pumpAuto ? "Q" : data.pumpOn ? "P" : "p");
  press("shade", data.shadeOut ? "S" : "s");
}

async function refresh() {
  try {
    const response = await fetch("data", { signal: AbortSignal.timeout(4000) });
    render(await response.json());
  } catch {
    find("link").textContent = "Can't reach the greenhouse";
    find("link").className = "bad";
  }
}

document.querySelectorAll("[data-command]").forEach((button) => {
  button.addEventListener("click", async () => {
    try {
      const response = await fetch("control?command=" + button.dataset.command, { method: "POST" });
      if (!response.ok) throw new Error();
      find("problem").textContent = "";
      setTimeout(refresh, 400);
    } catch {
      find("problem").textContent = "That did not work. Please try again.";
    }
  });
});

refresh();
setInterval(refresh, 2000);
</script>
</body>
</html>
)html";
