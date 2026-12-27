# Ant — web interface refactor
Base: 4997489dfb4f7f44f130a30d8ddac6d8d62984ac (main, clean extracted repository).
Specification: spec.md §9 and the Web interface subsection. User authorized a single coordinated UI refactor.

| Decision | Status | Basis |
|---|---|---|
| Separate campaign, sandbox and visual map editor pages | DECIDED | User brief |
| Windows 98-inspired gray/teal theme, based on grades | DECIDED | User brief |
| Two-column campaign, Next only after success, docs/tips, visual results | DECIDED | User brief |
| Visual map painting and sandbox imports/tab organization | DECIDED | User brief |
| Shared dependency-free JS shell; three actual HTML entry points | Implementation choice | Existing static/native/Wasm architecture |
| Preserve formats, C engine, simulation rules, native saves and browser storage | Implementation choice | Scope and existing contracts |

Stage 01 (01-web-refactor.md): implement, validate, deliver isolated patch. Do not change the engine, language, opponents, campaign maps, competitive balance or roster. Browser visual verification remains a separate acceptance check.

Stage 02 (02-launcher-workspaces.md): user requested a launcher-only index, removal of the persistent workspace menu, and independent campaign/sandbox editing. Authorized as a follow-up patch to stage 01. No engine changes. Browser verification remains pending.

Stage 03 (03-inline-debugger.md): user requested a debugger integrated into the Editor, with live instruction highlighting and simultaneous ant state, replacing the Debug tab. Authorized as a follow-up to Stage 02. No engine or API changes.

Stage 04 (04-move-tile-energy-colonies.md): author confirmed optional commit-time movement status (D04-1), replaced the proposed curr-tile opcode with the live read-only tile-energy operand (D04-2), requested complete query FIELD documentation (D04-3), and authorized simplification of bundled colony policies (D04-4). Authorized follow-up to stages 01–03. Preserve movement priority, fees, formats, draft storage, colony strategies, maps and campaign criteria. Tests must cover old/new syntax, actual commit outcomes, live values, all query fields and the full shipped roster. Rebuild WebAssembly before static deployment; no new opcode or language library.
