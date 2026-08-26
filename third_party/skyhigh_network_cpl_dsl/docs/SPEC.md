# CPL mini-spec

CPL describes named control profiles over a host. A profile contains an optional target, modules, state overlays and event rules.

## Grammar sketch

```ebnf
program      = { profile } ;
profile      = "profile" "(" atom ")" "on" "(" atom ")" ":" NEWLINE INDENT body DEDENT ;
body         = { target_decl | module_decl | state_decl | rules_decl | NEWLINE } ;
target_decl  = "target" ":" "(" atom ")" NEWLINE ;
module_decl  = ident ":" [ "(" atom ")" ] NEWLINE [ INDENT { assign } DEDENT ] ;
assign       = ident "=" value NEWLINE ;
state_decl   = "state" "(" atom ")" ":" NEWLINE INDENT { state_patch } DEDENT ;
state_patch  = ident ":" NEWLINE INDENT { assign } DEDENT ;
rules_decl   = "rules" ":" NEWLINE INDENT { rule } DEDENT ;
rule         = "on" "(" atom ")" ":" "_perform:execute_" "(" atom ")" NEWLINE ;
```

## Runtime actions

Supported actions are:

```txt
enter STATE
exit STATE
module.key=value
```

## Value model

Assignment values are classified at runtime:

```txt
72      -> fixed value 72.0000 internally
2.2     -> fixed value 2.2000 internally
0.08    -> fixed value 0.0800 internally
right   -> symbol
90deg   -> symbol
```

The runtime prints fixed values without unnecessary trailing zeroes.
