const authView = document.getElementById("authView");
const appView = document.getElementById("appView");
const authMsg = document.getElementById("authMsg");
const loginForm = document.getElementById("loginForm");
const signupForm = document.getElementById("signupForm");
const tabLogin = document.getElementById("tabLogin");
const tabSignup = document.getElementById("tabSignup");

function showMsg(text) { authMsg.textContent = text; }

function post(url, obj) {
  return fetch(url, { method: "POST", body: new URLSearchParams(obj) })
    .then(r => r.json().then(data => ({ ok: r.ok, data: data })));
}

function showApp(username) {
  authView.style.display = "none";
  appView.style.display = "flex";
  document.getElementById("who").textContent = "Logged in as " + username;
  startSwiping();
}

function showAuth() {
  appView.style.display = "none";
  authView.style.display = "flex";
  showMsg("");
}

function selectTab(login) {
  loginForm.style.display = login ? "flex" : "none";
  signupForm.style.display = login ? "none" : "flex";
  tabLogin.classList.toggle("active", login);
  tabSignup.classList.toggle("active", !login);
  showMsg("");
}

tabLogin.addEventListener("click", () => selectTab(true));
tabSignup.addEventListener("click", () => selectTab(false));

loginForm.addEventListener("submit", e => {
  e.preventDefault();
  const username = document.getElementById("loginUser").value.trim();
  const password = document.getElementById("loginPass").value;
  post("/login", { username: username, password: password }).then(res => {
    if (res.ok) showApp(username);
    else showMsg(res.data.error);
  });
});

signupForm.addEventListener("submit", e => {
  e.preventDefault();
  const username = document.getElementById("suUser").value.trim();
  const body = {
    username: username,
    password: document.getElementById("suPass").value,
    area: document.getElementById("suArea").value,
    minB: document.getElementById("suMin").value,
    maxB: document.getElementById("suMax").value,
    sleep: document.getElementById("suSleep").value,
    clean: document.getElementById("suClean").value,
    smoker: document.getElementById("suSmoker").value,
    okSmoker: document.getElementById("suOkSmoker").value,
    pets: document.getElementById("suPets").value,
    okPets: document.getElementById("suOkPets").value
  };
  post("/signup", body).then(res => {
    if (res.ok) showApp(username);
    else showMsg(res.data.error);
  });
});

document.getElementById("logoutBtn").addEventListener("click", () => {
  post("/logout", {}).then(() => showAuth());
});

fetch("/me")
  .then(r => (r.ok ? r.json() : null))
  .then(data => { if (data) showApp(data.username); });