const HospitalAPI = {
  async getState({ reverse = false, priority = 0, q = "" } = {}) {
    const params = new URLSearchParams();
    if (reverse) params.set("reverse", "1");
    if (priority > 0) params.set("priority", String(priority));
    if (q.trim()) params.set("q", q.trim());

    const res = await fetch(`/api/state?${params.toString()}`);
    if (!res.ok) throw new Error("Server error");
    return res.json();
  },

  async post(endpoint, fields = {}, { reverse = false, priority = 0, q = "" } = {}) {
    const body = new URLSearchParams(fields);
    if (reverse) body.set("reverse", "1");
    if (priority > 0) body.set("filterPriority", String(priority));
    if (q.trim()) body.set("q", q.trim());

    const res = await fetch(endpoint, {
      method: "POST",
      headers: { "Content-Type": "application/x-www-form-urlencoded" },
      body: body.toString(),
    });
    if (!res.ok) throw new Error("Request failed");
    return res.json();
  },
};

function esc(val) {
  return String(val ?? "")
    .replace(/&/g, "&amp;")
    .replace(/</g, "&lt;")
    .replace(/>/g, "&gt;")
    .replace(/"/g, "&quot;");
}

function initialsOf(name) {
  const parts = String(name || "").trim().split(/\s+/).filter(Boolean);
  if (!parts.length) return "?";
  if (parts.length === 1) return parts[0].slice(0, 2).toUpperCase();
  return (parts[0][0] + parts[parts.length - 1][0]).toUpperCase();
}

let _toastTimer = null;
function showToast(message, type = "success", onUndo = null) {
  const el = document.getElementById("toast");
  if (!el) return;
  el.innerHTML = "";
  const msgSpan = document.createElement("span");
  msgSpan.textContent = message;
  el.appendChild(msgSpan);
  if (typeof onUndo === "function") {
    const btn = document.createElement("button");
    btn.type = "button";
    btn.className = "toast-undo-btn";
    btn.textContent = "Undo";
    btn.addEventListener("click", () => {
      el.classList.add("hidden");
      onUndo();
    });
    el.appendChild(btn);
  }
  el.className = `toast ${type}`;
  clearTimeout(_toastTimer);
  _toastTimer = setTimeout(() => el.classList.add("hidden"), onUndo ? 5200 : 3400);
}
