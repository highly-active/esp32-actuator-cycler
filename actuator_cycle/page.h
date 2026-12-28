// Bedieningspagina voor de telefoon, te vinden op /. In de stijl van de Gabbepappers-site.
#pragma once
#include <Arduino.h>

const char PAGE_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="nl">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1, maximum-scale=1">
<title>Gabbepappers - Praalwagen</title>
<style>
:root {
  --accent: #e8590c;
  --accent-donker: #c2410c;
  --grijs: #6b7280;
  --rand: #d1d5db;
  --achtergrond: #faf2e6;
  --tint: #fdf1de;
  --tint-donker: #7c2d12;
}
* { box-sizing: border-box; }
body {
  margin: 0;
  font-family: system-ui, -apple-system, "Segoe UI", Roboto, sans-serif;
  background: var(--achtergrond);
  color: #1f2430;
  -webkit-font-smoothing: antialiased;
}
.kaart {
  max-width: 480px;
  margin: 0 auto;
  padding: 24px 20px 48px;
  min-height: 100vh;
  background: #fff;
  position: relative;
}
.kaart::before {
  content: "";
  position: absolute;
  top: 0; left: 0; right: 0;
  height: 6px;
  background: linear-gradient(90deg,
    #e8590c 0%, #f7b07c 30%, #f9c78c 45%, #7bbee9 65%, #4193c9 100%);
}
.banner { display: flex; align-items: center; justify-content: space-between; gap: 12px; margin: 8px 0 16px; }
.banner img { height: 88px; width: auto; }
.festive-text {
  font-family: Anton, Impact, "Arial Black", sans-serif;
  font-size: 1.5rem;
  color: #ffa500;
  text-shadow: 1px 1px 10px #000;
  letter-spacing: 2px;
  padding: 0.35em 0.6em;
  border: 4px dashed #ffd700;
  border-radius: 10px;
  background-image: linear-gradient(45deg, #ffae42, #007bff);
  display: inline-block;
  transform: rotate(-7.5deg);
  margin-right: 8px;
}
h1 { font-size: 1.5rem; margin: 8px 0 4px; }
.uitleg { color: var(--grijs); margin: 4px 0 18px; line-height: 1.5; }
.groep { background: var(--tint); border-radius: 14px; padding: 14px; margin-bottom: 14px; }
.groep-kop { display: flex; align-items: center; justify-content: space-between; gap: 8px; }
.groep-kop b { font-size: 1.2rem; }
.status { font-weight: 700; color: var(--tint-donker); }
.balk { height: 14px; background: #fff; border: 2px solid var(--rand); border-radius: 8px; overflow: hidden; margin: 10px 0 6px; }
.balk div { height: 100%; width: 0; background: var(--accent); transition: width 0.4s linear; }
.info { display: flex; justify-content: space-between; color: var(--grijs); font-size: 0.9rem; }
.knop {
  display: block; width: 100%; text-align: center;
  font-size: 1.1rem; font-weight: 700;
  padding: 15px; border: none; border-radius: 12px;
  cursor: pointer; margin-top: 12px;
}
.knop.toggle.aan { background: #e7f6ec; color: #1a7f3c; }
.knop.toggle.uit { background: #fdecea; color: #b3261e; }
.knop.primair { background: var(--accent); color: #fff; }
.knop.primair:active { background: var(--accent-donker); }
.knop.gevaar { background: #e5484d; color: #fff; font-size: 1.3rem; padding: 18px; }
.knop.gevaar:active { background: #c73b40; }
.knop:disabled { opacity: 0.5; cursor: not-allowed; }
details { margin: 18px 0; }
summary { cursor: pointer; font-weight: 700; }
#tijden { width: 100%; text-align: center; border-spacing: 4px 8px; }
#tijden th { font-size: 0.9rem; }
#tijden input { width: 100%; max-width: 6em; padding: 8px 4px; font-size: 1rem; text-align: center; border: 1px solid var(--rand); border-radius: 6px; }
#update input { display: block; width: 100%; margin: 6px 0 14px; font-size: 1rem; }
#code { border: 1px solid var(--rand); border-radius: 6px; padding: 10px; }
body.bijwerken .knop { pointer-events: none; opacity: 0.5; }
.melding { background: #fdecea; color: #b3261e; border-radius: 10px; padding: 12px 14px; margin-bottom: 16px; }
</style>
</head>
<body>
<main class="kaart">
  <div class="banner">
    <img src="/logo.png" alt="Gabbepappers">
    <span class="festive-text">Praalwagen</span>
  </div>
  <h1>Actuatoren</h1>
  <p class="uitleg">Uitzetten maakt de slag af. NOODSTOP stopt alles direct en blijft actief tot je weer aanzet.</p>
  <div id="fout" class="melding" hidden>Geen verbinding met de wagen.</div>
  <div id="pauze" class="melding" role="status" hidden>Pauzeknop ingedrukt. Bij loslaten starten de ingeschakelde actuatoren vanzelf opnieuw.</div>
  <div id="actieFout" class="melding" role="alert" hidden></div>
  <button class="knop gevaar" onclick="stuur('/stop')">NOODSTOP</button>
  <details>
    <summary>Startvertraging en slagduur per actuator</summary>
    <p class="uitleg">Vul hele seconden in. De startvertraging (0 tot 120) geldt alleen bij de start. De slagduur (1 tot 120) geldt per richting: bijvoorbeeld 13 s omhoog en 13 s omlaag.</p>
    <form id="offsets">
      <table id="tijden">
        <thead><tr><th>Actuator</th><th>Vertraging (s)</th><th>Slagduur (s)</th></tr></thead>
        <tbody id="tijdvelden"></tbody>
      </table>
      <details>
        <summary>Welke slagduur past bij mijn actuator?</summary>
        <p>Verwachte tijd voor een volledige slag in één richting, met daarnaast de instelling inclusief ongeveer 2 s marge:</p>
        <ul>
          <li><b>300 mm snel</b> (1000 N, 14 mm/s): circa 22 s. Stel <b>24 s</b> in.</li>
          <li><b>300 mm langzaam</b> (1500 N, 5 mm/s): circa 60 s. Stel <b>62 s</b> in.</li>
          <li><b>150 mm</b> (14 mm/s): circa 11 s. Stel <b>13 s</b> in.</li>
        </ul>
        <p class="uitleg">Twijfel je? Meet onder belasting hoe lang de actuator van eindstop tot eindstop beweegt, omhoog en omlaag. Neem de langste tijd, rond naar boven af en tel er 2 s bij op.</p>
      </details>
      <p class="uitleg">Opslaan onderbreekt de beweging. De ingeschakelde actuatoren beginnen opnieuw, eerst omlaag. De tijden blijven bewaard.</p>
      <button class="knop primair" id="bewaar" disabled>Opslaan en opnieuw starten</button>
      <p id="resultaat" role="status"></p>
    </form>
  </details>
  <div id="groepen"></div>
  <button class="knop primair" id="alles" onclick="stuur('/all?on=1')" disabled>Alles aan</button>
  <details>
    <summary>Firmware bijwerken via wifi</summary>
    <p><b>Koppel eerst de 12 V-motorvoeding los.</b> Laat de ESP32 aan. Na de update starten de actuatoren automatisch.</p>
    <p>Tik bovenaan op NOODSTOP. De code op het OLED-scherm is 2 minuten geldig voor 1 poging.</p>
    <form id="update">
      <label>Firmware (actuator_cycle.ino.bin)
        <input type="file" id="firmware" accept=".bin" required>
      </label>
      <label>OTA-code van het scherm
        <input id="code" type="password" inputmode="numeric" autocomplete="off" pattern="[0-9]{8}" maxlength="8" required>
      </label>
      <button class="knop primair" id="upload" disabled>Bijwerken en herstarten</button>
    </form>
    <p id="updateStatus" role="status"></p>
  </details>
</main>
<script>
const NAMEN = { UP: "Omhoog", DOWN: "Omlaag", REST: "Pauze", WAIT: "Start...", OFF: "Uit" };

const formulier = document.getElementById("offsets");
const bewaar = document.getElementById("bewaar");
const resultaat = document.getElementById("resultaat");
let gewijzigd = false;
let bezig = false;
let bijwerken = false;
const upload = document.getElementById("upload");
const updateStatus = document.getElementById("updateStatus");

document.getElementById("update").onsubmit = async e => {
  e.preventDefault();
  if (bijwerken || upload.disabled) return;
  const bestand = document.getElementById("firmware").files[0];
  const code = document.getElementById("code");
  if (!bestand || !bestand.size || bestand.name !== "actuator_cycle.ino.bin") {
    updateStatus.textContent = "Kies actuator_cycle.ino.bin, niet het bootloader-, partities- of merged-bestand.";
    return;
  }
  if (!confirm("Motorvoeding los? Na de update start de ESP32 automatisch de bewegingen.")) return;
  bijwerken = true;
  document.body.classList.add("bijwerken");
  upload.disabled = true;
  updateStatus.textContent = "Bezig met bijwerken. Laat de ESP32 aan en blijf verbonden.";
  try {
    const r = await fetch("/update", {
      method: "POST",
      headers: { "Content-Type": "application/octet-stream", "X-OTA-Code": code.value },
      body: bestand
    });
    const tekst = await r.text();
    if (r.ok) {
      updateStatus.textContent = tekst + " Verbind opnieuw met wifi en vernieuw deze pagina.";
      return;
    }
    updateStatus.textContent = "Update mislukt: " + tekst;
  } catch (e) {
    updateStatus.textContent = "Geen bevestiging. Controleer de ESP32 en verbind opnieuw voordat je het nogmaals probeert.";
  } finally {
    code.value = "";
  }
  bijwerken = false;
  document.body.classList.remove("bijwerken");
  await laad();
};

async function stuur(url) {
  if (bijwerken) return false;
  const fout = document.getElementById("actieFout");
  fout.hidden = true;
  try {
    const r = await fetch(url, { method: "POST" });
    if (!r.ok) throw new Error(await r.text());
    await laad();
    return true;
  } catch (e) {
    fout.textContent = "Opdracht niet bevestigd: " + e.message;
    fout.hidden = false;
    return false;
  }
}

formulier.oninput = () => {
  gewijzigd = true;
  resultaat.textContent = "";
};
formulier.onsubmit = async e => {
  e.preventDefault();
  if (bezig || bewaar.disabled) return;
  const tijden = new URLSearchParams();
  bezig = true;
  bewaar.disabled = true;
  for (const input of formulier.querySelectorAll("input")) {
    tijden.set(input.name, String(input.valueAsNumber));
    input.disabled = true;
  }
  const gelukt = await stuur("/offsets?" + tijden);
  if (gelukt) gewijzigd = false;
  resultaat.textContent = gelukt ? "Tijden opgeslagen op de ESP32." : "Opslaan niet bevestigd.";
  for (const input of formulier.querySelectorAll("input")) input.disabled = false;
  bezig = false;
  bewaar.disabled = false;
};

function teken(d) {
  if (bijwerken) return;
  upload.disabled = !d.otaReady || bezig;
  document.getElementById("pauze").hidden = !d.paused;
  document.getElementById("alles").disabled = d.paused;
  bewaar.disabled = bezig;
  const houder = document.getElementById("groepen");
  if (houder.children.length !== d.groups.length) {
    document.getElementById("tijdvelden").innerHTML = d.groups.map((g, i) => `
      <tr>
        <th scope="row">${g.name}</th>
        <td><input aria-label="Vertraging ${g.name} in seconden" name="s${i}" type="number" min="0" max="120" step="1" inputmode="numeric" required></td>
        <td><input aria-label="Slagduur ${g.name} in seconden" name="m${i}" type="number" min="1" max="120" step="1" inputmode="numeric" required></td>
      </tr>`).join("");
    houder.innerHTML = d.groups.map((g, i) => `
      <div class="groep">
        <div class="groep-kop"><b>${g.name}</b><span class="status" id="s${i}"></span></div>
        <div class="balk"><div id="b${i}"></div></div>
        <div class="info"><span id="c${i}"></span><span id="t${i}"></span></div>
        <button class="knop toggle" id="k${i}"></button>
      </div>`).join("");
  }
  d.groups.forEach((g, i) => {
    if (!gewijzigd && !bezig) {
      formulier.elements["s" + i].value = g.offset;
      formulier.elements["m" + i].value = g.duration;
    }
    let tekst = NAMEN[g.state] || g.state;
    if (d.paused && g.on) tekst = "Gepauzeerd";
    if (!g.on && g.state !== "OFF") tekst += " (stopt)";
    document.getElementById("s" + i).textContent = tekst;
    document.getElementById("b" + i).style.width = g.pct + "%";
    document.getElementById("c" + i).textContent = "Cycli: " + g.cycles;
    document.getElementById("t" + i).textContent = g.state === "OFF" ? "" : "nog " + g.left + " s";
    const k = document.getElementById("k" + i);
    k.disabled = d.paused && !g.on;
    k.className = "knop toggle " + (g.on ? "aan" : "uit");
    k.textContent = g.on ? "Aan - tik om uit te zetten" : "Uit - tik om aan te zetten";
    k.onclick = () => stuur("/set?g=" + i + "&on=" + (g.on ? 0 : 1));
  });
}

function laad() {
  if (bijwerken) return;
  return fetch("/status")
    .then(r => r.json())
    .then(d => { document.getElementById("fout").hidden = true; teken(d); })
    .catch(() => { document.getElementById("fout").hidden = false; });
}

laad();
setInterval(laad, 500);
</script>
</body>
</html>
)rawliteral";
