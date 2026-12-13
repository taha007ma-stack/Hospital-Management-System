let state = null;
let currentTab = "emergency";
let pickedPriority = 1;
let filterPriority = 0;
let latestFirst = false;
let toastHandle = null;

const $ = (id) => document.getElementById(id);

function safeText(val) {
  return String(val)
    .replace(/&/g, "&amp;")
    .replace(/</g, "&lt;")
    .replace(/>/g, "&gt;")
    .replace(/"/g, "&quot;");
}

function getInitials(name) {
  const parts = String(name).trim().split(/\s+/).filter(Boolean);
  if (!parts.length) return "?";
  if (parts.length === 1) return parts[0].slice(0, 2).toUpperCase();
  return (parts[0][0] + parts[parts.length - 1][0]).toUpperCase();
}

function updateClock() {
  const now = new Date();
  $("liveClock").textContent = now.toLocaleString([], {
    weekday: "short",
    month: "short",
    day: "numeric",
    hour: "2-digit",
    minute: "2-digit",
  });
}

function applyTheme(dark) {
  document.body.classList.toggle("dark", dark);
  $("iconMoon").classList.toggle("hidden", dark);
  $("iconSun").classList.toggle("hidden", !dark);
  localStorage.setItem("hospital-theme", dark ? "dark" : "light");
}

function notify(message, kind = "success") {
  const box = $("toast");
  box.textContent = message;
  box.className = `toast ${kind}`;
  clearTimeout(toastHandle);
  toastHandle = setTimeout(() => box.classList.add("hidden"), 3400);
}

async function refreshData() {
  try {
    const params = new URLSearchParams();
    if (latestFirst) params.set("reverse", "1");
    if (filterPriority > 0) params.set("priority", String(filterPriority));

    const res = await fetch(`/api/state?${params.toString()}`);
    state = await res.json();
    render();
  } catch {
    notify("Unable to connect to server.", "error");
  }
}

async function sendAction(endpoint, fields = {}) {
  try {
    const body = new URLSearchParams(fields);
    if (latestFirst) body.set("reverse", "1");
    if (filterPriority > 0) body.set("filterPriority", String(filterPriority));

    const res = await fetch(endpoint, {
      method: "POST",
      headers: { "Content-Type": "application/x-www-form-urlencoded" },
      body: body.toString(),
    });
    const data = await res.json();
    if (data.state) {
      state = data.state;
      render();
    }
    notify(data.message || "Updated", data.ok ? "success" : "error");
    return data.ok;
  } catch {
    notify("Action failed. Check if the server is running.", "error");
    return false;
  }
}

function setPriorityChoice(val) {
  pickedPriority = Number(val);
  document.querySelectorAll(".level-card").forEach((b) => {
    b.classList.toggle("selected", Number(b.dataset.val) === pickedPriority);
  });
}

function readIntakeForm() {
  return {
    id: $("patientId").value.trim(),
    name: $("patientName").value.trim(),
    age: $("patientAge").value.trim(),
    condition: $("patientCondition").value.trim(),
    priority: String(pickedPriority),
  };
}

function clearIntakeForm(nextId) {
  $("patientName").value = "";
  $("patientAge").value = "";
  $("patientCondition").value = "";
  if (nextId) $("patientId").value = nextId;
}

function render() {
  if (!state) return;
  const s = state.stats;
  const b = s.breakdown;

  $("statEmergency").textContent = s.emergencyCount;
  $("statRegistration").textContent = s.registrationCount;
  $("statTreated").textContent = s.treatedCount;
  $("statCancelled").textContent = s.cancelledCount;

  $("tabCountEmergency").textContent = s.emergencyCount;
  $("tabCountRegistration").textContent = s.registrationCount;
  $("tabCountHistory").textContent = s.treatedCount;
  $("tabCountCancelled").textContent = s.cancelledCount;

  $("cntCrit").textContent = b.critical;
  $("cntHigh").textContent = b.high;
  $("cntMed").textContent = b.medium;
  $("cntLow").textContent = b.low;

  if (!$("patientId").value) {
    $("patientId").value = s.nextSuggestedId;
  }

  renderSeverityMeter(b, s.emergencyCount);
  renderNextBanner(state.nextPatient);
  renderTable();
  renderActivity();
}

function renderSeverityMeter(b, total) {
  const bar = $("severityMeter");
  if (!total) {
    bar.innerHTML = "";
    return;
  }
  const pct = (n) => ((n / total) * 100).toFixed(1) + "%";
  bar.innerHTML = `
    ${b.critical ? `<div class="m-seg m-crit" style="width:${pct(b.critical)}" title="Critical: ${b.critical}"></div>` : ""}
    ${b.high ? `<div class="m-seg m-high" style="width:${pct(b.high)}" title="High: ${b.high}"></div>` : ""}
    ${b.medium ? `<div class="m-seg m-med" style="width:${pct(b.medium)}" title="Medium: ${b.medium}"></div>` : ""}
    ${b.low ? `<div class="m-seg m-low" style="width:${pct(b.low)}" title="Low: ${b.low}"></div>` : ""}
  `;
}

function renderNextBanner(next) {
  const banner = $("nextBanner");
  const info = $("nextBannerInfo");
  const action = $("nextBannerAction");

  if (!next) {
    banner.classList.remove("is-critical");
    info.innerHTML = `
      <div class="hero-clear-icon">
        <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2">
          <path d="M22 11.08V12a10 10 0 1 1-5.93-9.14" />
          <polyline points="22 4 12 14.01 9 11.01" />
        </svg>
      </div>
      <div>
        <div class="hero-eyebrow">WAITING ROOM STATUS</div>
        <div class="hero-title">All Clear — No Patients Waiting</div>
        <div class="hero-meta">Use the Patient Intake panel to admit an emergency or check-in visit.</div>
      </div>
    `;
    action.innerHTML = "";
    return;
  }

  const isCrit = next.priority === "Critical";
  banner.classList.toggle("is-critical", isCrit);
  info.innerHTML = `
    <div class="hero-avatar">${safeText(getInitials(next.name))}</div>
    <div>
      <div class="hero-eyebrow">${isCrit ? "URGENT — CRITICAL PATIENT NEXT" : "NEXT PATIENT FOR DOCTOR"}</div>
      <div class="hero-title">${safeText(next.name)} <span style="opacity:.7;font-weight:500;">#${next.id}</span></div>
      <div class="hero-meta">${safeText(next.condition)} &bull; Age ${next.age} &bull; <b>${safeText(next.priority)}</b> &bull; Arrived ${safeText(next.arrivalTime)}</div>
    </div>
  `;
  action.innerHTML = `<button class="btn btn-treat btn-lg" id="heroTreatBtn">Call &amp; Treat Now</button>`;
  $("heroTreatBtn").addEventListener("click", () => sendAction("/api/treat"));
}

function emptyRowHtml(cols, title, subtitle) {
  return `
    <tr>
      <td colspan="${cols}" class="empty-cell">
        <div class="empty-box">
          <div class="empty-ico">
            <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8">
              <path d="M16 21v-2a4 4 0 0 0-4-4H5a4 4 0 0 0-4 4v2" />
              <circle cx="8.5" cy="7" r="4" />
              <line x1="20" y1="8" x2="20" y2="14" />
              <line x1="23" y1="11" x2="17" y2="11" />
            </svg>
          </div>
          <div class="empty-title">${title}</div>
          <div class="empty-sub">${subtitle}</div>
        </div>
      </td>
    </tr>
  `;
}

function patientCellHtml(p) {
  return `
    <div class="patient-cell">
      <div class="avatar av-${safeText(p.priority)}">${safeText(getInitials(p.name))}</div>
      <div>
        <div class="p-name">${safeText(p.name)}</div>
        <div class="p-sub">ID #${p.id} &bull; Age ${p.age}</div>
      </div>
    </div>
  `;
}

function renderTable() {
  const toolbar = $("tabToolbar");
  const head = $("tableHead");
  const body = $("tableBody");

  if (currentTab === "emergency") {
    toolbar.innerHTML = `<button class="btn btn-treat btn-sm" id="treatBtn">Call &amp; Treat Next</button>`;
    $("treatBtn").addEventListener("click", () => sendAction("/api/treat"));

    head.innerHTML = `
      <tr>
        <th>Pos</th>
        <th>Patient</th>
        <th>Condition</th>
        <th>Severity</th>
        <th>Arrived</th>
        <th>Actions</th>
      </tr>
    `;

    const rows = state.emergencyQueue;
    if (!rows.length) {
      body.innerHTML = emptyRowHtml(6, "No patients waiting", "Admit a patient from the intake panel or clear severity filters.");
      return;
    }

    body.innerHTML = rows.map((p) => `
      <tr class="${p.priority === "Critical" ? "crit-row" : ""}">
        <td><span class="pos-badge ${p.position === 1 ? "first" : ""}">${p.position}</span></td>
        <td>${patientCellHtml(p)}</td>
        <td>${safeText(p.condition)}</td>
        <td><span class="sev-pill sev-${safeText(p.priority)}">${safeText(p.priority)}</span></td>
        <td class="time-txt">${safeText(p.arrivalTime)}</td>
        <td>
          <div class="action-row">
            <button class="btn btn-retriage" data-edit="${p.id}">Re-Triage</button>
            <button class="btn btn-remove" data-cancel="${p.id}">Cancel</button>
          </div>
        </td>
      </tr>
    `).join("");

    body.querySelectorAll("[data-cancel]").forEach((btn) => {
      btn.addEventListener("click", () => sendAction("/api/cancel", { id: btn.dataset.cancel }));
    });
    body.querySelectorAll("[data-edit]").forEach((btn) => {
      btn.addEventListener("click", () => {
        const patient = rows.find((item) => String(item.id) === btn.dataset.edit);
        if (patient) openEditModal(patient);
      });
    });
    return;
  }

  if (currentTab === "registration") {
    toolbar.innerHTML = `<button class="btn btn-primary btn-sm" id="moveRegBtn">Move Next to Emergency</button>`;
    $("moveRegBtn").addEventListener("click", () => sendAction("/api/registration/process"));

    head.innerHTML = `
      <tr>
        <th>Pos</th>
        <th>Patient</th>
        <th>Condition</th>
        <th>Severity</th>
        <th>Checked In</th>
      </tr>
    `;

    const rows = state.registrationQueue;
    if (!rows.length) {
      body.innerHTML = emptyRowHtml(5, "Registration desk is clear", "New check-in visits added to the desk will appear here.");
      return;
    }

    body.innerHTML = rows.map((p) => `
      <tr>
        <td><span class="pos-badge ${p.position === 1 ? "first" : ""}">${p.position}</span></td>
        <td>${patientCellHtml(p)}</td>
        <td>${safeText(p.condition)}</td>
        <td><span class="sev-pill sev-${safeText(p.priority)}">${safeText(p.priority)}</span></td>
        <td class="time-txt">${safeText(p.arrivalTime)}</td>
      </tr>
    `).join("");
    return;
  }

  if (currentTab === "history") {
    toolbar.innerHTML = `
      <button class="btn btn-ghost btn-sm" id="sortPrioBtn">Sort by Severity</button>
      <button class="btn btn-ghost btn-sm" id="sortArrivalBtn">Sort by Arrival</button>
      <button class="btn btn-subtle btn-sm" id="orderToggleBtn">${latestFirst ? "Latest First" : "Oldest First"}</button>
    `;
    $("sortPrioBtn").addEventListener("click", () => sendAction("/api/history/sort", { mode: "priority" }));
    $("sortArrivalBtn").addEventListener("click", () => sendAction("/api/history/sort", { mode: "arrival" }));
    $("orderToggleBtn").addEventListener("click", () => {
      latestFirst = !latestFirst;
      refreshData();
    });

    head.innerHTML = `
      <tr>
        <th>Patient</th>
        <th>Condition</th>
        <th>Severity</th>
        <th>Arrived</th>
      </tr>
    `;

    const rows = state.treatedHistory;
    if (!rows.length) {
      body.innerHTML = emptyRowHtml(4, "No treated records yet", "Patients called for treatment are automatically archived here.");
      return;
    }

    body.innerHTML = rows.map((p) => `
      <tr>
        <td>${patientCellHtml(p)}</td>
        <td>${safeText(p.condition)}</td>
        <td><span class="sev-pill sev-${safeText(p.priority)}">${safeText(p.priority)}</span></td>
        <td class="time-txt">${safeText(p.arrivalTime)}</td>
      </tr>
    `).join("");
    return;
  }

  toolbar.innerHTML = `<button class="btn btn-primary btn-sm" id="restoreBtn">Restore Last Cancelled</button>`;
  $("restoreBtn").addEventListener("click", () => sendAction("/api/undo"));

  head.innerHTML = `
    <tr>
      <th>Order</th>
      <th>Patient</th>
      <th>Condition</th>
      <th>Severity</th>
      <th>Arrived</th>
    </tr>
  `;

  const rows = state.cancelledList;
  if (!rows.length) {
    body.innerHTML = emptyRowHtml(5, "No cancelled visits", "Cancelled emergency patients can be restored from here anytime.");
    return;
  }

  body.innerHTML = rows.map((p, i) => `
    <tr>
      <td><span class="pos-badge ${i === 0 ? "first" : ""}">${i + 1}</span></td>
      <td>${patientCellHtml(p)}</td>
      <td>${safeText(p.condition)}</td>
      <td><span class="sev-pill sev-${safeText(p.priority)}">${safeText(p.priority)}</span></td>
      <td class="time-txt">${safeText(p.arrivalTime)}</td>
    </tr>
  `).join("");
}

function renderActivity() {
  const list = $("activityList");
  const entries = state.activityLog || [];
  if (!entries.length) {
    list.innerHTML = `<li class="tl-empty">Updates will appear here as patients are admitted, treated, or updated.</li>`;
    return;
  }
  list.innerHTML = entries.map((line) => {
    let dotType = "";
    if (line.includes("Treated")) dotType = "treated";
    else if (line.includes("Cancelled")) dotType = "cancelled";
    else if (line.includes("Re-triaged")) dotType = "retriage";
    return `<li><span class="tl-dot ${dotType}"></span><span>${safeText(line)}</span></li>`;
  }).join("");
}

function setTab(tab) {
  currentTab = tab;
  document.querySelectorAll(".tab").forEach((b) => {
    b.classList.toggle("active", b.dataset.tab === tab);
  });
  document.querySelectorAll(".kpi-tile").forEach((c) => {
    c.classList.toggle("active", c.dataset.jump === tab);
  });
  renderTable();
}

function openEditModal(patient) {
  $("editPatientId").value = patient.id;
  $("editPatientSubtitle").textContent = `${patient.name} (#${patient.id}) — Age ${patient.age}`;
  $("editCondition").value = patient.condition;
  $("editPriority").value = String(patient.priorityRank);
  $("editModal").classList.remove("hidden");
}

function closeEditModal() {
  $("editModal").classList.add("hidden");
}

document.querySelectorAll(".level-card").forEach((btn) => {
  btn.addEventListener("click", () => setPriorityChoice(btn.dataset.val));
});

document.querySelectorAll(".preset").forEach((btn) => {
  btn.addEventListener("click", () => {
    $("patientCondition").value = btn.dataset.cond;
    setPriorityChoice(btn.dataset.lvl);
  });
});

document.querySelectorAll(".pill").forEach((chip) => {
  chip.addEventListener("click", () => {
    filterPriority = Number(chip.dataset.prio);
    document.querySelectorAll(".pill").forEach((c) => c.classList.remove("active"));
    chip.classList.add("active");
    refreshData();
  });
});

document.querySelectorAll(".tab").forEach((b) => {
  b.addEventListener("click", () => setTab(b.dataset.tab));
});

document.querySelectorAll(".kpi-tile").forEach((c) => {
  c.addEventListener("click", () => setTab(c.dataset.jump));
});

$("patientForm").addEventListener("submit", async (e) => {
  e.preventDefault();
  const ok = await sendAction("/api/emergency", readIntakeForm());
  if (ok && state) {
    clearIntakeForm(state.stats.nextSuggestedId);
    setTab("emergency");
  }
});

$("addRegBtn").addEventListener("click", async () => {
  if (!$("patientForm").reportValidity()) return;
  const ok = await sendAction("/api/registration", readIntakeForm());
  if (ok && state) {
    clearIntakeForm(state.stats.nextSuggestedId);
    setTab("registration");
  }
});

$("themeToggle").addEventListener("click", () => {
  applyTheme(!document.body.classList.contains("dark"));
});

$("closeModalBtn").addEventListener("click", closeEditModal);
$("cancelModalBtn").addEventListener("click", closeEditModal);
$("editModal").addEventListener("click", (e) => {
  if (e.target === $("editModal")) closeEditModal();
});

$("editForm").addEventListener("submit", async (e) => {
  e.preventDefault();
  const ok = await sendAction("/api/update", {
    id: $("editPatientId").value,
    condition: $("editCondition").value.trim(),
    priority: $("editPriority").value,
  });
  if (ok) closeEditModal();
});

applyTheme(localStorage.getItem("hospital-theme") === "dark");
updateClock();
setInterval(updateClock, 30000);
refreshData();
