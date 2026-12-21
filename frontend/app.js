const stack = document.getElementById("stack");
const actions = document.getElementById("actions");
const hint = document.getElementById("hint");
const overlay = document.getElementById("overlay");
const overlayText = document.getElementById("overlayText");

const TABS = { swipe: "modeSwipe", g3: "modeG3", g4: "modeG4", almost: "modeAlmost" };
const HINTS = {
  swipe: "Drag the card, use the buttons, or press the left and right arrow keys",
  g3: "Swipe right if you'd live in this group. It's a match when everyone is interested.",
  g4: "Swipe right if you'd live in this group. It's a match when everyone is interested.",
  almost: "Swipe right if you'd be open to adjusting. It's a match when they are too."
};

let mode = "swipe";
let queue = [];
let busy = false;
let total = 0;
let loadCount = 0;
let mutual = [];

function startSwiping() { loadDeck("swipe"); }

function setActiveTab(m) {
  Object.keys(TABS).forEach(k => {
    document.getElementById(TABS[k]).classList.toggle("active", k === m);
  });
}

function toItems(m, data) {
  if (m === "swipe") {
    return (data.matches || []).map(x => ({
      key: x.name, title: x.name, avatar: x.name.charAt(0).toUpperCase(),
      badge: x.score + "% compatible", pct: x.score, lines: x.reasons
    }));
  }
  if (m === "almost") {
    return (data.almost || []).map(x => ({
      key: x.name, title: x.name, avatar: x.name.charAt(0).toUpperCase(),
      badge: "Would score " + x.scoreIfFixed + "% if adjusted", pct: x.scoreIfFixed,
      lines: x.blockers.map(b => "Blocked by: " + b).concat(x.tips.map(t => "To fix: " + t))
    }));
  }
  return (data.groups || []).map(g => ({
    key: g.members.join(","), title: g.members.join(" + "), avatar: "\u{1F465}",
    badge: "Weakest pair " + g.score + "% | Average " + g.average + "%", pct: g.score,
    lines: g.reasons
  }));
}

function loadDeck(m) {
  mode = m;
  mutual = [];
  busy = false;
  queue = [];
  const mine = ++loadCount;
  setActiveTab(m);
  actions.style.display = "none";
  hint.style.display = "none";
  stack.innerHTML = "";
  const wait = document.createElement("div");
  wait.className = "empty";
  wait.textContent = "Loading...";
  stack.appendChild(wait);

  const url = m === "swipe" ? "/matches"
            : m === "almost" ? "/almost"
            : "/groups?size=" + (m === "g3" ? 3 : 4);
  fetch(url)
    .then(r => {
      if (r.status === 401) { showAuth(); throw new Error("not logged in"); }
      return r.json();
    })
    .then(data => {
      if (mine !== loadCount) return;
      queue = toItems(m, data);
      total = queue.length;
      render();
    })
    .catch(() => {});
}

function buildCard(it) {
  const card = document.createElement("div");
  card.className = "card" + (mode === "g3" || mode === "g4" ? " group" : mode === "almost" ? " almost" : "");

  const avatar = document.createElement("div");
  avatar.className = "avatar";
  avatar.textContent = it.avatar;

  const name = document.createElement("div");
  name.className = "name";
  name.textContent = it.title;

  const score = document.createElement("div");
  score.className = "score";
  score.textContent = it.badge;

  const bar = document.createElement("div");
  bar.className = "bar";
  const fill = document.createElement("div");
  fill.className = "fill";
  fill.style.width = it.pct + "%";
  bar.appendChild(fill);

  const ul = document.createElement("ul");
  it.lines.forEach(t => {
    const li = document.createElement("li");
    li.textContent = t;
    ul.appendChild(li);
  });

  const like = document.createElement("div");
  like.className = "stamp like";
  like.textContent = "LIKE";
  const nope = document.createElement("div");
  nope.className = "stamp nope";
  nope.textContent = "NOPE";

  card.append(avatar, name, score, bar, ul, like, nope);
  attachDrag(card, like, nope);
  return card;
}

