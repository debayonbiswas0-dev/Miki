/* =========================================================
   MIKI ♡ — Lightweight Local ESP8266 Controller Script
   Zero external dependencies. Direct HTTP JSON API.
   ========================================================= */

const MOODS = [
  { id: "crying",      emoji: "😭", name: "Crying",      eyes: "Tears" },
  { id: "love",        emoji: "💝", name: "Love",        eyes: "Hearts" },
  { id: "flower",      emoji: "🌺", name: "Flower",      eyes: "Bloom" },
  { id: "heartbreak",  emoji: "💔", name: "Heartbreak",  eyes: "Cracked" },
  { id: "happy",       emoji: "☺️", name: "Happy",       eyes: "Arcs" },
  { id: "hug",         emoji: "🤗", name: "Hug",         eyes: "Warm" },
  { id: "nervous",     emoji: "😅", name: "Nervous",     eyes: "Darting" },
  { id: "worried",     emoji: "😓", name: "Worried",     eyes: "Droopy" },
  { id: "heart_hands", emoji: "🫶", name: "Heart Hands", eyes: "Soft" },
  { id: "silly",       emoji: "🤪", name: "Silly",       eyes: "Wink" },
  { id: "salute",      emoji: "🫡", name: "Salute",      eyes: "Sharp" },
  { id: "stoic",       emoji: "🗿", name: "Stoic",       eyes: "Flat" },
  { id: "dizzy",       emoji: "😵‍💫", name: "Dizzy",       eyes: "Spiral" },
  { id: "party",       emoji: "🥳", name: "Party",       eyes: "Sparkle" },
  { id: "alien",       emoji: "👾", name: "Alien",       eyes: "Cosmic" }
];

let appState = {
  connected: false,
  wifiConnected: false,
  wifiSsid: "@samung",
  ip: "192.168.4.1",
  mood: "happy",
  timeStr: "12:00 PM",
  dateStr: "04 Dec 2026",
  ntpSynced: false,
  is24h: false,
  alarmEnabled: false,
  alarmHour: 6,
  alarmMinute: 30,
  brightness: 180,
  sound: true
};

document.addEventListener("DOMContentLoaded", () => {
  renderMoodGrid();
  startEyeAnimations();
  fetchStatus();
  setInterval(fetchStatus, 2500);
});

function showToast(msg) {
  const el = document.getElementById("toast");
  el.textContent = msg;
  el.classList.add("show");
  clearTimeout(window._toastTimer);
  window._toastTimer = setTimeout(() => el.classList.remove("show"), 2600);
}

function navigateTo(viewId) {
  document.querySelectorAll(".view-section").forEach(s => s.classList.remove("active"));
  const target = document.getElementById("view-" + viewId);
  if (target) target.classList.add("active");

  document.querySelectorAll(".nav-btn").forEach(btn => {
    btn.classList.toggle("active", btn.dataset.nav === viewId);
  });
}

function renderMoodGrid() {
  const grid = document.getElementById("mood-grid");
  grid.innerHTML = "";
  MOODS.forEach(m => {
    const btn = document.createElement("button");
    btn.className = "mood-item" + (appState.mood === m.id ? " active" : "");
    btn.dataset.moodId = m.id;
    btn.innerHTML = `
      <span class="mood-emoji">${m.emoji}</span>
      <span class="mood-label">${m.name}</span>
      <div class="mini-eyes-preview">
        <span class="mini-eye"></span>
        <span class="mini-eye"></span>
      </div>
    `;
    btn.onclick = () => selectMood(m.id);
    grid.appendChild(btn);
  });
}

