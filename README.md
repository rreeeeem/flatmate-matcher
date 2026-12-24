# Flatder

Tinder for flatmates: explainable compatibility matching for **campus students in Pune**.

Create a profile, then swipe through flatmates ranked by compatibility. Beyond pairs, Flatder finds the best **groups of 3 or 4** to share a flat and tells you **what to adjust** when a good match was filtered out. Every card shows a score and a plain-language reason for it. Built in C++ (matching engine and web server) with a small HTML/CSS/JS frontend.

![Flatder swipe screen](docs/image.png)
**Live demo:** https://flatder.onrender.com

*It runs on a free hosting tier, so the first load can take about a minute, and accounts are cleared whenever the server restarts.*

### Screenshots
**1. Sign up with email verification**

![Sign up](docs/signup.png)

**2. Profile details (step 2 of sign-up)**

![Profile details](docs/details.png)

**3. The app: swipe, groups and almost matches**

![Flatder interface](docs/interface.png)

## How matching works
1. **Dealbreakers filter first.** A pair is dropped if they are in different areas, have non-overlapping budgets, have a smoking or pet conflict, or differ in cleanliness by more than 3 points.
2. **Everyone left is scored out of 100:**

| Factor | Weight |
|---|---|
| Sleep schedule | 35 |
| Budget overlap | 25 |
| Cleanliness | 20 |
| Smoking habits | 10 |
| Pets | 10 |

3. **Every match explains itself**, for example "Sleep times 1 hr apart" or "Budget overlap: 80%".

Sleep difference is measured around the clock, so 23:00 and 01:00 are 2 hours apart. A gap of 4 hours or more scores zero for sleep.

## What makes Flatder different
Most flatmate apps rank pairs. Flatder adds two things:

