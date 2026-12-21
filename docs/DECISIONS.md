# Design decisions

## Why filter first, then score
Dealbreakers (different area, no budget overlap, smoking or pet conflicts, cleanliness more than 3 apart) are rules, not preferences. Scoring them would let a great sleep match "make up" for a smoking conflict. So pairs are filtered first and only compatible pairs are scored out of 100.

## Weights
Sleep schedule 35, budget overlap 25, cleanliness 20, smoking habits 10, pets 10. Sleep is weighted highest because it is the habit flatmates feel every day. These weights are hand-tuned for the sample data and are not learned from real outcomes, so the first improvement with real users would be to calibrate them from who actually stays matched.

## Sleep distance is circular
Bedtimes wrap around midnight, so the gap between 23:00 and 01:00 is 2 hours, not 22. A gap of 4 hours or more scores zero for sleep.

## Groups: why the weakest pair
A flat works only if every pair works. Scoring a group by its average hides one terrible pair behind several good ones, so a group's score is its **minimum** pairwise score (a max-min objective), with the average as a tie-breaker.

## Groups: why checking pairs is enough for budgets
Budgets are intervals. For intervals on a line, if every two of them overlap then all of them share a common point (Helly's theorem in one dimension). So pairwise budget checks are enough, and the group's shared budget range is computed afterwards.

## Groups: search and its trade-off
The search is a backtracking search over the 25 best matches for the user. A branch is dropped as soon as one pair is a dealbreaker, or when its weakest pair is already below the current top-5. With 25 candidates there are at most 300 pairs of candidates for groups of 3 and 2,300 triples for groups of 4. The trade-off is that a group containing someone ranked below 25th for the user is never considered, so the result is optimal among the user's top 25 candidates and not over everyone.

## Counterfactual explanations
For people who were filtered out, the app finds the smallest change to the user's own flexible preferences that would remove the dealbreaker (budget, or a cleanliness gap just over the limit) and reports the score after that change. The score comes from running the real scoring code on a copy of the profile with the change applied, so the explanation can't disagree with the actual rules. Area, smoking and pets are never suggested as changes. Suggestions that would score below 40 are dropped.

## Swipes and matches
A pair is a match when both people swiped right. A group is a match when every other member is interested. Because the sample users are fake, their swipes are simulated from the compatibility score plus a small repeatable variation. Swipes live in memory and reset on restart.

## Known limits
- Accounts, sessions, swipes and rate-limit counters are in memory or in a flat file, so the free hosting tier loses them on restart. A database is the next step.
- SHA-256 with a salt is not a slow password hash. A real system should use bcrypt or argon2.
- Weights are hand-tuned, not learned.