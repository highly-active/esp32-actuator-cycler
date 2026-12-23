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
  <p class="uitleg">Zet een actuator aan of uit. Uitzetten maakt de huidige beweging eerst af. Noodstop stopt alles meteen.</p>
  <div id="fout" class="melding" hidden>Geen verbinding met de wagen.</div>
  <div id="groepen"></div>
  <button class="knop primair" onclick="stuur('/all?on=1')">Alles aan</button>
  <button class="knop gevaar" onclick="stuur('/stop')">NOODSTOP</button>
</main>
<script>
const NAMEN = { UP: "Omhoog", DOWN: "Omlaag", REST: "Pauze", WAIT: "Start...", OFF: "Uit" };

function stuur(url) {
  fetch(url, { method: "POST" }).then(laad).catch(() => {});
}

function teken(d) {
  const houder = document.getElementById("groepen");
  if (houder.children.length !== d.groups.length) {
    houder.innerHTML = d.groups.map((g, i) => `
      <div class="groep">
        <div class="groep-kop"><b>${g.name}</b><span class="status" id="s${i}"></span></div>
        <div class="balk"><div id="b${i}"></div></div>
        <div class="info"><span id="c${i}"></span><span id="t${i}"></span></div>
        <button class="knop toggle" id="k${i}"></button>
      </div>`).join("");
  }
  d.groups.forEach((g, i) => {
    let tekst = NAMEN[g.state] || g.state;
    if (!g.on && g.state !== "OFF") tekst += " (stopt)";
    document.getElementById("s" + i).textContent = tekst;
    document.getElementById("b" + i).style.width = g.pct + "%";
    document.getElementById("c" + i).textContent = "Cycli: " + g.cycles;
    document.getElementById("t" + i).textContent = g.state === "OFF" ? "" : "nog " + g.left + " s";
    const k = document.getElementById("k" + i);
    k.className = "knop toggle " + (g.on ? "aan" : "uit");
    k.textContent = g.on ? "Aan - tik om uit te zetten" : "Uit - tik om aan te zetten";
    k.onclick = () => stuur("/set?g=" + i + "&on=" + (g.on ? 0 : 1));
  });
}

function laad() {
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
