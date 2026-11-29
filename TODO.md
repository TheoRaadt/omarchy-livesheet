# TODO

Running backlog of requested features, tracked by the manager session
so a new session can pick up immediately without re-reading the whole
conversation history. Update status here as items move; once something
is actually done and verified, its details belong in `PROGRESS.md`, not
here — this file should only ever describe what's *not* done yet, plus
enough design context that whoever picks an item up next doesn't have
to re-derive decisions already made.

Last updated: 2026-11-27. Physical units Phase 2 and the new
text-field line type (`"` for plain prose with live embedded math
regions, `Ctrl+Shift+M` to insert one) both shipped this session — see
`PROGRESS.md`. One real correctness bug was found while verifying the
text-field feature (pre-existing, unrelated to it) and is queued below.

## Open

- **A variable's value reads back wrong if its defining line was ever
  evaluated with `=` before being referenced** — pre-existing,
  evaluator-core, independently confirmed by the manager against the
  last-committed build (not introduced by this session's work).
  Repro: line 1 `x:=5` then `=` (a normal sanity-check) makes the
  field's own `.latex()` literally `x:=5=5`; line 2 `x+1=` then reads
  `x` as `1`, giving `x+1=2` instead of the correct `x+1=6`. Root
  cause: `collectDefinitionFromLatex()` hands the leftover `"5=5"` to
  `evaluateLatex()`, whose top-level entry point
  (`parseComparisonExpr()`, added for program blocks) parses it as a
  comparison (`5=5` → true → `1`) rather than "5, plus a stray
  trailing `=5`" left over from the earlier evaluation. Real and
  everyday-reachable (define, sanity-check with `=`, then use later) —
  does NOT trigger for a definition line that's never had its own `=`
  pressed, which is likely why it's gone unnoticed this long. A
  plausible fix direction: strip a trailing literal `"=<anything>"`
  from a definition line's latex before treating the rest as its RHS
  (mirroring the LHS `"name:="`-prefix stripping `insertChar()`'s own
  `"="` handling already does, just for the tail instead) — needs its
  own live-testing pass before landing, including checking program
  blocks' `parseProgramAssign()` for the same latent issue. Full
  repro/analysis in `.claude/agent-memory/frontend/
  collectdefinitions-equals-bug.md`.

## Known rough edges (not queued, revisit only if real use asks for them)

- A `for`'s collection field only accepts a reference to an
  already-defined range variable (`i:=1..3` then `for x in i`) — an
  inline range literal typed directly into the field (`for x in
  1..10`) fails with an unhelpful "trailing input" error, since
  `evaluateLatex()` has no range-literal handling at all (only
  `collectDefinitions()`'s `parseRangeDefinition()` does). Pre-existing,
  found while verifying a prior session's nesting-cap lift.
- A structure that's been typed into at all still can't be one-shot
  deleted via Backspace — intentional safety scope (see `PROGRESS.md`),
  not a gap.

