#include "nakama_camera_dsl/nakama_camera_dsl.h"

typedef struct nkd_kw_pair_s {
    const char *name;
    int token;
} nkd_kw_pair;

static const nkd_kw_pair nkd_keywords[] = {
    { "scene", NKD_T_KW_SCENE },
    { "tick", NKD_T_KW_TICK },
    { "end", NKD_T_KW_END },
    { "repeat", NKD_T_KW_REPEAT },
    { "camera", NKD_T_KW_CAMERA },
    { "use", NKD_T_KW_USE },
    { "viewport", NKD_T_KW_VIEWPORT },
    { "perspective", NKD_T_KW_PERSPECTIVE },
    { "ortho", NKD_T_KW_ORTHO },
    { "orbit", NKD_T_KW_ORBIT },
    { "pos", NKD_T_KW_POS },
    { "position", NKD_T_KW_POSITION },
    { "move", NKD_T_KW_MOVE },
    { "target", NKD_T_KW_TARGET },
    { "lookat", NKD_T_KW_LOOKAT },
    { "rot", NKD_T_KW_ROT },
    { "rotation", NKD_T_KW_ROTATION },
    { "turn", NKD_T_KW_TURN },
    { "yaw", NKD_T_KW_YAW },
    { "pitch", NKD_T_KW_PITCH },
    { "roll", NKD_T_KW_ROLL },
    { "zoom", NKD_T_KW_ZOOM },
    { "let", NKD_T_KW_LET },
    { "set", NKD_T_KW_SET },
    { "add", NKD_T_KW_ADD },
    { "print", NKD_T_KW_PRINT }
};

int nkd_registry_keyword(const char *text)
{
    int i;
    int count;
    count = (int) (sizeof(nkd_keywords) / sizeof(nkd_keywords[0]));
    for (i = 0; i < count; ++i) {
        if (nkd_text_eq(nkd_keywords[i].name, text)) {
            return nkd_keywords[i].token;
        }
    }
    return NKD_T_IDENT;
}

int nkd_registry_mode_from_token(int token_type)
{
    if (token_type == NKD_T_KW_PERSPECTIVE) {
        return NKD_MODE_PERSPECTIVE;
    }
    if (token_type == NKD_T_KW_ORTHO) {
        return NKD_MODE_ORTHO;
    }
    if (token_type == NKD_T_KW_ORBIT) {
        return NKD_MODE_ORBIT;
    }
    return NKD_MODE_NONE;
}

int nkd_registry_mode_from_text(const char *text)
{
    if (nkd_text_eq(text, "perspective")) {
        return NKD_MODE_PERSPECTIVE;
    }
    if (nkd_text_eq(text, "ortho")) {
        return NKD_MODE_ORTHO;
    }
    if (nkd_text_eq(text, "orbit")) {
        return NKD_MODE_ORBIT;
    }
    return NKD_MODE_NONE;
}