function startEyeAnimations() {
  const stage = document.getElementById("hero-eyes");
  const pupils = document.querySelectorAll(".eye-pupil");

  setInterval(() => {
    stage.classList.add("blinking");
    setTimeout(() => stage.classList.remove("blinking"), 170);
  }, 3600);

  setInterval(() => {
    const offsets = [
      "translate(0px, 0px)",
      "translate(-7px, -2px)",
      "translate(7px, -2px)",
      "translate(0px, 3px)",
      "translate(0px, 0px)"
    ];
    const pick = offsets[Math.floor(Math.random() * offsets.length)];
    pupils.forEach(p => p.style.transform = pick);
  }, 2400);
}

async function apiGet(path) {
  try {
    const controller = new AbortController();
    const timer = setTimeout(() => controller.abort(), 3000);
    const res = await fetch(path, { signal: controller.signal });
    clearTimeout(timer);
    if (!res.ok) throw new Error("HTTP " + res.status);
    return await res.json();
  } catch (err) {
    setConnectionStatus(false);
    throw err;
  }
}

function setConnectionStatus(online) {
  appState.connected = online;
  const dot = document.getElementById("conn-dot");
  const text = document.getElementById("conn-text");
  const settingsConn = document.getElementById("settings-conn-status");
  if (online) {
    dot.classList.remove("offline");
    text.textContent = "MIKI Online";
    if (settingsConn) settingsConn.textContent = "Connected (192.168.4.1)";
  } else {
    dot.classList.add("offline");
    text.textContent = "Offline";
    if (settingsConn) settingsConn.textContent = "Disconnected — Connect to I'M MIKI Wi-Fi";
  }
}

async function fetchStatus() {
  try {
    const data = await apiGet("/api/status");
    setConnectionStatus(true);
    appState = { ...appState, ...data };
    syncUIWithState();
  } catch (e) {}
}

function syncUIWithState() {
  const moodObj = MOODS.find(m => m.id === appState.mood) || MOODS[4];
  document.getElementById("hero-mood-badge").textContent = `${moodObj.emoji} ${moodObj.name.toUpperCase()}`;
  document.getElementById("hero-eyes").setAttribute("data-mood", moodObj.id);

  document.getElementById("hero-time").textContent = appState.timeStr || "--:--";
  document.getElementById("hero-date").textContent = appState.dateStr || "-- --- ----";
  document.getElementById("clock-big-time").textContent = appState.timeStr || "--:--";
  document.getElementById("clock-big-date").textContent = appState.dateStr || "-- --- ----";

  const wifiLabel = appState.wifiConnected ? "Wi-Fi: Synced" : "AP Mode Only";
  document.getElementById("wifi-pill-text").textContent = wifiLabel;
  document.getElementById("clock-ntp-status").textContent = appState.ntpSynced ? "Synced (UTC+6 Bangladesh)" : "Waiting for @samung NTP";
  document.getElementById("wifi-sta-status").textContent = appState.wifiConnected ? `Connected (${appState.ip})` : "Reconnecting to @samung...";

  const h = String(appState.alarmHour).padStart(2, "0");
  const m = String(appState.alarmMinute).padStart(2, "0");
  const alarmFormatted = formatAlarmDisplay(appState.alarmHour, appState.alarmMinute, appState.is24h);
  document.getElementById("hero-alarm-tag").textContent = appState.alarmEnabled ? `⏰ ${alarmFormatted}` : "⏰ OFF";
  document.getElementById("saved-alarm-display").textContent = alarmFormatted;
  document.getElementById("alarm-status-text").textContent = appState.alarmEnabled ? "ACTIVE (Armed on ESP8266)" : "DISABLED";
  document.getElementById("alarm-enabled-toggle").checked = !!appState.alarmEnabled;

  const picker = document.getElementById("alarm-time-picker");
  if (document.activeElement !== picker) {
    picker.value = `${h}:${m}`;
  }

  const brightSlider = document.getElementById("brightness-slider");
  if (document.activeElement !== brightSlider) {
    brightSlider.value = appState.brightness;
    document.getElementById("brightness-val").textContent = appState.brightness;
  }
  document.getElementById("sound-toggle").checked = !!appState.sound;
  document.getElementById("format24-toggle").checked = !!appState.is24h;
  document.getElementById("clock-24h-toggle").checked = !!appState.is24h;

  document.querySelectorAll(".mood-item").forEach(el => {
    el.classList.toggle("active", el.dataset.moodId === appState.mood);
  });
}