**1. Group flat formation (3 or 4 people).** Most flats are shared by more than two people, so the app finds the best *group*.
- Every pair in the group must pass the dealbreaker rules, because flatmates live with each other and not just with you.
- A group is scored by its **weakest pair**, with the average as a tie-breaker. One bad pair ruins a flat, so the minimum is the right measure.
- Budget ranges are intervals, and if every pair of intervals overlaps, they all share a common range (Helly's theorem in one dimension). So checking pairs is enough, and the group's shared budget is computed afterwards.
- The search is a backtracking search over your top 25 candidates (at most 2,300 combinations), pruned as soon as a pair is incompatible or the weakest pair falls below the current top 5.

**2. "What would make it a match" (counterfactual explanations).** For people who were filtered out, the app finds the smallest change that would fix it, and the score you would get afterwards.
- It only suggests changes to flexible preferences: budget, and a cleanliness gap that is just over the limit.
- It never suggests changing area, smoking or pets, so those conflicts are shown as conflicts and not as advice.
- The "would score X%" figure comes from running the real scoring function on a copy of your profile with the change applied, so it can't drift from the actual rules. Suggestions that would score below 40% are dropped.

All four tabs (**Swipe**, **Groups of 3**, **Groups of 4**, **Almost matches**) use the same swipe cards. A group is a match when every other member is interested too.

## What makes Flatder different
Most flatmate apps rank pairs. Flatder adds two things:

**1. Group flat formation (3 or 4 people).** Most flats are shared by more than two people, so the app finds the best *group*.
- Every pair in the group must pass the dealbreaker rules, because flatmates live with each other and not just with you.
- A group is scored by its **weakest pair**, with the average as a tie-breaker. One bad pair ruins a flat, so the minimum is the right measure.
- Budget ranges are intervals, and if every pair of intervals overlaps, they all share a common range (Helly's theorem in one dimension). So checking pairs is enough, and the group's shared budget is computed afterwards.
- The search is a backtracking search over your top 25 candidates (at most 2,300 combinations), pruned as soon as a pair is incompatible or the weakest pair falls below the current top 5.

**2. "What would make it a match" (counterfactual explanations).** For people who were filtered out, the app finds the smallest change that would fix it, and the score you would get afterwards.
- It only suggests changes to flexible preferences: budget, and a cleanliness gap that is just over the limit.
- It never suggests changing area, smoking or pets, so those conflicts are shown as conflicts and not as advice.
- The "would score X%" figure comes from running the real scoring function on a copy of your profile with the change applied, so it can't drift from the actual rules. Suggestions that would score below 40% are dropped.

All four tabs (**Swipe**, **Groups of 3**, **Groups of 4**, **Almost matches**) use the same swipe cards. A group is a match when every other member is interested too.

## Accounts and swiping
Sign up with a username, a password and your preferences (area, budget range, bedtime, cleanliness, smoking, pets). Cards are shown best match first. Swiping right records a like, and a match happens when the other person has also liked you.

The 10 users in `data/users.txt` are **seed profiles** so a new account has someone to swipe on. Their swipes are simulated: a seed user swipes right if your compatibility score plus a small repeatable variation is at least 60. Real accounts match with each other through real swipes.

## Security
What the app does:
- **Email verification at sign-up.** The server emails a 6-digit code (valid for 10 minutes, 5 wrong guesses allowed) through the Brevo API, and the profile form only appears after the code is verified. The code is checked again on the final sign-up request, so the step can't be skipped by calling the API directly.
- **One account per email.** Only a one-way SHA-256 hash of the email is stored, used to stop duplicates. The address itself is not kept.
- **Optional college-only sign-up.** If the `ALLOWED_DOMAIN` environment variable is set, only addresses at that domain can request a code.
- **Limits on sending:** 3 codes per email and 100 in total per 10 minutes, and 200 per day, to protect the free email quota.
- Passwords are stored as **salted SHA-256 hashes**, never as plain text.
- Sessions use a random token in an **HttpOnly, Secure, SameSite** cookie.
- **Login is rate-limited:** 5 wrong attempts on a username locks it for 10 minutes. Sign-ups are throttled too.
- All input is validated on the server, and request size is limited.
- Responses carry security headers (Content-Security-Policy, X-Frame-Options, X-Content-Type-Options, Referrer-Policy).
- API keys are read from environment variables and are never stored in the repo.

Known limits (this is a learning project, not a security-audited product):
- SHA-256 is fast, so a real system should use a slow password hash such as bcrypt or argon2.
- The login lock is per username, so someone could deliberately lock another user out for 10 minutes.
- Sessions, swipes, pending codes and rate-limit counters are kept in memory and reset when the server restarts, and accounts are stored in a flat file that the free hosting tier loses on restart.
- Verification emails are sent from a Gmail address through Brevo's free plan, so they may land in spam.
- Please don't reuse a real password.

## Project structure
```
backend/
  matcher.h        matching logic: filters, scoring, groups, almost matches
  frontend/groups.js   tab switching
  accounts.h       password hashing, account file, login sessions
  main.cpp         command-line version
  server.cpp       web server: /signup, /login, /logout, /me, /matches, /swipe
  third_party/     cpp-httplib (HTTP) and picosha2 (SHA-256), single-file libraries
data/users.txt     seed profiles
docs/DECISIONS.md  design decisions and trade-offs
frontend/index.html  page layout (login, sign-up and swipe views)
frontend/style.css   styling
frontend/auth.js     login and sign-up forms
frontend/app.js      swipe deck for all four tabs, drag handling, match screen
```
## Deployment
The app is containerised with the `Dockerfile` in the repo root and deployed on Render's free tier. The server reads its port from the `PORT` environment variable.
Environment variables (set in the host's dashboard, never committed):
- `BREVO_API_KEY`: Brevo API key with permission to send transactional email
- `BREVO_SENDER`: the verified sender address
- `ALLOWED_DOMAIN` (optional): restrict sign-up to one email domain
- `PORT`: set by the host

## Run it
Requires `g++` with C++17. From the repo's top folder:

**Web app**
```
g++ -std=c++17 -pthread backend/server.cpp -o server
./server
```
Then open `http://localhost:8080` in your browser.

**Command line**
```
g++ backend/main.cpp -o app
./app Aarav
```

## API
- `POST /sendcode` emails a verification code to an address.
- `POST /checkcode` checks the code before the profile step.
- `POST /signup` creates an account (needs a verified code) and logs you in.
- `POST /login` and `POST /logout` manage the session.
- `GET /me` returns your profile.
- `GET /matches` returns ranked matches with scores and reasons.
- `GET /groups?size=3` or `size=4` returns the best groups with a weakest-pair score.
- `GET /almost` returns near misses with what to adjust.
- `POST /swipe`, `POST /groupswipe` and `POST /almostswipe` record a swipe and return `{"match": true}` or `{"match": false}`.

## User data format
Seed profiles are one per line in `data/users.txt`:

```
name area minBudget maxBudget sleepHour cleanliness(1-5) smoker okWithSmoker pets okWithPets
```

Accounts created through sign-up are saved to `data/accounts.txt` (not committed to Git) in the same format, with a salt and password hash after the name:

```
username salt hash emailHash area minBudget maxBudget sleepHour cleanliness smoker okWithSmoker pets okWithPets
```

## Planned
- A database for accounts, so they survive restarts
- Edit profile
- Chat between matched users