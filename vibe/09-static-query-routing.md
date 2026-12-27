# Stage 09 — Static GET query routing

Base: stages 01–08; isolated prerequisite 1f16bc4f3fca9db286151b9110fc479358f81568. Author reported that Map Editor's Open in Sandbox link, e.g. /sandbox.html?map=donkey-kong.antmap, returned "not found".

- Cause verified: the native server matched the complete request target, including the query string, against the static-file pathname allowlist.
- D09-1: separate the query from the pathname in the static GET branch only. Retain the original browser URL, exact API routes, host/origin validation, and static-file allowlist. The existing JavaScript map-selection flow and save format are unchanged.
- Acceptance: same HTML for /sandbox.html with and without a query; a saved test map appears in native assets; invalid routes and origin remain rejected; browser regression exercises the actual editor button. Test files must be cleaned up. No engine or gameplay changes.
