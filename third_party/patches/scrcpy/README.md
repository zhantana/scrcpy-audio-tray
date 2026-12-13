# Local scrcpy patch series

The upstream source is a Git submodule at `third_party/scrcpy`. Keep that checkout clean.

Local patches are stored here in deterministic application order. Every patch must:
- correspond to an accepted OpenSpec change;
- include a clear rationale and affected upstream files;
- apply cleanly to the pinned submodule commit;
- preserve upstream copyright/license notices;
- include host/server protocol impact, tests, and rollback notes;
- be recorded in `manifest.yml` with a SHA-256 hash.

Do not commit edits made directly inside the submodule checkout. Generate a patch against the pinned upstream commit and add it here only after its OpenSpec gate is satisfied.

No local scrcpy source patches have been added yet.
