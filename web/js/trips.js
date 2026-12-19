// Trips page: booking form with fare preview, and upcoming / past trip lists with cancellation.
let vehicles = [];
let currentStatus = "upcoming";

const bookForm = document.getElementById("bookForm");
const bookMsg = document.getElementById("bookMsg");
const listMsg = document.getElementById("listMsg");
const rows = document.getElementById("tripRows");

if (requireAuth()) init();

async function init() {
  if (session.isAdmin) document.getElementById("tripsSub").textContent = "All bookings made in the system.";
  const t = todayStr();
  bookForm.startDate.min = t;
  bookForm.endDate.min = t;
  const params = new URLSearchParams(location.search);
  try {
    vehicles = (await api("/api/vehicles")).filter(v => v.available);
    bookForm.vehicleId.innerHTML = '<option value="">Select a vehicle</option>' + vehicles.map(v =>
      `<option value="${v.id}">${esc(v.model)} (${esc(v.type)}, ${money(v.dailyRate)}/day)</option>`).join("");
  } catch (err) { showMsg(bookMsg, err.message); }
  if (params.get("vehicle")) bookForm.vehicleId.value = params.get("vehicle");
  if (params.get("from")) bookForm.startDate.value = params.get("from");
  if (params.get("to")) bookForm.endDate.value = params.get("to");
  updateFare();
  loadTrips();
}

// Fare preview: same rule as the server (days include both ends) x daily rate.
function updateFare() {
  const v = vehicles.find(x => x.id === Number(bookForm.vehicleId.value));
  const s = bookForm.startDate.value, e = bookForm.endDate.value;
  const detail = document.getElementById("fareDetail"), amt = document.getElementById("fareAmt");
  if (s) bookForm.endDate.min = s;
  if (!v || !s || !e) { detail.textContent = "Choose a vehicle and dates"; amt.textContent = money(0); return; }
  const days = daysBetween(s, e);
  if (days < 1) { detail.textContent = "End date is before start date"; amt.textContent = money(0); return; }
  detail.textContent = `${days} day${days > 1 ? "s" : ""} × ${money(v.dailyRate)}`;
  amt.textContent = money(days * v.dailyRate);
}
["change", "input"].forEach(ev => bookForm.addEventListener(ev, () => { hideMsg(bookMsg); updateFare(); }));

bookForm.onsubmit = async (e) => {
  e.preventDefault();
  hideMsg(bookMsg);
  const btn = bookForm.querySelector("button"); btn.disabled = true;
  try {
    const t = await api("/api/trips", "POST", {
      vehicleId: Number(bookForm.vehicleId.value),
      startDate: bookForm.startDate.value, endDate: bookForm.endDate.value });
    showMsg(bookMsg, `Booking confirmed! Trip #${t.tripId} for ${t.days} day${t.days > 1 ? "s" : ""}, fare ${money(t.fare)}.`, "success");
    bookForm.startDate.value = ""; bookForm.endDate.value = "";
    updateFare();
    setTab("upcoming");
  } catch (err) { showMsg(bookMsg, err.message); }
  btn.disabled = false;
};

document.querySelectorAll(".tab").forEach(t => t.onclick = () => setTab(t.dataset.status));
function setTab(status) {
  currentStatus = status;
  document.querySelectorAll(".tab").forEach(t => t.classList.toggle("active", t.dataset.status === status));
  loadTrips();
}

async function loadTrips() {
  hideMsg(listMsg);
  const cols = session.isAdmin ? 9 : 8;
  try {
    const trips = await api("/api/trips?status=" + currentStatus);
    trips.sort((a, b) => currentStatus === "upcoming" ? a.startDate.localeCompare(b.startDate) : b.startDate.localeCompare(a.startDate));
    const today = todayStr();
    rows.innerHTML = trips.length ? trips.map(t => `<tr>
        <td>#${t.tripId}</td><td>${vehicleCell(t.vehicle)}</td>${session.isAdmin ? `<td>${esc(t.customer)}</td>` : ""}
        <td class="nowrap">${fmtDate(t.startDate)}</td><td class="nowrap">${fmtDate(t.endDate)}</td>
        <td class="num">${t.days}</td><td class="num">${money(t.fare)}</td><td>${statusBadge(t)}</td>
        <td>${t.status === "Booked" && t.startDate > today ? `<button class="btn btn-danger btn-sm" onclick="cancelTrip(${t.tripId})">Cancel</button>` : ""}</td>
      </tr>`).join("")
      : `<tr><td colspan="${cols}" class="empty">No ${currentStatus === "all" ? "" : currentStatus + " "}trips to show.</td></tr>`;
  } catch (err) { showMsg(listMsg, err.message); }
}

async function cancelTrip(id) {
  if (!confirm(`Cancel booking #${id}? The dates will become free for others.`)) return;
  try {
    await api(`/api/trips/${id}/cancel`, "POST");
    showMsg(listMsg, `Booking #${id} cancelled.`, "success");
    const keep = listMsg.textContent;
    await loadTrips();
    showMsg(listMsg, keep, "success");
  } catch (err) { showMsg(listMsg, err.message); }
}
