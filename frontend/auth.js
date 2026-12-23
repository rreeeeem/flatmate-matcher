const authView = document.getElementById("authView");
const appView = document.getElementById("appView");
const authMsg = document.getElementById("authMsg");
const loginForm = document.getElementById("loginForm");
const signupForm = document.getElementById("signupForm");
const tabLogin = document.getElementById("tabLogin");
const tabSignup = document.getElementById("tabSignup");
const suStep1 = document.getElementById("suStep1");
const suStep2 = document.getElementById("suStep2");
const emailInput = document.getElementById("suEmail");
const codeInput = document.getElementById("suCode");
const codeBox = document.getElementById("codeBox");
const sendCodeBtn = document.getElementById("sendCodeBtn");
const resendBtn = document.getElementById("resendBtn");

let verifiedEmail = "";
let verifiedCode = "";
let cooldown = 0;
let timer = null;

function showMsg(text) { authMsg.textContent = text; }

function post(url, obj) {
  return fetch(url, { method: "POST", body: new URLSearchParams(obj) })
    .then(r => r.json().then(data => ({ ok: r.ok, data: data })));
}

function startCooldown() {
  cooldown = 60;
  resendBtn.disabled = true;
  resendBtn.textContent = "Resend in 60s";
  clearInterval(timer);
  timer = setInterval(() => {
    cooldown--;
    if (cooldown > 0) {
      resendBtn.textContent = "Resend in " + cooldown + "s";
    } else {
      clearInterval(timer);
      resendBtn.textContent = "Resend code";
      resendBtn.disabled = false;
    }
  }, 1000);
}

function resetSignup() {
  verifiedEmail = "";
  verifiedCode = "";
  clearInterval(timer);
  cooldown = 0;
  codeInput.value = "";
  emailInput.readOnly = false;
  codeBox.style.display = "none";
  sendCodeBtn.style.display = "";
  sendCodeBtn.disabled = false;
  resendBtn.textContent = "Resend code";
  resendBtn.disabled = true;
  suStep1.style.display = "flex";
  suStep2.style.display = "none";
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
  resetSignup();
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

function sendCode() {
  const email = emailInput.value.trim();
  showMsg("");
  sendCodeBtn.disabled = true;
  resendBtn.disabled = true;
  post("/sendcode", { email: email })
    .then(res => {
      if (res.ok) {
        emailInput.readOnly = true;
        sendCodeBtn.style.display = "none";
        codeBox.style.display = "flex";
        showMsg("Code sent to " + email + ". Check your inbox and your spam folder.");
        startCooldown();
        codeInput.focus();
      } else {
        showMsg(res.data.error);
        sendCodeBtn.disabled = false;
        resendBtn.disabled = cooldown > 0;
      }
    })
    .catch(() => {
      showMsg("Network error. Please try again.");
      sendCodeBtn.disabled = false;
      resendBtn.disabled = cooldown > 0;
    });
}

sendCodeBtn.addEventListener("click", sendCode);
resendBtn.addEventListener("click", sendCode);

document.getElementById("changeEmailBtn").addEventListener("click", () => {
  resetSignup();
  showMsg("");
  emailInput.focus();
});

document.getElementById("verifyBtn").addEventListener("click", () => {
  const email = emailInput.value.trim();
  const code = codeInput.value.trim();
  showMsg("");
  if (!code) { showMsg("Enter the 6-digit code from your email"); return; }
  post("/checkcode", { email: email, code: code })
    .then(res => {
      if (res.ok) {
        verifiedEmail = email;
        verifiedCode = code;
        document.getElementById("verifiedNote").textContent = "Email verified: " + email + ". Step 2 of 2: set up your profile.";
        suStep1.style.display = "none";
        suStep2.style.display = "flex";
        showMsg("");
      } else {
        showMsg(res.data.error);
      }
    })
    .catch(() => showMsg("Network error. Please try again."));
});

signupForm.addEventListener("submit", e => {
  e.preventDefault();
  if (!verifiedEmail) {
    // Pressing Enter in step 1: do whichever step 1 action comes next
    if (codeBox.style.display === "flex") document.getElementById("verifyBtn").click();
    else sendCodeBtn.click();
    return;
  }
  const username = document.getElementById("suUser").value.trim();
  const body = {
    username: username,
    password: document.getElementById("suPass").value,
    email: verifiedEmail,
    code: verifiedCode,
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
    if (res.ok) {
      showApp(username);
    } else {
      showMsg(res.data.error);
      if (/code/i.test(res.data.error)) resetSignup();
    }
  });
});

document.getElementById("logoutBtn").addEventListener("click", () => {
  post("/logout", {}).then(() => showAuth());
});

fetch("/me")
  .then(r => (r.ok ? r.json() : null))
  .then(data => { if (data) showApp(data.username); });