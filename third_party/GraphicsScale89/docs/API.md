# API

```c
GS89_Spec s;
gs89_identity(&s);
gs89_set_factor_ratio(&s, 2, 1, 2, 1); /* 2x */
gs89_set_percent(&s, 150, 150);          /* 150% */
gs89_set_target(&s, 96, 64);             /* stretch to 96x64 */
gs89_resolve_size(&s, source_w, source_h, &draw_w, &draw_h);
```

`gs89_scale_x/y()` scale anchors, offsets and other visual metrics with the same specification.
