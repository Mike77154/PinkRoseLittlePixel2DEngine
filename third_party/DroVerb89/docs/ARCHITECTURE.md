# Architecture

`show` is intentionally Ren'Py-like: a high-level request for a displayable, routed by providers. `draw` is intentionally Pygame-like: a high-level drawing request whose first noun is a primitive figure. The macro and noun remain separate (`draw` + `rect`, never hardcoded `draw_rect`).
