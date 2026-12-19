// Session handling, navigation bar, and the login / registration page.
const session = {
  get token() { return sessionStorage.getItem("token"); },
  get name() { return sessionStorage.getItem("name"); },
  get role() { return sessionStorage.getItem("role"); },
  get id() { return Number(sessionStorage.getItem("userId")); },
  get isAdmin() { return sessionStorage.getItem("role") === "admin"; }
};

// Call at the top of every protected page. adminOnly redirects customers away.
function requireAuth(adminOnly = false) {
  if (!session.token) { window.location.href = "index.html"; return false; }
  if (adminOnly && !session.isAdmin) { window.location.href = "dashboard.html"; return false; }
  renderNav();
  document.querySelectorAll(".admin-only").forEach(el => { if (!session.isAdmin) el.remove(); });
  document.querySelectorAll(".customer-only").forEach(el => { if (session.isAdmin) el.remove(); });
  return true;
}

function renderNav() {
  const page = location.pathname.split("/").pop() || "dashboard.html";
  const links = [["dashboard.html", "Dashboard"], ["vehicles.html", "Vehicles"], ["trips.html", "Trips"]];
  if (session.isAdmin) links.push(["users.html", "Users"]);
  const nav = document.createElement("header");
  nav.className = "nav";
  nav.innerHTML = `<div class="nav-inner">
      <a class="brand" href="dashboard.html">${LOGO}RentRide</a>
      <nav class="nav-links">${links.map(([h, t]) => `<a href="${h}" class="${h === page ? "active" : ""}">${t}</a>`).join("")}</nav>
      <div class="nav-user"><span class="uname">${esc(session.name)}</span><span class="role-tag">${esc(session.role)}</span>
      <button id="logoutBtn">Log out</button></div></div>`;
  document.body.prepend(nav);
  document.getElementById("logoutBtn").onclick = logout;
}

async function logout() {
  try { await api("/api/logout", "POST"); } catch (e) { /* ignore */ }
  sessionStorage.clear();
  window.location.href = "index.html";
}

// ---------- Login / registration page ----------
function initLoginPage() {
  if (session.token) { window.location.href = "dashboard.html"; return; }
  document.querySelectorAll(".brand-logo").forEach(el => el.innerHTML = LOGO);
  const loginForm = document.getElementById("loginForm");
  const regForm = document.getElementById("registerForm");
  const loginMsg = document.getElementById("loginMsg");
  const regMsg = document.getElementById("registerMsg");
  const tabs = document.querySelectorAll(".tab");

  function show(which) {
    tabs.forEach(t => t.classList.toggle("active", t.dataset.tab === which));
    loginForm.style.display = which === "login" ? "" : "none";
    regForm.style.display = which === "register" ? "" : "none";
    hideMsg(loginMsg); hideMsg(regMsg);
  }
  tabs.forEach(t => t.onclick = () => show(t.dataset.tab));

  loginForm.onsubmit = async (e) => {
    e.preventDefault();
    hideMsg(loginMsg);
    const btn = loginForm.querySelector("button"); btn.disabled = true;
    try {
      const data = await api("/api/login", "POST", {
        username: loginForm.username.value.trim(), password: loginForm.password.value });
      sessionStorage.setItem("token", data.token);
      sessionStorage.setItem("name", data.name);
      sessionStorage.setItem("role", data.role);
      sessionStorage.setItem("userId", data.id);
      window.location.href = "dashboard.html";
    } catch (err) { showMsg(loginMsg, err.message); }
    btn.disabled = false;
  };

  regForm.onsubmit = async (e) => {
    e.preventDefault();
    hideMsg(regMsg);
    if (regForm.password.value !== regForm.confirm.value) { showMsg(regMsg, "The two passwords do not match"); return; }
    const btn = regForm.querySelector("button"); btn.disabled = true;
    try {
      await api("/api/register", "POST", {
        name: regForm.name.value.trim(), phone: regForm.phone.value.trim(),
        email: regForm.email.value.trim(), password: regForm.password.value });
      const user = regForm.name.value.trim();
      regForm.reset();
      show("login");
      loginForm.username.value = user;
      showMsg(loginMsg, "Account created. You can log in now.", "success");
    } catch (err) { showMsg(regMsg, err.message); }
    btn.disabled = false;
  };
}
