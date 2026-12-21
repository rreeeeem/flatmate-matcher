const stack = document.getElementById("stack");
const actions = document.getElementById("actions");
const hint = document.getElementById("hint");
const overlay = document.getElementById("overlay");
const overlayText = document.getElementById("overlayText");

let queue = [];
let busy = false;
const mutual = [];

function startSwiping() {
  mutual.length = 0;
  busy = false;
  stack.innerHTML = "";
  fetch("/matches")
    .then(r => {
      if (r.status === 401) { showAuth(); throw new Error("not logged in"); }
      return r.json();
    })
    .then(data => {
      queue = data.matches || [];
      render();
    })
    .catch(() => {});
}

function buildCard(m) {
  const card = document.createElement("div");
  card.className = "card";

  const avatar = document.createElement("div");
  avatar.className = "avatar";
  avatar.textContent = m.name.charAt(0).toUpperCase();

  const name = document.createElement("div");
  name.className = "name";
  name.textContent = m.name;

  const score = document.createElement("div");
  score.className = "score";
  score.textContent = m.score + "% compatible";

  const bar = document.createElement("div");
  bar.className = "bar";
  const fill = document.createElement("div");
  fill.className = "fill";
  fill.style.width = m.score + "%";
  bar.appendChild(fill);

  const ul = document.createElement("ul");
  m.reasons.forEach(r => {
    const li = document.createElement("li");
    li.textContent = r;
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
    const matched = mutual.length
      ? "Your matches: " + mutual.join(", ")
      : "No matches this time.";
    e.textContent = "No more profiles. " + matched;
    stack.appendChild(e);
    return;
  }
  actions.style.display = "flex";
  hint.style.display = "block";
  stack.appendChild(buildCard(queue[0]));
}

function swipe(dir) {
  if (busy || queue.length === 0) return;
  if (document.getElementById("groupsView").style.display === "block") return;
  busy = true;
  const card = stack.querySelector(".card");
  const target = queue[0].name;
  card.classList.remove("dragging");
  card.style.transform = "translateX(" + (dir === "right" ? 500 : -500) + "px) rotate(" + (dir === "right" ? 30 : -30) + "deg)";
  card.style.opacity = "0";

  fetch("/swipe", {
    method: "POST",
    body: new URLSearchParams({ target: target, dir: dir })
  })
    .then(r => {
      if (r.status === 401) { showAuth(); throw new Error("not logged in"); }
      return r.json();
    })
    .then(data => {
      queue.shift();
      setTimeout(() => {
        busy = false;
        render();
        if (data.match) {
          mutual.push(target);
          overlayText.textContent = "You and " + target + " both swiped right.";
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