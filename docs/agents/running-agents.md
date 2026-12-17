# Running agents

<!-- SPDX-License-Identifier: CC-BY-SA-4.0 -->

For the session that hands tickets to agents in worktrees and lands what they commit.

- **One ticket, one fresh context.** An issue carries its own decisions, so start from the issue and clear when its commit has landed. A session that runs ticket after ticket re-reads everything that came before at every step.
- **The brief is short.** It holds the ticket's text, saved to a file; the commit to start from; the decisions already made with the owner; what is particular to this ticket, to get right and to keep out of; and one line: follow `docs/agents/worktree.md`. What that file says is left out of the brief.
- **Tickets that change the same module, or its tests, run one after the other.** The second starts from the first's commit. The spec and `CONTRIBUTING.md` are changed by nearly every ticket, and git joins those unless two change one paragraph.
- **Read before landing.** The agent's report is its account. Read the diff of `lib/`, `src/` and the workflows, and look at each picture that changed, as a photographer reading the guide would.
- **Land with `tools/land.sh <commit>`.** It puts the commit on `main`, runs the whole check, pushes, waits for GitHub's workflows and prints how each ended. If it says the commit clashes, send the agent the list of files and what has landed since, and have it rebase.
- **To the owner.** Lead with what went past the ticket. A figure is run or read before it is told. A decision put to the owner says what happens today, what a yes changes and what it costs.
