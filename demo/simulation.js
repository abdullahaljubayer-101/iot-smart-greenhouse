// A pretend greenhouse for the live demo. It answers the dashboard the same way
// the ESP32 does and follows the same rules as field-controller.ino.
(() => {
  const outside = { temperature: 24, raining: false, gasLeak: false };
  const inside = { temperature: 27, humidity: 62, soil: 52, water: 88, gas: 140 };
  const machine = { fan: "auto", pump: "auto", shadeOut: false, fanOn: false, pumpOn: false };

  const move = (value, target, share) => value + (target - value) * share;

  function step() {
    const sunHeat = outside.raining ? 1 : machine.shadeOut ? 2 : 6;
    const target = outside.temperature + (machine.fanOn ? sunHeat / 4 : sunHeat);
    inside.temperature = move(inside.temperature, target, 0.06);
    inside.humidity = move(inside.humidity, outside.raining ? 88 : 64 - (inside.temperature - 27), 0.05);
    inside.gas = move(inside.gas, outside.gasLeak ? (machine.fanOn ? 520 : 760) : 140, 0.08);

    const pumping = machine.pumpOn && inside.water > 0;
    inside.soil = Math.min(100, Math.max(0, inside.soil + (pumping ? 0.5 : -0.12)));
    if (pumping) inside.water = Math.max(0, inside.water - 0.2);

    const reading = read();
    machine.fanOn = machine.fan === "auto" ? reading.temperature > 30 || reading.gas > 400 : machine.fan === "on";
    machine.pumpOn = machine.pump === "auto" ? reading.soil < 40 : machine.pump === "on";
    draw();
  }

  function read() {
    return {
      online: true,
      temperature: Math.round(inside.temperature),
      humidity: Math.round(inside.humidity),
      soil: Math.round(inside.soil),
      rain: outside.raining ? 78 : 3,
      water: Math.round(inside.water),
      gas: Math.round(inside.gas),
      fanOn: machine.fanOn,
      fanAuto: machine.fan === "auto",
      pumpOn: machine.pumpOn,
      pumpAuto: machine.pump === "auto",
      shadeOut: machine.shadeOut,
    };
  }

  const commands = {
    F: () => (machine.fan = "on"),
    f: () => (machine.fan = "off"),
    A: () => (machine.fan = "auto"),
    P: () => (machine.pump = "on"),
    p: () => (machine.pump = "off"),
    Q: () => (machine.pump = "auto"),
    S: () => (machine.shadeOut = true),
    s: () => (machine.shadeOut = false),
  };

  // The dashboard asks for "data" and "control", so answer those two here.
  window.fetch = async (address) => {
    const url = new URL(address, "http://greenhouse/");
    if (url.pathname === "/data") return Response.json(read());
    const command = commands[url.searchParams.get("command")];
    if (!command) return new Response("Unknown command", { status: 400 });
    command();
    step();
    return new Response("OK", { status: 202 });
  };

  function draw() {
    const scene = document.getElementById("scene");
    if (!scene) return;
    scene.classList.toggle("fan-on", machine.fanOn);
    scene.classList.toggle("pump-on", machine.pumpOn && inside.water > 0);
    scene.classList.toggle("shade-out", machine.shadeOut);
    scene.classList.toggle("raining", outside.raining);
    scene.classList.toggle("gas-leak", inside.gas > 400);
    scene.classList.toggle("dry", inside.soil < 40);
    const level = 74 * (inside.water / 100);
    scene.querySelector("#tankWater").setAttribute("height", level);
    scene.querySelector("#tankWater").setAttribute("y", 316 - level);
  }

  document.addEventListener("DOMContentLoaded", () => {
    const find = (id) => document.getElementById(id);
    find("outside").addEventListener("input", (event) => {
      outside.temperature = Number(event.target.value);
      find("outsideValue").textContent = outside.temperature + " °C";
    });
    find("rainSwitch").addEventListener("change", (event) => (outside.raining = event.target.checked));
    find("gasSwitch").addEventListener("change", (event) => (outside.gasLeak = event.target.checked));
    find("dryButton").addEventListener("click", () => (inside.soil = 25));
    find("tankButton").addEventListener("click", () => (inside.water = 100));
    draw();
    setInterval(step, 500);
  });
})();
