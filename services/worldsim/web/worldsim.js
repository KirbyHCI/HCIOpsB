function setStatus(text, isError = false) {
  const status = document.getElementById("status");
  status.textContent = text;
  status.style.color = isError ? "#ff7c7c" : "#67b7ff";
}

let latestData = null;

function renderKVTable(tableId, obj) {
  const table = document.getElementById(tableId);
  const rows = Object.entries(obj || {})
    .map(([k, v]) => `<tr><th>${k}</th><td>${typeof v === "number" ? v.toFixed(2) : v}</td></tr>`)
    .join("");
  table.innerHTML = rows || "<tr><td>No data</td></tr>";
}

function filterActors(actors) {
  const org = document.getElementById("orgFilter").value;
  if (org === "all") return actors || [];
  return (actors || []).filter((a) => a.org === org);
}

function filterActivities(activities) {
  const org = document.getElementById("orgFilter").value;
  const status = document.getElementById("activityFilter").value;
  return (activities || []).filter((a) => {
    if (org !== "all" && a.org !== org) return false;
    if (status !== "all" && a.status !== status) return false;
    return true;
  });
}

function renderActors(actors) {
  const table = document.getElementById("actorsTable");
  table.innerHTML = `
    <tr><th>UID</th><th>Name</th><th>Org</th><th>Role</th><th>State</th><th>Cover</th><th>X</th><th>Z</th></tr>
    ${(actors || [])
      .map(
        (a) =>
          `<tr><td>${a.uid}</td><td>${a.name}</td><td>${a.org}</td><td>${a.role}</td><td>${a.state}</td><td>${a.cover_state || ""}</td><td>${a.x}</td><td>${a.z}</td></tr>`
      )
      .join("")}
  `;
}

function renderActivities(activities) {
  const table = document.getElementById("activitiesTable");
  table.innerHTML = `
    <tr><th>ID</th><th>Type</th><th>Org</th><th>Status</th><th>ETA</th><th>Duration</th><th>Overt</th></tr>
    ${(activities || [])
      .map(
        (a) =>
          `<tr><td>${a.id}</td><td>${a.type}</td><td>${a.org}</td><td>${a.status}</td><td>${a.eta_min ?? ""}</td><td>${a.duration_min ?? ""}</td><td>${a.overt}</td></tr>`
      )
      .join("")}
  `;
}

function renderSites(sites) {
  const table = document.getElementById("sitesTable");
  table.innerHTML = `
    <tr><th>ID</th><th>Org</th><th>Kind</th><th>X</th><th>Z</th><th>Destroyed</th></tr>
    ${(sites || [])
      .map(
        (s) =>
          `<tr><td>${s.id}</td><td>${s.org}</td><td>${s.kind}</td><td>${s.x}</td><td>${s.z}</td><td>${s.destroyed}</td></tr>`
      )
      .join("")}
  `;
}

function renderRelations(relations) {
  const table = document.getElementById("relationsTable");
  table.innerHTML = `
    <tr><th>Key</th><th>State</th><th>Visibility</th><th>Confidence</th></tr>
    ${Object.entries(relations || {})
      .map(
        ([k, r]) =>
          `<tr><td>${k}</td><td>${r.state}</td><td>${r.visibility}</td><td>${(r.confidence ?? 0).toFixed(2)}</td></tr>`
      )
      .join("")}
  `;
}

function renderLog(logEntries) {
  const table = document.getElementById("logTable");
  const log = (logEntries || []).slice(-50).reverse();
  table.innerHTML = `
    <tr><th>Time</th><th>Event</th><th>Faction</th><th>Details</th></tr>
    ${log
      .map(
        (e) =>
          `<tr><td>${e.ts}</td><td>${e.event_type}</td><td>${e.faction}</td><td>${JSON.stringify(e.details)}</td></tr>`
      )
      .join("")}
  `;
}

function renderCompanies(companies) {
  const table = document.getElementById("companiesTable");
  table.innerHTML = `
    <tr><th>ID</th><th>Name</th><th>Sector</th><th>HQ Site</th></tr>
    ${(companies || [])
      .map((c) => `<tr><td>${c.id}</td><td>${c.name}</td><td>${c.sector}</td><td>${c.hq_site}</td></tr>`)
      .join("")}
  `;
}

async function fetchFullState() {
  const token = document.getElementById("token").value.trim();
  const headers = token ? { "X-HOB-Token": token } : {};
  const q = token ? `?t=${encodeURIComponent(token)}` : "";
  const res = await fetch(`/v1/worldsim/admin/full${q}`, { headers });
  if (!res.ok) {
    throw new Error(`HTTP ${res.status}`);
  }
  return res.json();
}

function mapProject(x, z, width, height) {
  const minX = 300;
  const maxX = 2800;
  const minZ = 250;
  const maxZ = 3400;
  const px = ((x - minX) / (maxX - minX)) * width;
  const pz = ((z - minZ) / (maxZ - minZ)) * height;
  return { x: Math.max(0, Math.min(width, px)), y: Math.max(0, Math.min(height, pz)) };
}

