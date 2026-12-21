const groupsView = document.getElementById("groupsView");
const modeButtons = {
  swipe: document.getElementById("modeSwipe"),
  g3: document.getElementById("modeG3"),
  g4: document.getElementById("modeG4"),
  almost: document.getElementById("modeAlmost")
};

function setMode(mode) {
  Object.keys(modeButtons).forEach(k => {
    modeButtons[k].classList.toggle("active", k === mode);
  });
  const swiping = mode === "swipe";
  document.getElementById("stack").style.display = swiping ? "block" : "none";
  groupsView.style.display = swiping ? "none" : "block";
  if (swiping) {
    render();
    return;
  }
  document.getElementById("actions").style.display = "none";
  document.getElementById("hint").style.display = "none";
  if (mode === "almost") loadAlmost();
  else loadGroups(mode === "g3" ? 3 : 4);
}

function addNote(text) {
  const p = document.createElement("p");
  p.className = "gnote";
  p.textContent = text;
  groupsView.appendChild(p);
}

function addList(card, items) {
  const ul = document.createElement("ul");
  items.forEach(t => {
    const li = document.createElement("li");
    li.textContent = t;
    ul.appendChild(li);
  });
  card.appendChild(ul);
}

function loadGroups(size) {
  groupsView.textContent = "Finding groups...";
  fetch("/groups?size=" + size)
    .then(r => {
      if (r.status === 401) { showAuth(); throw new Error("not logged in"); }
      return r.json();
    })
    .then(data => {
      groupsView.textContent = "";
      addNote("A group is only as good as its weakest pair, so groups are ranked by their lowest pairwise score.");
      if (!data.groups || data.groups.length === 0) {
        addNote("No compatible group of " + size + " found for you.");
        return;
      }
      data.groups.forEach(g => {
        const card = document.createElement("div");
        card.className = "gcard";

        const names = document.createElement("div");
        names.className = "gnames";
        names.textContent = g.members.join(" + ");

        const score = document.createElement("div");
        score.className = "gscore";
        score.textContent = "Weakest pair " + g.score + "% | Average " + g.average + "%";

        card.append(names, score);
        addList(card, g.reasons);
        groupsView.appendChild(card);
      });
    })
    .catch(() => {});
}

function loadAlmost() {
  groupsView.textContent = "Looking for near misses...";
  fetch("/almost")
    .then(r => {
      if (r.status === 401) { showAuth(); throw new Error("not logged in"); }
      return r.json();
    })
    .then(data => {
      groupsView.textContent = "";
      addNote("People who were filtered out only because of flexible preferences like budget. Smoking, pets and area are never suggested as changes.");
      if (!data.almost || data.almost.length === 0) {
        addNote("No near misses right now. Everyone compatible is already in your matches.");
        return;
      }
      data.almost.forEach(a => {
        const card = document.createElement("div");
        card.className = "gcard";

        const name = document.createElement("div");
        name.className = "gnames";
        name.textContent = a.name;

        const score = document.createElement("div");
        score.className = "gscore";
        score.textContent = "Would score " + a.scoreIfFixed + "% if adjusted";

        card.append(name, score);
        addList(card, a.blockers.map(b => "Blocked by: " + b));
        addList(card, a.tips.map(t => "To fix: " + t));
        groupsView.appendChild(card);
      });
    })
    .catch(() => {});
}

modeButtons.swipe.addEventListener("click", () => setMode("swipe"));
modeButtons.g3.addEventListener("click", () => setMode("g3"));
modeButtons.g4.addEventListener("click", () => setMode("g4"));
modeButtons.almost.addEventListener("click", () => setMode("almost"));