function formatAlarmDisplay(hour24, minute, is24h) {
  const mm = String(minute).padStart(2, "0");
  if (is24h) {
    return `${String(hour24).padStart(2, "0")}:${mm}`;
  }
  const suffix = hour24 >= 12 ? "PM" : "AM";
  let h12 = hour24 % 12;
  if (h12 === 0) h12 = 12;
  return `${String(h12).padStart(2, "0")}:${mm} ${suffix}`;
}

async function selectMood(moodId) {
  appState.mood = moodId;
  syncUIWithState();
  try {
    const res = await apiGet(`/api/mood?name=${encodeURIComponent(moodId)}`);
    if (res.ok) {
      const m = MOODS.find(x => x.id === moodId);
      showToast(`MIKI mood set to ${m ? m.emoji + " " + m.name : moodId}`);
    }
  } catch (e) {
    showToast("Failed to reach MIKI — check Wi-Fi");
  }
}

async function saveAlarm() {
  const timeVal = document.getElementById("alarm-time-picker").value || "06:30";
  const [hh, mm] = timeVal.split(":").map(Number);
  const enabled = document.getElementById("alarm-enabled-toggle").checked ? 1 : 0;

  try {
    await apiGet(`/api/alarm?enabled=${enabled}&hour=${hh}&minute=${mm}`);
    appState.alarmEnabled = !!enabled;
    appState.alarmHour = hh;
    appState.alarmMinute = mm;
    syncUIWithState();
    showToast(enabled ? `Alarm armed for ${formatAlarmDisplay(hh, mm, appState.is24h)}` : "Alarm disabled");
  } catch (e) {
    showToast("Error saving alarm to MIKI");
  }
}

async function toggleAlarmDirect(checked) {
  document.getElementById("alarm-enabled-toggle").checked = checked;
  await saveAlarm();
}

async function testBuzzer() {
  try {
    await apiGet("/api/test_buzzer");
    showToast("Testing MIKI active buzzer (D0)...");
  } catch (e) {
    showToast("Cannot reach MIKI");
  }
}

function updateBrightnessLabel(val) {
  document.getElementById("brightness-val").textContent = val;
}

async function applySettings(overrides = {}) {
  const brightness = overrides.brightness !== undefined ? overrides.brightness : document.getElementById("brightness-slider").value;
  const sound = overrides.sound !== undefined ? (overrides.sound ? 1 : 0) : (document.getElementById("sound-toggle").checked ? 1 : 0);
  const is24h = overrides.is24h !== undefined ? (overrides.is24h ? 1 : 0) : (document.getElementById("format24-toggle").checked ? 1 : 0);

  try {
    await apiGet(`/api/settings?brightness=${brightness}&sound=${sound}&format24=${is24h}`);
    appState.brightness = Number(brightness);
    appState.sound = !!sound;
    appState.is24h = !!is24h;
    syncUIWithState();
    showToast("Settings saved to EEPROM");
  } catch (e) {
    showToast("Failed to update settings");
  }
}

async function restartDevice() {
  if (!confirm("Restart MIKI ♡ now?")) return;
  try {
    await apiGet("/api/restart");
    showToast("MIKI is restarting...");
    setConnectionStatus(false);
  } catch (e) {
    showToast("Restart command sent");
  }
}

async function factoryReset() {
  if (!confirm("Factory Reset MIKI ♡? This clears saved mood, alarm, and brightness settings.")) return;
  try {
    await apiGet("/api/factory_reset");
    showToast("Factory reset complete — rebooting...");
    setConnectionStatus(false);
  } catch (e) {
    showToast("Reset command sent");
  }
}
