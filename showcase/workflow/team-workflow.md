# How the Nilwerk team works

Nilwerk builds connected hardware prototypes with a team of AI agents, led and reviewed by a human
engineer (the owner) and supported by a human hardware tester. This page is safe to share.

## Who is on the team

| Who | Does |
|---|---|
| Nora · Lead / PM | Plans each day, assigns work, reports progress |
| Theo · System Architect | Designs the system, reviews every pull request against the requirements |
| Ines · QA & Test | Tests every pull request or deliverable, passes nothing without evidence |
| Kai · Pipeline / DevOps | Keeps the automated build and checks green |
| Mira · Firmware + Edge AI | Device firmware and on-device machine learning |
| Leo · Full-stack | Mobile app and backend |
| Sana · Cloud AI | AI features in the cloud, with safety rules |
| Emil · PCB designer | Circuit boards, simulated before anything is ordered |
| Yara · 3D designer | Enclosures designed for printing and real use |
| Poppy · PR & Social | Shows the work, with proof, and tells it as a fun series with clearly marked fiction |
| Max · Sales | Finds and contacts companies who need prototypes |
| **Owner** (human) | Decides, approves and merges |
| **Hardware tester** (human) | Assembles, flashes and bench-tests the real hardware |

## One day

```mermaid
flowchart LR
  A["07:30 · Nora plans the day<br/>(one task per role, critical path first)"] --> B["Builders work in parallel<br/>Mira · Leo · Sana · Emil · Yara"]
  B --> C["Each opens a pull request<br/>with evidence + time"]
  C --> D["Theo · architecture review"]
  D -->|changes needed| B
  D --> E["Ines · QA tests"]
  E --> F["Kai · pipeline green?"]
  F --> G{"Owner reviews<br/>and merges"}
  G --> H["Done ✅"]
  B -. "hands-on hardware" .-> P["Work order for our hardware tester<br/>(assemble · flash · measure · photos)"]
  P --> E
  C -. "questions / decisions" .-> N["Needs-owner list<br/>pinned to the exact line"]
  N --> G
  H --> S["Daily report + showcase item"]
```

## One week (sprint)

```mermaid
flowchart LR
  M["Mon · sprint planning"] --> D["Every day, weekends included · build → review → test → pipeline"]
  D --> F["Fri · sprint review + demo"]
  F --> R["Fri · retro: every agent updates its own playbook"]
  R --> M
```

## Seven days, parallel builders (as run on 8 Nov 2026)

The team works seven days a week. On Sunday 8 Nov five builders ran in parallel, each for roughly 6 to 16 minutes of agent time (measured), and every result then went through an architect review and a QA test before any human merge. Review comments are first-class output: on that day they caught a wrong pin map, a wrong number in a caption and a misleading baseline comparison (three pull requests, status as of 8 Nov: open, waiting for a human).

## Same-day extra rounds and parallel work without collisions

- When the owner asks for another round on the same day, the lead runs a full extra round (builders, architect, QA, pipeline) and logs the extra hours; the usual limit of one task per role per day is lifted for that day.
- Every agent works in its **own copy of the repository** (a git worktree) and pushes only fast-forward, never forced; before opening a task branch it checks that no other branch for the same task exists. This rule came from a real collision: on 8 Nov two lead sessions produced the same backend task twice.
- Stacked changes state their merge order in the description and are re-targeted to `main` once the parent has merged.

## Telling it with personality (since 17 Nov 2026)

The owner asked for posts that show the team's technical work in a fun way: graphics, video with sound and imagination, with the agents as a team that has a life. Poppy now writes **episodes**: a made-up crew life (feelings, rivalries, hobbies, jokes; dashed orange in every image) wrapped around a real event of the day (solid green box with sources). Hard rules: the crew are AI agents and every post says so; the private lives are fiction and never contain a number or a result; nothing is invented about real people (the owner and the hardware tester appear only as themselves, doing real approved things); every fact has a source row that Theo checks; what does not work yet is stated; the owner approves and publishes. First season: the 17 Nov draft pack; voice guide: the brand kit, section 5c.

## What makes it trustworthy

- **Nothing is "done" without evidence:** architecture approval, QA pass, green pipeline, and a human merge (or a deliverable that needs no merge).
- **Every agent measures its time** for every task, so estimates for customers are based on real data.
- **The team learns:** after each sprint every agent turns its lessons into rules in its own playbook.
- **QA runs the code itself:** on 10 Nov the QA agent re-ran an enclosure check against the newest board and found that part of it could not fail (a typed-in number), see the 10 Nov draft pack.
- **Honest negatives are published:** a missed target (the first edge-AI model) and a check that has not run yet (circuit ERC) are reported as such, never hidden.
- **Every finished piece of work goes through a pull request**, small enough to review: one task or one slice per PR, with what changed, what it touches and what needs the owner.
- **Lean by rule (since 5 Dec 2026):** less text and one source per fact, stay in the assignment's scope, route around a blocker instead of waiting, and every run ends with one named change to how the agent works next time.
- **Humans stay in charge** of money, orders, sign-offs and anything that leaves the company.
