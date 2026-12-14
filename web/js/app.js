const App = {
  page: document.body.dataset.page || "overview",
  state: null,
  filterPriority: 0,
  searchQuery: "",
  latestFirst: false,
  queueView: localStorage.getItem("hospital-queue-view") || "table",
  pickedLevel: 1,

  init() {
    this.mountSidebar();
    this.applyTheme(localStorage.getItem("hospital-theme") === "dark");
    this.startClock();
    this.bindModal();
    this.bindPageEvents();
    this.load();
  },

  mountSidebar() {
    const sidebar = document.getElementById("sidebar");
    if (!sidebar) return;

    const nav = [
      { id: "overview", href: "/", label: "Overview", icon: `<rect x="3" y="3" width="7" height="7" rx="1.5"/><rect x="14" y="3" width="7" height="7" rx="1.5"/><rect x="3" y="14" width="7" height="7" rx="1.5"/><rect x="14" y="14" width="7" height="7" rx="1.5"/>` },
      { id: "queue", href: "/queue", label: "Emergency Queue", badgeId: "navEmergency", icon: `<path d="M22 12h-4l-3 9L9 3l-3 9H2"/>` },
      { id: "registration", href: "/registration", label: "Registration Desk", badgeId: "navRegistration", icon: `<path d="M16 4h2a2 2 0 0 1 2 2v14a2 2 0 0 1-2 2H6a2 2 0 0 1-2-2V6a2 2 0 0 1 2-2h2"/><rect x="8" y="2" width="8" height="4" rx="1"/>` },
      { id: "history", href: "/history", label: "Treated History", badgeId: "navHistory", icon: `<path d="M22 11.08V12a10 10 0 1 1-5.93-9.14"/><polyline points="22 4 12 14.01 9 11.01"/>` },
      { id: "cancelled", href: "/cancelled", label: "Cancelled Visits", badgeId: "navCancelled", icon: `<polyline points="1 4 1 10 7 10"/><path d="M3.51 15a9 9 0 1 0 2.13-9.36L1 10"/>` },
      { id: "doctors", href: "/doctors", label: "On-Duty Doctors", badgeId: "navDoctors", icon: `<path d="M20 21v-2a4 4 0 0 0-4-4H8a4 4 0 0 0-4 4v2"/><circle cx="12" cy="7" r="4"/>` },
    ];

    sidebar.innerHTML = `
      <a href="/" class="sb-brand">
        <div class="sb-logo">
          <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.5" stroke-linecap="round">
            <path d="M12 5v14M5 12h14"/>
          </svg>
        </div>
        <div>
          <div class="sb-title">Smart Hospital</div>
          <div class="sb-sub">Emergency Triage</div>
        </div>
      </a>

      <div class="sb-cta">
        <a href="/admit" class="btn btn-primary btn-full ${this.page === "admit" ? "active-cta" : ""}">
          <svg class="ico" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.3">
            <line x1="12" y1="5" x2="12" y2="19"/><line x1="5" y1="12" x2="19" y2="12"/>
          </svg>
          Admit Patient
        </a>
      </div>

      <nav class="sb-nav">
        <div class="sb-section">Department</div>
        ${nav.map((item) => `
          <a href="${item.href}" class="nav-item ${this.page === item.id ? "active" : ""}">
            <span class="nav-item-left">
              <svg class="ico" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round">${item.icon}</svg>
              <span>${item.label}</span>
            </span>
            ${item.badgeId ? `<span class="nav-badge" id="${item.badgeId}">0</span>` : ""}
          </a>
        `).join("")}

        <div class="sb-section">Reports</div>
        <a href="/api/export" class="nav-item" download>
          <span class="nav-item-left">
            <svg class="ico" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2">
              <path d="M21 15v4a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2v-4"/>
              <polyline points="7 10 12 15 17 10"/><line x1="12" y1="15" x2="12" y2="3"/>
            </svg>
            <span>Export CSV Report</span>
          </span>
        </a>
      </nav>

      <div class="sb-footer">
        <div class="sb-status">
          <span class="status-live"><span class="status-dot"></span> Dept. Online</span>
          <span id="sbTime">--:--</span>
        </div>
        <button type="button" id="themeToggle" class="theme-btn">
          <span id="themeLabel">Dark Mode</span>
          <svg class="ico" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2">
            <path d="M21 12.79A9 9 0 1 1 11.21 3 7 7 0 0 0 21 12.79z"/>
          </svg>
        </button>
      </div>
    `;

    document.getElementById("themeToggle")?.addEventListener("click", () => {
      this.applyTheme(!document.body.classList.contains("dark"));
    });

    const toggle = document.getElementById("mobileMenuBtn");
    const backdrop = document.getElementById("sbBackdrop");
    if (toggle && backdrop) {
      toggle.addEventListener("click", () => {
        sidebar.classList.toggle("open");
        backdrop.classList.toggle("open");
      });
      backdrop.addEventListener("click", () => {
        sidebar.classList.remove("open");
        backdrop.classList.remove("open");
      });
    }
  },

  applyTheme(dark) {
    document.body.classList.toggle("dark", dark);
    const label = document.getElementById("themeLabel");
    if (label) label.textContent = dark ? "Light Mode" : "Dark Mode";
    localStorage.setItem("hospital-theme", dark ? "dark" : "light");
  },

  startClock() {
    const tick = () => {
      const now = new Date();
      const short = now.toLocaleTimeString([], { hour: "2-digit", minute: "2-digit" });
      const full = now.toLocaleString([], {
        weekday: "short", month: "short", day: "numeric",
        hour: "2-digit", minute: "2-digit",
      });
      const sb = document.getElementById("sbTime");
      const hc = document.getElementById("liveClock");
      if (sb) sb.textContent = short;
      if (hc) hc.textContent = full;
    };
    tick();
    setInterval(tick, 30000);
  },

  async load() {
    try {
      this.state = await HospitalAPI.getState({
        reverse: this.latestFirst,
        priority: this.filterPriority,
        q: this.searchQuery,
      });
      this.syncSidebarBadges();
      this.renderPage();
    } catch {
      showToast("Unable to connect to hospital server.", "error");
    }
  },

  async action(endpoint, fields = {}) {
    try {
      const data = await HospitalAPI.post(endpoint, fields, {
        reverse: this.latestFirst,
        priority: this.filterPriority,
        q: this.searchQuery,
      });
      if (data.state) {
        this.state = data.state;
        this.syncSidebarBadges();
        this.renderPage();
      }
      showToast(data.message || "Done", data.ok ? "success" : "error");
      return data.ok;
    } catch {
      showToast("Request failed. Make sure the server is running.", "error");
      return false;
    }
  },

  syncSidebarBadges() {
    if (!this.state) return;
    const s = this.state.stats;
    const setBadge = (id, count, isAlert = false) => {
      const el = document.getElementById(id);
      if (!el) return;
      el.textContent = count;
      el.classList.toggle("alert", isAlert && count > 0);
    };
    setBadge("navEmergency", s.emergencyCount, s.breakdown.critical > 0);
    setBadge("navRegistration", s.registrationCount);
    setBadge("navHistory", s.treatedCount);
    setBadge("navCancelled", s.cancelledCount);
    setBadge("navDoctors", s.doctorCount);
  },

  bindModal() {
    const modal = document.getElementById("editModal");
    if (!modal) return;

    const close = () => modal.classList.add("hidden");
    document.getElementById("closeModalBtn")?.addEventListener("click", close);
    document.getElementById("cancelModalBtn")?.addEventListener("click", close);
    modal.addEventListener("click", (e) => {
      if (e.target === modal) close();
    });
    document.addEventListener("keydown", (e) => {
      if (e.key === "Escape") close();
    });

    document.getElementById("editForm")?.addEventListener("submit", async (e) => {
      e.preventDefault();
      const ok = await this.action("/api/update", {
        id: document.getElementById("editPatientId").value,
        condition: document.getElementById("editCondition").value.trim(),
        priority: document.getElementById("editPriority").value,
      });
      if (ok) close();
    });
  },

  openEditModal(patient) {
    const modal = document.getElementById("editModal");
    if (!modal) return;
    document.getElementById("editPatientId").value = patient.id;
    document.getElementById("editPatientSubtitle").textContent = `${patient.name} (#${patient.id}) — Age ${patient.age}`;
    document.getElementById("editCondition").value = patient.condition;
    document.getElementById("editPriority").value = String(patient.priorityRank);
    modal.classList.remove("hidden");
  },

  bindPageEvents() {
    // Queue filters & view toggle
    document.querySelectorAll("[data-prio]").forEach((btn) => {
      btn.addEventListener("click", () => {
        this.filterPriority = Number(btn.dataset.prio);
        document.querySelectorAll("[data-prio]").forEach((b) => b.classList.remove("active"));
        btn.classList.add("active");
        this.load();
      });
    });

    document.querySelectorAll("[data-view]").forEach((btn) => {
      btn.classList.toggle("active", btn.dataset.view === this.queueView);
      btn.addEventListener("click", () => {
        this.queueView = btn.dataset.view;
        localStorage.setItem("hospital-queue-view", this.queueView);
        document.querySelectorAll("[data-view]").forEach((b) => {
          b.classList.toggle("active", b.dataset.view === this.queueView);
        });
        this.renderQueue();
      });
    });

    document.getElementById("treatNextBtn")?.addEventListener("click", () => {
      this.action("/api/treat");
    });

    document.getElementById("processRegBtn")?.addEventListener("click", () => {
      this.action("/api/registration/process");
    });

    document.getElementById("sortPrioBtn")?.addEventListener("click", () => {
      this.action("/api/history/sort", { mode: "priority" });
    });

    document.getElementById("sortArrivalBtn")?.addEventListener("click", () => {
      this.action("/api/history/sort", { mode: "arrival" });
    });

    document.getElementById("toggleOrderBtn")?.addEventListener("click", () => {
      this.latestFirst = !this.latestFirst;
      const btn = document.getElementById("toggleOrderBtn");
      if (btn) btn.textContent = this.latestFirst ? "Order: Latest First" : "Order: Oldest First";
      this.load();
    });

    document.getElementById("printBtn")?.addEventListener("click", () => window.print());

    document.getElementById("restoreLastBtn")?.addEventListener("click", () => {
      this.action("/api/undo");
    });

    const searchInput = document.getElementById("pageSearch");
    const clearBtn = document.getElementById("clearPageSearch");
    if (searchInput) {
      searchInput.addEventListener("input", (e) => {
        this.searchQuery = e.target.value;
        clearBtn?.classList.toggle("hidden", !this.searchQuery.trim());
        this.load();
      });
      clearBtn?.addEventListener("click", () => {
        this.searchQuery = "";
        searchInput.value = "";
        clearBtn.classList.add("hidden");
        this.load();
      });
    }

    document.getElementById("rotateDoctorBtn")?.addEventListener("click", () => {
      this.action("/api/doctors/rotate");
    });

    const docForm = document.getElementById("doctorForm");
    if (docForm) {
      docForm.addEventListener("submit", async (e) => {
        e.preventDefault();
        const ok = await this.action("/api/doctors/add", {
          id: document.getElementById("docId").value.trim(),
          name: document.getElementById("docName").value.trim(),
          specialty: document.getElementById("docSpecialty").value.trim(),
          shift: document.getElementById("docShift").value,
        });
        if (ok) {
          document.getElementById("docName").value = "";
          document.getElementById("docSpecialty").value = "";
          if (this.state) document.getElementById("docId").value = this.state.stats.nextDoctorId;
        }
      });
    }

    // Admit page form & live slip preview
    if (this.page === "admit") {
      this.bindAdmitForm();
    }
  },

  bindAdmitForm() {
    const form = document.getElementById("admitForm");
    if (!form) return;

    const setLevel = (val) => {
      this.pickedLevel = Number(val);
      document.querySelectorAll(".t-level").forEach((b) => {
        b.classList.toggle("selected", Number(b.dataset.val) === this.pickedLevel);
      });
      this.updateSlipPreview();
    };

    document.querySelectorAll(".t-level").forEach((b) => {
      b.addEventListener("click", () => setLevel(b.dataset.val));
    });

    document.querySelectorAll(".preset-btn").forEach((b) => {
      b.addEventListener("click", () => {
        document.getElementById("patientCondition").value = b.dataset.cond;
        setLevel(b.dataset.lvl);
      });
    });

    ["patientId", "patientName", "patientAge", "patientCondition"].forEach((id) => {
      document.getElementById(id)?.addEventListener("input", () => this.updateSlipPreview());
    });

    const readFields = () => ({
      id: document.getElementById("patientId").value.trim(),
      name: document.getElementById("patientName").value.trim(),
      age: document.getElementById("patientAge").value.trim(),
      condition: document.getElementById("patientCondition").value.trim(),
      priority: String(this.pickedLevel),
    });

    const resetAfterSubmit = () => {
      document.getElementById("patientName").value = "";
      document.getElementById("patientAge").value = "";
      document.getElementById("patientCondition").value = "";
      if (this.state) {
        document.getElementById("patientId").value = this.state.stats.nextSuggestedId;
      }
      this.updateSlipPreview();
    };

    form.addEventListener("submit", async (e) => {
      e.preventDefault();
      const ok = await this.action("/api/emergency", readFields());
      if (ok) resetAfterSubmit();
    });

    document.getElementById("admitRegBtn")?.addEventListener("click", async () => {
      if (!form.reportValidity()) return;
      const ok = await this.action("/api/registration", readFields());
      if (ok) resetAfterSubmit();
    });
  },

  updateSlipPreview() {
    const levelNames = { 1: "Critical — Immediate", 2: "High — Urgent", 3: "Medium — Moderate", 4: "Low — Minor" };
    const id = document.getElementById("patientId")?.value.trim() || "---";
    const name = document.getElementById("patientName")?.value.trim() || "Patient Name";
    const age = document.getElementById("patientAge")?.value.trim();
    const cond = document.getElementById("patientCondition")?.value.trim() || "Not specified yet";

    const banner = document.getElementById("slipBanner");
    if (banner) banner.className = `slip-banner lv-${this.pickedLevel}`;

    const setText = (elId, txt) => {
      const el = document.getElementById(elId);
      if (el) el.textContent = txt;
    };
    setText("slipLevel", levelNames[this.pickedLevel]);
    setText("slipId", `#${id}`);
    setText("slipName", name);
    setText("slipAge", age ? `${age} yrs` : "--");
    setText("slipCondition", cond);
  },

  renderPage() {
    if (!this.state) return;
    if (this.page === "overview") this.renderOverview();
    else if (this.page === "queue") this.renderQueue();
    else if (this.page === "admit") this.renderAdmit();
    else if (this.page === "registration") this.renderRegistration();
    else if (this.page === "history") this.renderHistory();
    else if (this.page === "cancelled") this.renderCancelled();
    else if (this.page === "doctors") this.renderDoctors();
  },

  renderOverview() {
    const s = this.state.stats;
    document.getElementById("statEmergency").textContent = s.emergencyCount;
    document.getElementById("statRegistration").textContent = s.registrationCount;
    document.getElementById("statTreated").textContent = s.treatedCount;
    document.getElementById("statCancelled").textContent = s.cancelledCount;

    // Spotlight
    const spot = document.getElementById("nextSpotlight");
    const next = this.state.nextPatient;
    if (!next) {
      spot.classList.remove("urgent");
      spot.innerHTML = `
        <div>
          <div class="spot-eyebrow">Waiting Room Status</div>
          <div class="spot-main" style="margin-top:12px;">
            <div class="spot-avatar" style="background:rgba(16,185,129,0.2);color:#34d399;">✓</div>
            <div>
              <div class="spot-name">All Clear — No Patients Waiting</div>
              <div class="spot-meta">Emergency queue is currently empty. Ready for new admissions.</div>
            </div>
          </div>
        </div>
        <div class="spot-actions">
          <a href="/admit" class="btn btn-primary">+ Admit New Patient</a>
          <a href="/registration" class="btn btn-outline" style="background:rgba(255,255,255,0.08);color:#fff;border-color:rgba(255,255,255,0.16);">View Registration Desk</a>
        </div>
      `;
    } else {
      const isCrit = next.priority === "Critical";
      spot.classList.toggle("urgent", isCrit);
      spot.innerHTML = `
        <div>
          <div class="spot-eyebrow">${isCrit ? "URGENT ALERT — CRITICAL PATIENT NEXT" : "NEXT PATIENT FOR DOCTOR"}</div>
          <div class="spot-main" style="margin-top:12px;">
            <div class="spot-avatar">${esc(initialsOf(next.name))}</div>
            <div>
              <div class="spot-name">${esc(next.name)} <span style="opacity:.7;font-weight:500;font-size:1rem;">#${next.id}</span></div>
              <div class="spot-meta">${esc(next.condition)} &bull; Age ${next.age} &bull; <b>${esc(next.priority)}</b> &bull; Arrived ${esc(next.arrivalTime)}</div>
            </div>
          </div>
        </div>
        <div class="spot-actions">
          <button class="btn btn-success btn-lg" id="spotTreatBtn">Call &amp; Treat Now</button>
          <a href="/queue" class="btn btn-outline" style="background:rgba(255,255,255,0.1);color:#fff;border-color:rgba(255,255,255,0.2);">Open Full Queue</a>
        </div>
      `;
      document.getElementById("spotTreatBtn")?.addEventListener("click", () => this.action("/api/treat"));
    }

    // Donut chart
    this.renderDonut(s.breakdown, s.emergencyCount);

    // Top waiting preview (max 5)
    const tbody = document.getElementById("overviewQueueBody");
    const topRows = this.state.emergencyQueue.slice(0, 5);
    if (!topRows.length) {
      tbody.innerHTML = `<tr><td colspan="4">${this.emptyBlock("No waiting patients", "Admitted patients will appear here ordered by urgency.", "/admit", "Admit Patient")}</td></tr>`;
    } else {
      tbody.innerHTML = topRows.map((p) => `
        <tr class="${p.priority === "Critical" ? "crit-row" : ""}">
          <td><span class="pos-num ${p.position === 1 ? "first" : ""}">${p.position}</span></td>
          <td>${this.patientCell(p)}</td>
          <td>${esc(p.condition)}</td>
          <td><span class="sev-badge sev-${esc(p.priority)}">${esc(p.priority)}</span></td>
        </tr>
      `).join("");
    }

    // Recent Activity
    const feed = document.getElementById("overviewActivity");
    const logs = this.state.activityLog || [];
    if (!logs.length) {
      feed.innerHTML = `<li class="feed-empty">Department updates will appear here in real time.</li>`;
    } else {
      feed.innerHTML = logs.slice(0, 10).map((line) => {
        let cls = "";
        if (line.includes("Treated")) cls = "treated";
        else if (line.includes("Cancelled")) cls = "cancelled";
        else if (line.includes("Re-triaged")) cls = "retriage";
        return `<li><span class="feed-dot ${cls}"></span><span>${esc(line)}</span></li>`;
      }).join("");
    }
  },

  renderDonut(b, total) {
    const svg = document.getElementById("donutSvg");
    const totalEl = document.getElementById("donutTotal");
    if (!svg || !totalEl) return;
    totalEl.textContent = total;

    document.getElementById("lgCrit").textContent = b.critical;
    document.getElementById("lgHigh").textContent = b.high;
    document.getElementById("lgMed").textContent = b.medium;
    document.getElementById("lgLow").textContent = b.low;

    const r = 50;
    const c = 2 * Math.PI * r;
    const track = `<circle cx="66" cy="66" r="${r}" fill="none" stroke="var(--border)" stroke-width="14"/>`;

    if (!total) {
      svg.innerHTML = track;
      return;
    }

    const segs = [
      { val: b.critical, color: "#dc2626" },
      { val: b.high, color: "#ea580c" },
      { val: b.medium, color: "#d97706" },
      { val: b.low, color: "#059669" },
    ];

    let offset = 0;
    const rings = segs.filter((s) => s.val > 0).map((s) => {
      const len = (s.val / total) * c;
      const out = `<circle cx="66" cy="66" r="${r}" fill="none" stroke="${s.color}" stroke-width="14" stroke-dasharray="${len.toFixed(2)} ${(c - len).toFixed(2)}" stroke-dashoffset="${(-offset).toFixed(2)}"/>`;
      offset += len;
      return out;
    }).join("");

    svg.innerHTML = track + rings;
  },

  renderQueue() {
    const b = this.state.stats.breakdown;
    document.getElementById("cntCrit").textContent = b.critical;
    document.getElementById("cntHigh").textContent = b.high;
    document.getElementById("cntMed").textContent = b.medium;
    document.getElementById("cntLow").textContent = b.low;

    const rows = this.state.emergencyQueue;
    const tableWrap = document.getElementById("queueTableWrap");
    const cardsWrap = document.getElementById("queueCardsWrap");
    const tbody = document.getElementById("queueBody");

    const isCards = this.queueView === "cards";
    tableWrap.classList.toggle("hidden", isCards);
    cardsWrap.classList.toggle("hidden", !isCards);

    if (!rows.length) {
      if (isCards) {
        cardsWrap.innerHTML = `<div class="card" style="grid-column:1/-1;">${this.emptyBlock("No patients in Emergency Queue", "Admit a new patient or clear active severity filters.", "/admit", "Admit Patient")}</div>`;
      } else {
        tbody.innerHTML = `<tr><td colspan="6">${this.emptyBlock("No patients in Emergency Queue", "Admit a new patient or clear active severity filters.", "/admit", "Admit Patient")}</td></tr>`;
      }
      return;
    }

    if (isCards) {
      cardsWrap.innerHTML = rows.map((p) => `
        <div class="p-card pc-${esc(p.priority)}">
          <div class="p-card-top">
            ${this.patientCell(p)}
            <span class="sev-badge sev-${esc(p.priority)}">${esc(p.priority)}</span>
          </div>
          <div class="p-card-cond">${esc(p.condition)}</div>
          <div class="p-card-foot">
            <span class="time-txt">Queue #${p.position} &bull; ${esc(p.arrivalTime)}</span>
            <div class="row-btns">
              <button class="btn btn-edit" data-edit="${p.id}">Re-Triage</button>
              <button class="btn btn-danger" data-cancel="${p.id}">Cancel</button>
            </div>
          </div>
        </div>
      `).join("");
    } else {
      tbody.innerHTML = rows.map((p) => `
        <tr class="${p.priority === "Critical" ? "crit-row" : ""}">
          <td><span class="pos-num ${p.position === 1 ? "first" : ""}">${p.position}</span></td>
          <td>${this.patientCell(p)}</td>
          <td>${esc(p.condition)}</td>
          <td><span class="sev-badge sev-${esc(p.priority)}">${esc(p.priority)}</span></td>
          <td class="time-txt">${esc(p.arrivalTime)}</td>
          <td>
            <div class="row-btns">
              <button class="btn btn-edit" data-edit="${p.id}">Re-Triage</button>
              <button class="btn btn-danger" data-cancel="${p.id}">Cancel</button>
            </div>
          </td>
        </tr>
      `).join("");
    }

    const scope = isCards ? cardsWrap : tbody;
    scope.querySelectorAll("[data-cancel]").forEach((btn) => {
      btn.addEventListener("click", () => this.action("/api/cancel", { id: btn.dataset.cancel }));
    });
    scope.querySelectorAll("[data-edit]").forEach((btn) => {
      btn.addEventListener("click", () => {
        const p = rows.find((item) => String(item.id) === btn.dataset.edit);
        if (p) this.openEditModal(p);
      });
    });
  },

  renderAdmit() {
    const idInput = document.getElementById("patientId");
    if (idInput && !idInput.value) {
      idInput.value = this.state.stats.nextSuggestedId;
    }
    this.updateSlipPreview();
  },

  renderRegistration() {
    const rows = this.state.registrationQueue;
    const nextText = document.getElementById("regNextText");
    const tbody = document.getElementById("regBody");

    if (nextText) {
      nextText.textContent = rows.length
        ? `Next for triage intake: ${rows[0].name} (#${rows[0].id}) — ${rows[0].condition}`
        : "No patients currently waiting at the check-in desk.";
    }

    if (!rows.length) {
      tbody.innerHTML = `<tr><td colspan="5">${this.emptyBlock("Registration desk is clear", "Add routine check-in patients from the Admit Patient page.", "/admit", "Check In Patient")}</td></tr>`;
      return;
    }

    tbody.innerHTML = rows.map((p) => `
      <tr>
        <td><span class="pos-num ${p.position === 1 ? "first" : ""}">${p.position}</span></td>
        <td>${this.patientCell(p)}</td>
        <td>${esc(p.condition)}</td>
        <td><span class="sev-badge sev-${esc(p.priority)}">${esc(p.priority)}</span></td>
        <td class="time-txt">${esc(p.arrivalTime)}</td>
      </tr>
    `).join("");
  },

  renderHistory() {
    const rows = this.state.treatedHistory;
    const tbody = document.getElementById("historyBody");
    const countLabel = document.getElementById("historyTotalLabel");
    if (countLabel) countLabel.textContent = `${rows.length} record${rows.length === 1 ? "" : "s"}`;

    if (!rows.length) {
      tbody.innerHTML = `<tr><td colspan="4">${this.emptyBlock("No treated records yet", "Patients treated from the Emergency Queue are automatically archived here.", "/queue", "Go to Emergency Queue")}</td></tr>`;
      return;
    }

    tbody.innerHTML = rows.map((p) => `
      <tr>
        <td>${this.patientCell(p)}</td>
        <td>${esc(p.condition)}</td>
        <td><span class="sev-badge sev-${esc(p.priority)}">${esc(p.priority)}</span></td>
        <td class="time-txt">${esc(p.arrivalTime)}</td>
      </tr>
    `).join("");
  },

  renderCancelled() {
    const rows = this.state.cancelledList;
    const nextText = document.getElementById("cancelNextText");
    const tbody = document.getElementById("cancelledBody");

    if (nextText) {
      nextText.textContent = rows.length
        ? `Ready to restore next: ${rows[0].name} (#${rows[0].id}) — ${rows[0].priority} priority`
        : "No cancelled visits available to restore.";
    }

    if (!rows.length) {
      tbody.innerHTML = `<tr><td colspan="5">${this.emptyBlock("No cancelled visits", "If an emergency visit is cancelled, you can recover it here anytime.")}</td></tr>`;
      return;
    }

    tbody.innerHTML = rows.map((p, idx) => `
      <tr>
        <td><span class="pos-num ${idx === 0 ? "first" : ""}">${idx + 1}</span></td>
        <td>${this.patientCell(p)}</td>
        <td>${esc(p.condition)}</td>
        <td><span class="sev-badge sev-${esc(p.priority)}">${esc(p.priority)}</span></td>
        <td class="time-txt">${esc(p.arrivalTime)}</td>
      </tr>
    `).join("");
  },

  renderDoctors() {
    const docs = this.state.doctors || [];
    const cur = this.state.currentDoctor;
    const docIdInput = document.getElementById("docId");
    if (docIdInput && !docIdInput.value) {
      docIdInput.value = this.state.stats.nextDoctorId;
    }

    const title = document.getElementById("curDocTitle");
    const sub = document.getElementById("curDocSub");
    const total = document.getElementById("docTotalLabel");
    const tbody = document.getElementById("doctorsBody");

    if (total) total.textContent = `${docs.length} doctor${docs.length === 1 ? "" : "s"}`;

    if (cur) {
      if (title) title.textContent = `Currently On Duty: ${cur.name} (#${cur.id})`;
      if (sub) sub.textContent = `${cur.specialty} • ${cur.shift} Shift • ${cur.treatedCount} patients treated`;
    } else {
      if (title) title.textContent = "No Doctor Currently On Duty";
      if (sub) sub.textContent = "Add a doctor to start the shift rotation.";
    }

    if (!docs.length) {
      tbody.innerHTML = `<tr><td colspan="6">${this.emptyBlock("No doctors in roster", "Add an emergency physician using the form on the right.")}</td></tr>`;
      return;
    }

    tbody.innerHTML = docs.map((d) => `
      <tr>
        <td>
          <div class="patient-cell">
            <div class="avatar ${d.onDuty ? "av-Low" : "av-Medium"}">${esc(initialsOf(d.name.replace(/^Dr\.\s*/i, "")))}</div>
            <div>
              <div class="p-name">${esc(d.name)}</div>
              <div class="p-meta">ID #${d.id}</div>
            </div>
          </div>
        </td>
        <td>${esc(d.specialty)}</td>
        <td>${esc(d.shift)}</td>
        <td><strong>${d.treatedCount}</strong></td>
        <td><span class="sev-badge ${d.onDuty ? "sev-Low" : "sev-Medium"}">${d.onDuty ? "On Duty" : "Up Next"}</span></td>
        <td><button class="btn btn-danger" data-remove-doc="${d.id}">Remove</button></td>
      </tr>
    `).join("");

    tbody.querySelectorAll("[data-remove-doc]").forEach((btn) => {
      btn.addEventListener("click", () => this.action("/api/doctors/remove", { id: btn.dataset.removeDoc }));
    });
  },

  patientCell(p) {
    return `
      <div class="patient-cell">
        <div class="avatar av-${esc(p.priority)}">${esc(initialsOf(p.name))}</div>
        <div>
          <div class="p-name">${esc(p.name)}</div>
          <div class="p-meta">ID #${p.id} &bull; Age ${p.age}</div>
        </div>
      </div>
    `;
  },

  emptyBlock(title, desc, href = "", cta = "") {
    return `
      <div class="empty-state">
        <div class="empty-icon">
          <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8">
            <path d="M16 21v-2a4 4 0 0 0-4-4H5a4 4 0 0 0-4 4v2"/>
            <circle cx="8.5" cy="7" r="4"/>
            <line x1="20" y1="8" x2="20" y2="14"/><line x1="23" y1="11" x2="17" y2="11"/>
          </svg>
        </div>
        <div class="empty-title">${title}</div>
        <div class="empty-desc">${desc}</div>
        ${href ? `<a href="${href}" class="btn btn-primary btn-sm">${cta}</a>` : ""}
      </div>
    `;
  },
};

document.addEventListener("DOMContentLoaded", () => App.init());
