# Flatder

Tinder for flatmates: explainable compatibility matching for **campus students in Pune**.

Pick a profile, and Flatder ranks compatible flatmates with a score out of 100 and a plain-language reason for every factor. Built in C++ (matching engine and web server) with a small HTML/JS frontend.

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

## Project structure
```
backend/
  matcher.h        matching logic (filters, scoring, explanations)
  main.cpp         command-line version
  server.cpp       web server with /users and /matches endpoints
  third_party/     cpp-httplib (single-file HTTP library)
data/users.txt     sample users
frontend/index.html  web page
```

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
- `GET /users` returns all user names.
- `GET /matches?name=Aarav` returns ranked matches with scores and reasons.

## User data format
One user per line in `data/users.txt`:

```
name area minBudget maxBudget sleepHour cleanliness(1-5) smoker okWithSmoker pets okWithPets
```

## Planned
- Swipe right and "It's a match!" flow
- Chat between matched users
- User sign-up and saved profiles