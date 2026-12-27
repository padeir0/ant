# Stage 01 — Web interface
Base: 4997489dfb4f7f44f130a30d8ddac6d8d62984ac. Scope: the ten explicit user requirements and browser-facing packaging.

- Own root HTML routes, web UI/style/map/docs, native static route whitelist, dist packaging, UI-related tests and documentation.
- Keep native engine and protocol unchanged: start payload and step frames from src/antWeb.h / src/antReport.h; .ant and antmap 1 formats.
- Campaign: two panes, objective, hints, documentation and result; Next disabled until the fixed campaign run passes. No sandbox overrides.
- Sandbox: Editor, Colony, Match, Debug, Stats, Docs; import map or colony; no cluttered settings on the board.
- Map Editor: visual paint palette, spawn relocation, dimensions and cycles, import/export/save and test in Sandbox.
- Test all existing map round trips and instruction examples against assembler, native routes, existing suites and archived Wasm parity. Browser regression suite must verify viewport layouts, campaign gating, paint and import flows; if browser unavailable, report pending.
- Deliver patch, report, checkpoint from isolated worktree; no publication or application to original repository.
