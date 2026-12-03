<!---
Thank you for contributing to SE1, the unified Serious Engine 1 fork.

AI tools may help with code and may author commits here, but every commit they
touched needs an `Assisted-by: AGENT:MODEL` trailer (e.g.
`Assisted-by: Claude:claude-opus-5-5`), and the change must still be reviewed and
understood by the human submitting it. Do not use `Co-Authored-By` for AI.

We require linear history, so no merge commits are allowed. Rebase your branch
instead.

Commits and pull requests are titled `area: what it does` (`engine: ...`,
`editors: ...`, `ci: ...`), in the present tense, with a body that says why. Docs
and tests that the change affects go in the same commit. Never commit retail game
data, and never change a frozen entity ID (AGENTS.md, Hard constraints).
-->

## Description

What does this change do, and why? Reference the issue it addresses
(`Refs #123`).

## Testing

How was it built and tested (`tools/check.sh`, with or without the installed
games)? Say what could not be tested, and why.

## Checklist

- [ ] Every commit that AI touched carries an `Assisted-by: AGENT:MODEL` trailer,
      and no `Co-Authored-By` credits an AI.
- [ ] `tools/check.sh` passes, or the parts that could not run are listed above.
- [ ] Commit messages are `area: summary` with a body, and the branch has linear
      history, with no merge commits.
- [ ] No retail game data, and no frozen entity, property or state ID changed.
