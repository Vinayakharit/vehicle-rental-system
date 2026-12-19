// Vehicles page: list with filters for everyone; add, edit and remove for the administrator.
let vehicles = [];
let editingId = null;

const list = document.getElementById("list");
const listMsg = document.getElementById("listMsg");
const filters = document.getElementById("filters");
const modal = document.getElementById("vehicleModal");
const form = document.getElementById("vehicleForm");
const formMsg = document.getElementById("formMsg");

if (requireAuth()) {
  const t = todayStr();
  document.getElementById("fFrom").min = t;
  document.getElementById("fTo").min = t;
  loadVehicles();
  if (session.isAdmin) {
    document.getElementById("addBtn").onclick = () => openForm(null);
    if (location.hash === "#add") openForm(null);
  }
}

filters.onsubmit = (e) => { e.preventDefault(); loadVehicles(); };
document.getElementById("clearBtn").onclick = () => { filters.reset(); loadVehicles(); };

async function loadVehicles() {
  hideMsg(listMsg);
  const p = new URLSearchParams();
  const type = document.getElementById("fType").value;
  const from = document.getElementById("fFrom").value, to = document.getElementById("fTo").value;
  if (type) p.set("type", type);
  if (document.getElementById("fAvail").checked) p.set("available", "true");
  if (from) p.set("from", from);
  if (to) p.set("to", to || from);
  try {
    vehicles = await api("/api/vehicles" + (p.toString() ? "?" + p : ""));
    render(from && (to || from));
  } catch (err) { showMsg(listMsg, err.message); list.innerHTML = ""; }
}

function render(datesChosen) {
  if (!vehicles.length) {
    list.innerHTML = '<div class="card empty" style="grid-column:1/-1">No vehicles match these filters.</div>';
    return;
  }
  const from = document.getElementById("fFrom").value, to = document.getElementById("fTo").value || from;
  list.innerHTML = vehicles.map(v => {
    let badge;
    if (!v.available) badge = '<span class="badge b-bad">Not in service</span>';
    else if (datesChosen) badge = v.freeForDates ? '<span class="badge b-ok">Free for your dates</span>' : '<span class="badge b-warn">Booked on these dates</span>';
    else badge = '<span class="badge b-ok">Available</span>';
    const bookable = v.available && (!datesChosen || v.freeForDates);
    const bookHref = `trips.html?vehicle=${v.id}${datesChosen ? `&from=${from}&to=${to}` : ""}#book`;
    return `<div class="vcard">
      <div class="pic">${ICONS[v.type] || ICONS.Car}${badge}</div>
      <div class="body">
        <h3>${esc(v.model)}</h3>
        <div class="meta">${esc(v.type)} &middot; ${v.seats} seats &middot; <span class="reg">${esc(v.regNo)}</span></div>
        <div class="price">${money(v.dailyRate)} <small>/ day</small></div>
        <div class="actions">
          ${bookable ? `<a class="btn btn-gold btn-sm" href="${bookHref}">Book</a>` : `<button class="btn btn-light btn-sm" disabled>Book</button>`}
          ${session.isAdmin ? `<button class="btn btn-light btn-sm" onclick="openForm(${v.id})">Edit</button>
             <button class="btn btn-danger btn-sm" onclick="removeVehicle(${v.id})">Remove</button>` : ""}
        </div>
      </div></div>`;
  }).join("");
}

function openForm(id) {
  editingId = id;
  hideMsg(formMsg);
  form.reset();
  document.getElementById("formTitle").textContent = id ? "Edit vehicle" : "Add vehicle";
  if (id) {
    const v = vehicles.find(x => x.id === id);
    form.type.value = v.type; form.model.value = v.model; form.regNo.value = v.regNo;
    form.seats.value = v.seats; form.dailyRate.value = v.dailyRate; form.available.checked = v.available;
  } else {
    form.available.checked = true;
  }
  modal.classList.add("show");
  form.model.focus();
}
function closeForm() { modal.classList.remove("show"); history.replaceState(null, "", "vehicles.html"); }
document.getElementById("cancelForm").onclick = closeForm;
modal.onclick = (e) => { if (e.target === modal) closeForm(); };

form.onsubmit = async (e) => {
  e.preventDefault();
  hideMsg(formMsg);
  const data = {
    type: form.type.value, model: form.model.value.trim(), regNo: form.regNo.value.trim(),
    seats: form.seats.value === "" ? null : Number(form.seats.value),
    dailyRate: form.dailyRate.value === "" ? null : Number(form.dailyRate.value),
    available: form.available.checked
  };
  try {
    if (editingId) await api(`/api/vehicles/${editingId}`, "PUT", data);
    else await api("/api/vehicles", "POST", data);
    closeForm();
    showMsg(listMsg, editingId ? "Vehicle updated." : "Vehicle added.", "success");
    const keep = listMsg.textContent;
    await loadVehicles();
    showMsg(listMsg, keep, "success");
  } catch (err) { showMsg(formMsg, err.message); }
};

async function removeVehicle(id) {
  const v = vehicles.find(x => x.id === id);
  if (!confirm(`Remove ${v.model} (${v.regNo}) from the fleet?`)) return;
  try {
    await api(`/api/vehicles/${id}`, "DELETE");
    await loadVehicles();
    showMsg(listMsg, "Vehicle removed.", "success");
  } catch (err) { showMsg(listMsg, err.message); }
}