function drawDot(ctx, x, y, color, size = 4) {
  ctx.fillStyle = color;
  ctx.beginPath();
  ctx.arc(x, y, size, 0, Math.PI * 2);
  ctx.fill();
}

function renderMap(data) {
  const canvas = document.getElementById("mapCanvas");
  const ctx = canvas.getContext("2d");
  const width = canvas.width;
  const height = canvas.height;
  ctx.clearRect(0, 0, width, height);

  ctx.fillStyle = "#0d141d";
  ctx.fillRect(0, 0, width, height);
  ctx.strokeStyle = "#243244";
  for (let i = 1; i < 6; i++) {
    const gx = (width / 6) * i;
    const gy = (height / 6) * i;
    ctx.beginPath();
    ctx.moveTo(gx, 0);
    ctx.lineTo(gx, height);
    ctx.stroke();
    ctx.beginPath();
    ctx.moveTo(0, gy);
    ctx.lineTo(width, gy);
    ctx.stroke();
  }

  const sites = data.hideouts || [];
  const actors = filterActors(data.actors || []);
  const activities = filterActivities(data.activities || []);

  sites.forEach((s) => {
    const p = mapProject(Number(s.x || 0), Number(s.z || 0), width, height);
    drawDot(ctx, p.x, p.y, s.destroyed ? "#6f7a8a" : "#5ea7ff", 3);
  });

  actors.forEach((a) => {
    const p = mapProject(Number(a.x || 0), Number(a.z || 0), width, height);
    const color = a.org === "rebel" ? "#ff5f5f" : a.org === "syndicate" ? "#d69cff" : "#9bd889";
    drawDot(ctx, p.x, p.y, color, a.cover_state === "OVERT" ? 5 : 4);
  });

  activities.forEach((a) => {
    const p = mapProject(Number(a.x || 0), Number(a.z || 0), width, height);
    drawDot(ctx, p.x, p.y, a.status === "active" ? "#ffd36d" : "#8bd3ff", 3);
  });
}

function refreshFilteredViews() {
  if (!latestData) return;
  renderActors(filterActors(latestData.actors));
  renderActivities(filterActivities(latestData.activities));
  renderMap(latestData);
}

function updateOrgFilter(data) {
  const sel = document.getElementById("orgFilter");
  const existing = sel.value || "all";
  const orgs = new Set(["all"]);
  (data.actors || []).forEach((a) => orgs.add(a.org));
  (data.hideouts || []).forEach((s) => orgs.add(s.org));
  sel.innerHTML = [...orgs]
    .map((org) => `<option value="${org}">${org === "all" ? "All" : org}</option>`)
    .join("");
  if ([...orgs].includes(existing)) sel.value = existing;
}

async function refresh() {
  try {
    setStatus("Refreshing...");
    const data = await fetchFullState();
    latestData = data;
    updateOrgFilter(data);
    document.getElementById("summary").textContent = JSON.stringify(
      {
        world_id: data.world_id,
        tick: data.tick,
        sim_time_minutes: data.sim_time_minutes,
        sim_mode: data.summary?.sim_mode,
        server_live: data.summary?.server_live,
        next_election_eta_minutes: data.next_election_eta_minutes,
        ruling_party: data.ruling_party,
        summary: data.summary,
      },
      null,
      2
    );
    renderKVTable("budgetsTable", data.budgets);
    renderKVTable("orgsTable", data.orgs);
    renderKVTable("policyTable", data.policy || {});
    renderKVTable("moodTable", data.civpop_mood || {});
    renderActors(filterActors(data.actors));
    renderActivities(filterActivities(data.activities));
    renderSites(data.hideouts);
    renderRelations(data.relations);
    renderCompanies(data.companies);
    renderLog(data.event_log);
    renderMap(data);
    setStatus(`Updated ${new Date().toLocaleTimeString()}`);
  } catch (err) {
    setStatus(`Refresh failed: ${err.message}`, true);
  }
}

function loadSavedToken() {
  const saved = localStorage.getItem("hob-worldsim-token");
  if (saved) {
    document.getElementById("token").value = saved;
  }
}

function wire() {
  loadSavedToken();
  document.getElementById("saveToken").addEventListener("click", () => {
    localStorage.setItem("hob-worldsim-token", document.getElementById("token").value.trim());
    setStatus("Token saved locally");
  });
  document.getElementById("refreshNow").addEventListener("click", () => refresh());
  document.getElementById("orgFilter").addEventListener("change", refreshFilteredViews);
  document.getElementById("activityFilter").addEventListener("change", refreshFilteredViews);
}

wire();
refresh();

let nextRefresh = Date.now() + 3000;
setInterval(() => {
  const sec = Number(document.getElementById("refresh").value || "3");
  const period = Math.max(1000, sec * 1000);
  if (Date.now() >= nextRefresh) {
    nextRefresh = Date.now() + period;
    refresh();
  }
}, 500);
