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

Stage 05 (05-remove-redundant-operand.md): user explicitly reversed D04-2 (D05-1). Remove the redundant tile-energy built-in, restore stock reads to food[0,0], and retain all other stage 04 behavior. D05-2: before suggesting or implementing any ISA extension, inspect existing instructions/operands and challenge redundancy; show the existing equivalent, and only proceed with an explicit concrete semantic or execution-cost justification. Do not add aliases by default.

Stage 06 (06-bilingual-tutorial.md): author requested a starting-menu tutorial for the interface and assembly, using the Grades spotlight style and English/Brazilian Portuguese. Reuse the real workspace in a read-only isolated demonstration and teach the existing ISA with compilable exercises; no engine, storage synchronization or gameplay changes. Verify native/static routing, recorded frames, lesson code, language switching and browser layout.

Stage 07 (07-global-language.md): author requested a single English / Brazilian Portuguese choice on the starting menu for every web interface, superseding the stage 06 tutorial-only selector. Localize workspace copy, dynamic states, level names, tips, and all 47 instruction descriptions without altering the ISA or saved game formats. One shared browser preference with legacy fallback; no selector elsewhere. Native/static and localization tests plus browser verification when available.

Stage 08 (08-campaign-navigation.md): author requested revisiting earlier campaign levels. Add a bilingual Previous button; preserve the number of cleared levels and selected-level storage, shared campaign draft, and existing Next unlock condition. Changing levels cancels the active run and invalidates stale responses. No ISA, maps, engine, or storage schema changes.

Stage 09 (09-static-query-routing.md): fix the native server's 404 for the Map Editor's Open in Sandbox link. Match the pathname for allowlisted static GET files without consuming the browser query; keep exact API routes and existing request validation. Regression: save a temporary map, load the query-bearing Sandbox page, then confirm it in native assets.
