# Stage 08 — Revisit campaign levels

Base: stages 01–07 over original 4997489dfb4f7f44f130a30d8ddac6d8d62984ac, isolated prerequisite df3557c1980e58a27233b0e52f8a27a22bcc33b7. Author explicitly requested backward navigation in Campaign.

- D08-1 (decided): add Previous / Anterior next to Next / Próxima, unavailable at the first level. Earlier cleared levels remain cleared; Next is enabled after their original success, with no replay requirement. Never advance past the highest unlocked level or the end of the campaign.
- D08-2 (implementation decision): reuse the existing cleared count (ant-campaign), selected level (ant-campaign-level), shared editable campaign colony, and chooseLevel/invalidate flow. Navigation changes only the selected level, stops the current match, clears old results/debug selection, loads the correct map/objective/tips, and ignores asynchronous stale results. The existing storage format, success criterion and campaign content remain unchanged.
- Scope: shared workspace UI and local copy, campaign tutorial text, CSS, spec/README/plan and focused tests. No new selector, engine/API/ISA, campaign fixture or draft schema changes.
- Acceptance: first and final boundaries, blocked forward navigation, navigation after a victory, failed replay without losing progress, actual level/map change, cancellation of an in-flight result, preserved code and selected level, both languages. Native regression plus browser test of previous/next and reload if available.
