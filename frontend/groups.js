const groupsView = document.getElementById("groupsView");
const modeButtons = {
  swipe: document.getElementById("modeSwipe"),
  g3: document.getElementById("modeG3"),
  g4: document.getElementById("modeG4")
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
  } else {
    document.getElementById("actions").style.display = "none";
    document.getElementById("hint").style.display = "none";
    loadGroups(mode === "g3" ? 3 : 4);
  }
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
      const note = document.createElement("p");
      note.className = "gnote";
      note.textContent = "A group is only as good as its weakest pair, so groups are ranked by their lowest pairwise score.";
      groupsView.appendChild(note);

      if (!data.groups || data.groups.length === 0) {
        const p = document.createElement("p");
        p.className = "gnote";
        p.textContent = "No compatible group of " + size + " found for you.";
        groupsView.appendChild(p);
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

        const ul = document.createElement("ul");
        g.reasons.forEach(r => {
          const li = document.createElement("li");
          li.textContent = r;
          ul.appendChild(li);
        });

        card.append(names, score, ul);
        groupsView.appendChild(card);
      });
    })
    .catch(() => {});
}

modeButtons.swipe.addEventListener("click", () => setMode("swipe"));
modeButtons.g3.addEventListener("click", () => setMode("g3"));
modeButtons.g4.addEventListener("click", () => setMode("g4"));