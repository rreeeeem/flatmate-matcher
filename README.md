# Flatder

Tinder for flatmates: explainable compatibility matching for **campus students in Pune**.

Create a profile, then swipe through flatmates ranked by compatibility. Each card shows a score out of 100 and a plain-language reason for every factor. Swipe right on someone, and if they swipe right on you too, it's a match. Built in C++ (matching engine and web server) with a small HTML/CSS/JS frontend.

![Flatder swipe screen](docs/image.png)
**Live demo:** https://YOUR-LINK.onrender.com

It runs on a free hosting tier, so the first load can take about a minute, and accounts are cleared whenever the server restarts.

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

## Accounts and swiping
Sign up with a username, a password and your preferences (area, budget range, bedtime, cleanliness, smoking, pets). Cards are shown best match first. Swiping right records a like, and a match happens when the other person has also liked you.

The 10 users in `data/users.txt` are **seed profiles** so a new account has someone to swipe on. Their swipes are simulated: a seed user swipes right if your compatibility score plus a small repeatable variation is at least 60. Real accounts match with each other through real swipes.

## Security
What the app does:
- Passwords are stored as **salted SHA-256 hashes**, never as plain text.
- Sessions use a random token in an **HttpOnly, Secure, SameSite** cookie.
- **Login is rate-limited:** 5 wrong attempts on a username locks it for 10 minutes. Sign-ups are throttled too.
- All input is validated on the server, and request size is limited.
- Responses carry security headers (Content-Security-Policy, X-Frame-Options, X-Content-Type-Options, Referrer-Policy).

Known limits (this is a learning project, not a security-audited product):
- SHA-256 is fast, so a real system should use a slow password hash such as bcrypt or argon2.
- The login lock is per username, so someone could deliberately lock another user out for 10 minutes.
- Sessions, swipes and rate-limit counters are kept in memory and reset when the server restarts.
- There is no email verification yet, so anyone can sign up with any username.
- Please don't reuse a real password.

## Project structure
```
backend/
  matcher.h        matching logic (filters, scoring, explanations)
  accounts.h       password hashing, account file, login sessions
  main.cpp         command-line version
  server.cpp       web server: /signup, /login, /logout, /me, /matches, /swipe
  third_party/     cpp-httplib (HTTP) and picosha2 (SHA-256), single-file libraries
data/users.txt     seed profiles
frontend/index.html  page layout (login, sign-up and swipe views)
frontend/style.css   styling
frontend/auth.js     login and sign-up forms
frontend/app.js      swipe cards, drag handling, match screen
```
## Deployment
The app is containerised with the `Dockerfile` in the repo root and deployed on Render's free tier. The server reads its port from the `PORT` environment variable.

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
- `POST /signup` creates an account and logs you in.
- `POST /login` and `POST /logout` manage the session.
- `GET /me` returns your profile.
- `GET /matches` returns ranked matches with scores and reasons for the logged-in user.
- `POST /swipe` with `target` and `dir` (`left` or `right`) returns `{"match": true}` or `{"match": false}`.

## User data format
Seed profiles are one per line in `data/users.txt`:

```
name area minBudget maxBudget sleepHour cleanliness(1-5) smoker okWithSmoker pets okWithPets
```

Accounts created through sign-up are saved to `data/accounts.txt` (not committed to Git) in the same format, with a salt and password hash after the name:

```
username salt hash area minBudget maxBudget sleepHour cleanliness smoker okWithSmoker pets okWithPets
```

## Planned
- Email verification at sign-up
- A database for accounts, so they survive restarts
- Edit profile
- Chat between matched users