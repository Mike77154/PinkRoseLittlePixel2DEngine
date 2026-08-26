# Final phase notes

This pass converts the console backend tree from a flat mirror into a taxonomy that the repo can actually live with.

- Canonical console backend sources now live under `public_native/`, `experimental_public/` and `gated/`.
- Legacy flat source names remain as compatibility wrappers so old scripts do not break.
- `CONSOLE_BACKEND_SOURCES.mk` files list canonical sources for new integrations.
- `CONSOLE_BACKEND_MATRIX.{md,json}` document why each console lands in its bucket.
- This pass does not merge the lego blocks: `img`, `gr-apix`, `grv`, `rendimental` and `vs2d` remain decoupled.
