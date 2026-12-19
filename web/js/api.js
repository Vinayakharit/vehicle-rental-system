// Wrapper around fetch(): sends the session token and turns error responses into exceptions.
async function api(path, method = "GET", body = null) {
  const res = await fetch(path, {
    method,
    headers: { "Content-Type": "application/json",
               "X-Token": sessionStorage.getItem("token") || "" },
    body: body ? JSON.stringify(body) : null
  });
  let data = {};
  try { data = await res.json(); } catch (e) { data = {}; }
  if (res.status === 401 && !path.startsWith("/api/login")) {
    sessionStorage.clear();
    window.location.href = "index.html";
  }
  if (!res.ok) throw new Error(data.error || "Request failed");
  return data;
}

// ---------- Small shared helpers ----------
const ICONS = {
  Car: '<svg viewBox="0 0 64 64" fill="none" stroke="currentColor" stroke-width="3" stroke-linejoin="round"><path d="M8 40v-8l6-12a4 4 0 0 1 3.6-2.2h28.8A4 4 0 0 1 50 20l6 12v8a3 3 0 0 1-3 3H11a3 3 0 0 1-3-3z"/><path d="M12 32h40"/><circle cx="19" cy="43" r="5" fill="#13204a"/><circle cx="45" cy="43" r="5" fill="#13204a"/></svg>',
  Bike: '<svg viewBox="0 0 64 64" fill="none" stroke="currentColor" stroke-width="3" stroke-linecap="round" stroke-linejoin="round"><circle cx="15" cy="42" r="9"/><circle cx="49" cy="42" r="9"/><path d="M15 42l10-14h14l10 14M30 28l-4-8h-6M39 28l4-10h6"/></svg>',
  Van: '<svg viewBox="0 0 64 64" fill="none" stroke="currentColor" stroke-width="3" stroke-linejoin="round"><path d="M6 42V18a3 3 0 0 1 3-3h32l10 10 7 4v13a2 2 0 0 1-2 2H8a2 2 0 0 1-2-2z"/><path d="M41 15v12h17M18 15v12M29 15v12M6 27h35"/><circle cx="18" cy="44" r="5" fill="#13204a"/><circle cx="47" cy="44" r="5" fill="#13204a"/></svg>'
};
const LOGO = '<svg viewBox="0 0 32 32" fill="none" stroke="currentColor" stroke-width="2.4" stroke-linejoin="round"><path d="M4 20v-4l3-6a2 2 0 0 1 1.8-1.1h14.4A2 2 0 0 1 25 10l3 6v4a1.5 1.5 0 0 1-1.5 1.5h-21A1.5 1.5 0 0 1 4 20z"/><circle cx="10" cy="21.5" r="2.6" fill="currentColor"/><circle cx="22" cy="21.5" r="2.6" fill="currentColor"/></svg>';

function esc(s) {
  return String(s ?? "").replace(/[&<>"']/g, c => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;" }[c]));
}
function money(n) {
  return "₹" + Number(n).toLocaleString("en-IN", { minimumFractionDigits: 0, maximumFractionDigits: 2 });
}
function fmtDate(d) {
  if (!d) return "";
  const [y, m, day] = d.split("-").map(Number);
  return new Date(y, m - 1, day).toLocaleDateString("en-IN", { day: "2-digit", month: "short", year: "numeric" });
}
function todayStr() {
  const t = new Date();
  return t.getFullYear() + "-" + String(t.getMonth() + 1).padStart(2, "0") + "-" + String(t.getDate()).padStart(2, "0");
}
function daysBetween(a, b) {
  const [y1, m1, d1] = a.split("-").map(Number), [y2, m2, d2] = b.split("-").map(Number);
  return Math.round((Date.UTC(y2, m2 - 1, d2) - Date.UTC(y1, m1 - 1, d1)) / 86400000) + 1;
}
function showMsg(el, text, type = "error") {
  el.textContent = text;
  el.className = "msg show " + type;
}
function hideMsg(el) { el.className = "msg"; }
function statusBadge(t) {
  if (t.status === "Cancelled") return '<span class="badge b-bad">Cancelled</span>';
  if (t.status === "Completed") return '<span class="badge b-muted">Completed</span>';
  const today = todayStr();
  if (t.startDate <= today && t.endDate >= today) return '<span class="badge b-warn">Ongoing</span>';
  return '<span class="badge b-info">Booked</span>';
}

// "Swift Dzire (RJ14AB1234)" -> name on one line, registration number below it
function vehicleCell(text) {
  const m = /^(.*) \(([^)]*)\)$/.exec(text || "");
  return m ? `<span class="vname">${esc(m[1])}</span><span class="vreg">${esc(m[2])}</span>` : esc(text);
}
