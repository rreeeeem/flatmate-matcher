# Flatmate Matcher

Tinder for flatmates: matching for **campus students in Pune**. Users enter budget, area, sleep time, cleanliness, smoking and pet preferences, and get ranked matches with a score explained factor by factor.

## How it works
1. **Dealbreakers filter first**: different area, non-overlapping budgets, smoking or pet conflicts.
2. **Remaining users are scored out of 100**: budget overlap (30), sleep schedule (25), cleanliness (25), smoking habits (10), pets (10).
3. **Each match shows why** it scored what it did.

## Run
    g++ main.cpp -o app
    ./app Aarav

## Planned
- Chat between matched users
- Swipe right / "It's a match!" flow
- Web interface and real accounts
