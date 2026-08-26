#include "vngn_catalog.h"

static const char *g_vngn_opcode_names[] = {
    "INVALID",
    "SCRIPT",
    "VERSION",
    "TITLE",
    "AUTHOR",
    "LANG",
    "NAMESPACE",
    "REQUIRE",
    "PRAGMA",
    "SECTION",
    "INCLUDE",
    "IMPORT",
    "PROFILE",
    "DEFINE",
    "DEFAULT",
    "CONST",
    "CHARDEF",
    "IMAGEDEF",
    "STYLEDEF",
    "LABEL",
    "ENTRY",
    "JUMP",
    "CALL",
    "RETURN",
    "END",
    "EXIT",
    "NOOP",
    "IF",
    "ELIF",
    "ELSE",
    "ENDIF",
    "SWITCH",
    "CASE",
    "DEFAULTCASE",
    "ENDSWITCH",
    "WHILE",
    "ENDWHILE",
    "LOOP",
    "ENDLOOP",
    "BREAK",
    "CONTINUE",
    "MENU",
    "ENDMENU",
    "OPTION",
    "CHOICE",
    "INPUT",
    "PROMPT",
    "TIMEDCHOICE",
    "ENABLE_OPTION",
    "DISABLE_OPTION",
    "DEFAULT_OPTION",
    "MODE",
    "SAY",
    "NARRATE",
    "THOUGHT",
    "CENTERED",
    "APPEND",
    "NEWLINE",
    "PAGEBREAK",
    "WAIT_INPUT",
    "CLEAR_TEXT",
    "NAMEBOX",
    "WINDOW",
    "WINDOW_SHOW",
    "WINDOW_HIDE",
    "TEXT_SPEED",
    "FONT",
    "COLOR",
    "RUBY",
    "EMPHASIS",
    "SCENE",
    "SHOW",
    "HIDE",
    "BACKGROUND",
    "FOREGROUND",
    "SPRITE",
    "PORTRAIT",
    "CG",
    "VIDEO",
    "MASK",
    "SHADE",
    "CLEAR_LAYER",
    "LAYER",
    "ZORDER",
    "AT",
    "POS",
    "MOVE",
    "TWEEN",
    "TRANSITION",
    "CAMERA",
    "PAN",
    "ZOOM",
    "ROTATE",
    "SHAKE",
    "BGM",
    "BGM_QUEUE",
    "BGM_STOP",
    "BGM_FADE",
    "SFX",
    "SFX_STOP",
    "VOICE",
    "VOICE_STOP",
    "AMBIENT",
    "AMBIENT_STOP",
    "VOLUME",
    "PAN_AUDIO",
    "DUCK_AUDIO",
    "AUDIO_BUS",
    "SET",
    "SET_LOCAL",
    "SET_GLOBAL",
    "SET_PERSIST",
    "FLAG",
    "UNFLAG",
    "TOGGLE",
    "INC",
    "DEC",
    "RANDOM",
    "SEED",
    "ARRAYSET",
    "MAPSET",
    "SAVEPOINT",
    "CHECKPOINT",
    "LOADPOINT",
    "AUTOSAVE",
    "ROLLBACK_MARK",
    "HISTORY",
    "SKIPMODE",
    "AUTO_MODE",
    "UI_SHOW",
    "UI_HIDE",
    "CURSOR",
    "HOTSPOT",
    "NOTIFY",
    "LOG",
    "MACRO",
    "ENDMACRO",
    "USE",
    "EXPAND",
    "EMIT",
    "NATIVE",
    "PLUGIN",
    "BIND",
    "ALIAS",
    "HOSTCALL",

};

int vngn_stricmp(const char *a, const char *b)
{
    unsigned char ca;
    unsigned char cb;

    if (a == NULL && b == NULL) {
        return 0;
    }
    if (a == NULL) {
        return -1;
    }
    if (b == NULL) {
        return 1;
    }

    while (*a && *b) {
        ca = (unsigned char)tolower((unsigned char)*a);
        cb = (unsigned char)tolower((unsigned char)*b);
        if (ca != cb) {
            return (int)ca - (int)cb;
        }
        ++a;
        ++b;
    }

    ca = (unsigned char)tolower((unsigned char)*a);
    cb = (unsigned char)tolower((unsigned char)*b);
    return (int)ca - (int)cb;
}

const char *vngn_opcode_name(VngnOpcode op)
{
    if ((int)op < 0 || op >= VNGN_OP__COUNT) {
        return "INVALID";
    }
    return g_vngn_opcode_names[(int)op];
}

VngnOpcode vngn_opcode_from_canonical(const char *name)
{
    int i;

    if (name == NULL) {
        return VNGN_OP_INVALID;
    }

    for (i = 1; i < VNGN_OP__COUNT; ++i) {
        if (vngn_stricmp(name, g_vngn_opcode_names[i]) == 0) {
            return (VngnOpcode)i;
        }
    }
    return VNGN_OP_INVALID;
}
