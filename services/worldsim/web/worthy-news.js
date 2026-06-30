function newsApiBase() {
  if (typeof HCINav !== "undefined" && HCINav.apiBase) {
    return HCINav.apiBase();
  }
  return "";
}

function setStatus(text, mode) {
  const el = document.getElementById("news-status");
  el.textContent = text;
  el.className = "news-status" + (mode ? ` ${mode}` : "");
}

function formatSimClock(simMinutes) {
  const day = Math.floor(simMinutes / (24 * 60)) + 1;
  const hour = Math.floor((simMinutes / 60) % 24);
  return `Sim day ${day}, ${String(hour).padStart(2, "0")}:00`;
}

function renderBulletins(data) {
  const feed = document.getElementById("news-feed");
  const bulletins = data.bulletins || [];
  if (!bulletins.length) {
    feed.innerHTML = '<p class="news-empty">No public bulletins yet — the island wire will populate as the simulation advances.</p>';
    return;
  }

  feed.innerHTML = bulletins
    .map((b) => {
      const cat = (b.category || "regional").toLowerCase();
      const when = b.published_at ? new Date(b.published_at).toLocaleString() : "—";
      return `
        <article class="news-card ${cat}">
          <div class="meta">${b.source || "KWEO"} · ${cat} · ${when}</div>
          <h2>${b.headline || "Update"}</h2>
          <p>${b.body || ""}</p>
        </article>`;
    })
    .join("");
}

async function refreshNews() {
  try {
    const res = await fetch(`${newsApiBase()}/v1/worldsim/news/public?limit=24`);
    if (!res.ok) throw new Error(`HTTP ${res.status}`);
    const data = await res.json();
    const mode = data.server_live ? "live" : "background";
    const modeLabel = data.server_live ? "LIVE SERVER" : "BACKGROUND SIM (¼ speed)";
    setStatus(
      `${modeLabel} · ${formatSimClock(data.sim_time_minutes || 0)} · ${data.ruling_party || "—"}`,
      mode
    );
    renderBulletins(data);
  } catch (err) {
    setStatus(`Wire unavailable: ${err.message}`, "");
    document.getElementById("news-feed").innerHTML =
      '<p class="news-empty">Could not reach WorldSim news API. Ensure the worldsim service is running.</p>';
  }
}

refreshNews();
setInterval(refreshNews, 30000);
