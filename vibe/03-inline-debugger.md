# Stage 03 — Inline ant debugger

Base: stages 01 and 02 applied to 4997489dfb4f7f44f130a30d8ddac6d8d62984ac. User explicitly authorized this follow-up.

- Click an ant to enter the editor debugger and pause automatic playback. No separate Debug tab. Highlight the 1-based source line of its next instruction; update on Step/Run from the actual frame. Display registers and memory simultaneously, plus ant identity, energy, position, IP, radius, inbox count, birth cycle and match faults.
- Inspect exact source submitted to start, independently of the editable draft, identifying by team and class declaration rather than filename. Read-only; restore previous editable file, selection and scroll on deselection. Never save debug text into the colony draft. Clear on explicit deselect, empty tile, repeated selection, Escape, reset, invalidation or removed ant.
- Sandbox supports both teams; Campaign opponent source is hidden to preserve the existing private-solution policy, while VM state remains inspectable. Retain Stats fault details. Mobile exposes step controls in the debug bar.
- Scope: browser UI, source mapping helper, route/distribution wiring, relevant tests/spec. No C engine/API/ISA changes.
- Validate native API's actual source lines/register/memory data, snapshots and selection cases, JS, routes, parity and static distribution; Playwright tests cover integrated inspector, stepping, alternate team/class, deselect/reset, restoration and campaign.
