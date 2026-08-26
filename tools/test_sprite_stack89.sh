#!/usr/bin/env bash
set -e
cd "$(dirname "$0")/.."
./build_headless_gcc.sh >/dev/null
OBJLIST=build/obj_linux/objects_linux.txt
objs=""
while IFS= read -r o; do
  case "$o" in
    *third_party_SpriteAsset89_*|*third_party_AssetRoute89_*|*third_party_SpriteVerbs89_*|*third_party_imgcc0_*)
      case "$o" in *adapters_ddsl2*) ;; *) objs="$objs $o" ;; esac ;;
  esac
done < "$OBJLIST"
gcc -std=c89 -pedantic-errors -Wall -Wextra -Werror \
  $(tr '\n' ' ' < includes_common.txt) \
  tools/test_sprite_stack89.c $objs -o build/test_sprite_stack89
./build/test_sprite_stack89
