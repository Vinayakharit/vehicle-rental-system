// Users page (administrator only): list users and edit their details.
let users = [];
let editingId = null;
const rows = document.getElementById("userRows");
const listMsg = document.getElementById("listMsg");
const modal = document.getElementById("userModal");
const form = document.getElementById("userForm");
const formMsg = document.getElementById("formMsg");

if (requireAuth(true)) loadUsers();

async function loadUsers() {
  try {
    users = await api("/api/users");
    rows.innerHTML = users.map(u => `<tr>
        <td>${u.id}</td><td><strong>${esc(u.name)}</strong></td>
        <td>${esc(u.phone) || '<span style="color:var(--muted)">-</span>'}</td>
        <td>${esc(u.email) || '<span style="color:var(--muted)">-</span>'}</td>
        <td>${u.role === "admin" ? '<span class="badge b-warn">Administrator</span>' : '<span class="badge b-info">Customer</span>'}</td>
        <td><button class="btn btn-light btn-sm" onclick="openForm(${u.id})">Edit</button></td></tr>`).join("");
  } catch (err) { showMsg(listMsg, err.message); }
}

function openForm(id) {
  editingId = id;
  hideMsg(formMsg);
  const u = users.find(x => x.id === id);
  form.name.value = u.name; form.phone.value = u.phone; form.email.value = u.email; form.role.value = u.role;
  modal.classList.add("show");
}
function closeForm() { modal.classList.remove("show"); }
document.getElementById("cancelForm").onclick = closeForm;
modal.onclick = (e) => { if (e.target === modal) closeForm(); };

form.onsubmit = async (e) => {
  e.preventDefault();
  hideMsg(formMsg);
  try {
    const u = await api(`/api/users/${editingId}`, "PUT", {
      name: form.name.value.trim(), phone: form.phone.value.trim(),
      email: form.email.value.trim(), role: form.role.value });
    if (u.id === session.id) sessionStorage.setItem("name", u.name);
    closeForm();
    await loadUsers();
    showMsg(listMsg, "User updated.", "success");
  } catch (err) { showMsg(formMsg, err.message); }
};
