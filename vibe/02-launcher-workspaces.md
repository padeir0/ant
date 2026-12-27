# Stage 02 — Launcher and independent colony drafts

Base: stage 01 patch applied to original commit 4997489dfb4f7f44f130a30d8ddac6d8d62984ac. User authorized this follow-up stage explicitly.

- Index is a menu-only launcher. Sandbox moves to sandbox.html; campaign.html and maps.html remain. Remove the workspace-wide menu; retain a small return link and mobile pane switch in existing title bars.
- Campaign uses its own starter and private autosaved draft (source files, selected class, starting class), across levels and reloads. No sandbox roster, file import/export, or native colony save. Existing shared saved colonies are retained as sandbox data; prior campaign progress is unchanged.
- Sandbox retains independent per-colony drafts and selected colony across visits/switches. Save publishes the draft to the sandbox catalog; if the ID matches a campaign opponent, keep the browser copy rather than overwrite the native fixture. Maps still transfer from Map Editor to Sandbox.
- Preserve core engine, campaign fixtures, ISA, formats, and score conditions. Do not enforce anti-copy security against deliberate manual code entry.
- Validate routes/static dist, draft isolation and recovery, campaign gating, import/paint and viewport browser regression; report any checks blocked by the environment.