function render() {
  stack.innerHTML = "";
  if (queue.length === 0) {
    actions.style.display = "none";
    hint.style.display = "none";
    const e = document.createElement("div");
    e.className = "empty";
    if (total === 0) {
      e.textContent = "Nothing found for you here yet.";
    } else {
      e.textContent = "No more cards. " +
        (mutual.length ? "Your matches: " + mutual.join(", ") : "No matches this time.");
    }
    stack.appendChild(e);
    return;
  }
  actions.style.display = "flex";
  hint.textContent = HINTS[mode];
  hint.style.display = "block";
  stack.appendChild(buildCard(queue[0]));
}

function swipe(dir) {
  if (busy || queue.length === 0) return;
  busy = true;
  const deck = loadCount;
  const item = queue[0];
  const card = stack.querySelector(".card");
  card.classList.remove("dragging");
  card.style.transform = "translateX(" + (dir === "right" ? 500 : -500) + "px) rotate(" + (dir === "right" ? 30 : -30) + "deg)";
  card.style.opacity = "0";

  let url = "/swipe";
  let body = { target: item.key, dir: dir };
  if (mode === "almost") url = "/almostswipe";
  if (mode === "g3" || mode === "g4") { url = "/groupswipe"; body = { members: item.key, dir: dir }; }

  fetch(url, { method: "POST", body: new URLSearchParams(body) })
    .then(r => {
      if (r.status === 401) { showAuth(); throw new Error("not logged in"); }
      return r.json();
    })
    .then(data => {
      if (deck !== loadCount) return;
      queue.shift();
      setTimeout(() => {
        if (deck !== loadCount) return;
        busy = false;
        render();
        if (data.match) {
          mutual.push(item.title);
          if (mode === "almost") overlayText.textContent = "You and " + item.title + " are both open to adjusting. Time to talk it through.";
          else if (mode === "swipe") overlayText.textContent = "You and " + item.title + " both swiped right.";
          else overlayText.textContent = "Everyone in " + item.title + " is interested.";
          overlay.style.display = "flex";
        }
      }, 250);
    })
    .catch(() => { busy = false; });
}

function attachDrag(card, likeStamp, nopeStamp) {
  let startX = 0, dx = 0, dragging = false;
  card.addEventListener("pointerdown", e => {
    if (busy) return;
    dragging = true;
    startX = e.clientX;
    card.classList.add("dragging");
    card.setPointerCapture(e.pointerId);
  });
  card.addEventListener("pointermove", e => {
    if (!dragging) return;
    dx = e.clientX - startX;
    card.style.transform = "translateX(" + dx + "px) rotate(" + (dx / 15) + "deg)";
    likeStamp.style.opacity = dx > 0 ? Math.min(dx / 100, 1) : 0;
    nopeStamp.style.opacity = dx < 0 ? Math.min(-dx / 100, 1) : 0;
  });
  card.addEventListener("pointerup", () => {
    if (!dragging) return;
    dragging = false;
    if (dx > 100) swipe("right");
    else if (dx < -100) swipe("left");
    else {
      card.classList.remove("dragging");
      card.style.transform = "";
      likeStamp.style.opacity = 0;
      nopeStamp.style.opacity = 0;
    }
    dx = 0;
  });
}

document.getElementById("likeBtn").addEventListener("click", () => swipe("right"));
document.getElementById("nopeBtn").addEventListener("click", () => swipe("left"));
document.getElementById("keepBtn").addEventListener("click", () => { overlay.style.display = "none"; });
document.addEventListener("keydown", e => {
  if (overlay.style.display === "flex") return;
  if (document.getElementById("appView").style.display === "none") return;
  if (e.key === "ArrowRight") swipe("right");
  if (e.key === "ArrowLeft") swipe("left");
});