#include "vngn_vm.h"

static const char *vngn_text_or_empty(const VngnSymtab *symtab, int sym)
{
    const char *text;
    text = vngn_symtab_text(symtab, sym);
    return text != NULL ? text : "";
}

static void vngn_trim_copy(char *dst, int cap, const char *src)
{
    int i;
    int len;
    const char *start;
    const char *end;
    int quote;

    if (cap <= 0) {
        return;
    }

    if (src == NULL) {
        dst[0] = '\0';
        return;
    }

    start = src;
    while (*start == ' ' || *start == '\t' || *start == '\r') {
        ++start;
    }

    end = start + strlen(start);
    while (end > start && (end[-1] == ' ' || end[-1] == '\t' || end[-1] == '\r')) {
        --end;
    }

    if (end > start && (*start == '"' || *start == '\'') && end[-1] == *start) {
        quote = (int)(unsigned char)*start;
        ++start;
        --end;
        VNGN_UNUSED(quote);
    }

    len = (int)(end - start);
    if (len >= cap) {
        len = cap - 1;
    }
    for (i = 0; i < len; ++i) {
        dst[i] = start[i];
    }
    dst[len] = '\0';
}

static void vngn_split_say(const char *raw, char *speaker, int speaker_cap, char *text, int text_cap)
{
    const char *p;
    const char *start;
    const char *after_first;
    int quote;
    int len;
    int i;

    speaker[0] = '\0';
    text[0] = '\0';

    if (raw == NULL) {
        return;
    }

    p = raw;
    while (*p == ' ' || *p == '\t' || *p == '\r') {
        ++p;
    }

    if (*p == '"' || *p == '\'') {
        quote = (int)(unsigned char)*p;
        ++p;
        start = p;
        while (*p && *p != (char)quote) {
            if (*p == '\\' && p[1] != '\0') {
                ++p;
            }
            ++p;
        }
        len = (int)(p - start);
        if (len >= speaker_cap) {
            len = speaker_cap - 1;
        }
        for (i = 0; i < len; ++i) {
            speaker[i] = start[i];
        }
        speaker[len] = '\0';
        if (*p == (char)quote) {
            ++p;
        }
    } else {
        start = p;
        while (*p && *p != ' ' && *p != '\t' && *p != '\r') {
            ++p;
        }
        len = (int)(p - start);
        if (len >= speaker_cap) {
            len = speaker_cap - 1;
        }
        for (i = 0; i < len; ++i) {
            speaker[i] = start[i];
        }
        speaker[len] = '\0';
    }

    after_first = p;
    while (*after_first == ' ' || *after_first == '\t' || *after_first == '\r') {
        ++after_first;
    }
    vngn_trim_copy(text, text_cap, after_first);
}

static int vngn_var_find(VngnVm *vm, int name_sym)
{
    int i;
    for (i = 0; i < vm->var_count; ++i) {
        if (vm->vars[i].name_sym == name_sym) {
            return i;
        }
    }
    return -1;
}

static int vngn_var_set(VngnVm *vm, int name_sym, long value)
{
    int i;

    i = vngn_var_find(vm, name_sym);
    if (i >= 0) {
        vm->vars[i].value = value;
        return VNGN_OK;
    }

    if (vm->var_count >= VNGN_MAX_VARS) {
        return VNGN_ERR;
    }

    vm->vars[vm->var_count].name_sym = name_sym;
    vm->vars[vm->var_count].value = value;
    vm->var_count += 1;
    return VNGN_OK;
}

static int vngn_exec_set(VngnVm *vm, const char *raw)
{
    const char *p;
    const char *name_start;
    int name_len;
    char name_buf[128];
    char value_buf[128];
    int i;
    int name_sym;
    long value;

    if (raw == NULL) {
        return VNGN_ERR;
    }

    p = raw;
    while (*p == ' ' || *p == '\t' || *p == '\r') {
        ++p;
    }

    name_start = p;
    while (*p && *p != ' ' && *p != '\t' && *p != '\r' && *p != '=') {
        ++p;
    }
    name_len = (int)(p - name_start);
    if (name_len <= 0 || name_len >= (int)sizeof(name_buf)) {
        return VNGN_ERR;
    }

    for (i = 0; i < name_len; ++i) {
        name_buf[i] = (char)tolower((unsigned char)name_start[i]);
    }
    name_buf[name_len] = '\0';

    while (*p == ' ' || *p == '\t' || *p == '\r') {
        ++p;
    }
    if (*p == '=') {
        ++p;
    }
    while (*p == ' ' || *p == '\t' || *p == '\r') {
        ++p;
    }

    vngn_trim_copy(value_buf, (int)sizeof(value_buf), p);
    value = strtol(value_buf, NULL, 10);
    name_sym = vngn_symtab_intern(vm->symtab, name_buf);
    if (name_sym < 0) {
        return VNGN_ERR;
    }
    return vngn_var_set(vm, name_sym, value);
}

void vngn_vm_init(VngnVm *vm,
                  const VngnProgram *program,
                  VngnSymtab *symtab,
                  VngnBindings *bindings,
                  const VngnRuntimeApi *runtime_api)
{
    vm->program = program;
    vm->symtab = symtab;
    vm->bindings = bindings;
    vm->ip = 0;
    vm->halted = 0;
    vm->call_sp = 0;
    vm->var_count = 0;
    if (runtime_api != NULL) {
        vm->runtime = *runtime_api;
    } else {
        vngn_runtime_api_init(&vm->runtime);
    }
}

int vngn_vm_run(VngnVm *vm)
{
    const VngnInsn *insn;
    const char *raw;
    const char *name;
    int target;
    char speaker[128];
    char text[1024];
    VngnNativeBinding *native;

    while (!vm->halted && vm->ip >= 0 && vm->ip < vm->program->count) {
        insn = &vm->program->code[vm->ip];
        raw = vngn_text_or_empty(vm->symtab, insn->arg0_sym);

        switch (insn->op) {
            case VNGN_OP_SCRIPT:
            case VNGN_OP_VERSION:
            case VNGN_OP_TITLE:
            case VNGN_OP_AUTHOR:
            case VNGN_OP_LANG:
            case VNGN_OP_NAMESPACE:
            case VNGN_OP_REQUIRE:
            case VNGN_OP_PRAGMA:
            case VNGN_OP_SECTION:
            case VNGN_OP_INCLUDE:
            case VNGN_OP_IMPORT:
            case VNGN_OP_PROFILE:
            case VNGN_OP_DEFINE:
            case VNGN_OP_DEFAULT:
            case VNGN_OP_CONST:
            case VNGN_OP_CHARDEF:
            case VNGN_OP_IMAGEDEF:
            case VNGN_OP_STYLEDEF:
            case VNGN_OP_LABEL:
            case VNGN_OP_ENTRY:
            case VNGN_OP_NOOP:
            case VNGN_OP_ENDMENU:
            case VNGN_OP_ENDIF:
            case VNGN_OP_ENDSWITCH:
            case VNGN_OP_ENDWHILE:
            case VNGN_OP_ENDLOOP:
            case VNGN_OP_ENDMACRO:
                vm->ip += 1;
                break;

            case VNGN_OP_END:
            case VNGN_OP_EXIT:
                vm->halted = 1;
                break;

            case VNGN_OP_JUMP:
                target = vngn_program_find_label(vm->program, insn->arg0_sym);
                if (target < 0) {
                    return VNGN_ERR;
                }
                vm->ip = target;
                break;

            case VNGN_OP_CALL:
                if (vm->call_sp >= (int)(sizeof(vm->call_stack) / sizeof(vm->call_stack[0]))) {
                    return VNGN_ERR;
                }
                vm->call_stack[vm->call_sp++] = vm->ip + 1;
                target = vngn_program_find_label(vm->program, insn->arg0_sym);
                if (target < 0) {
                    return VNGN_ERR;
                }
                vm->ip = target;
                break;

            case VNGN_OP_RETURN:
                if (vm->call_sp <= 0) {
                    vm->halted = 1;
                } else {
                    vm->ip = vm->call_stack[--vm->call_sp];
                }
                break;

            case VNGN_OP_SAY:
                vngn_split_say(raw, speaker, (int)sizeof(speaker), text, (int)sizeof(text));
                vm->runtime.on_text(vm->runtime.user, speaker, text);
                vm->ip += 1;
                break;

            case VNGN_OP_NARRATE:
            case VNGN_OP_CENTERED:
            case VNGN_OP_THOUGHT:
                vngn_trim_copy(text, (int)sizeof(text), raw);
                vm->runtime.on_narration(vm->runtime.user, text);
                vm->ip += 1;
                break;

            case VNGN_OP_SCENE:
            case VNGN_OP_BACKGROUND:
                vm->runtime.on_scene(vm->runtime.user, raw);
                vm->ip += 1;
                break;

            case VNGN_OP_SHOW:
            case VNGN_OP_HIDE:
            case VNGN_OP_FOREGROUND:
            case VNGN_OP_SPRITE:
            case VNGN_OP_PORTRAIT:
            case VNGN_OP_CG:
            case VNGN_OP_VIDEO:
            case VNGN_OP_MASK:
            case VNGN_OP_SHADE:
            case VNGN_OP_CLEAR_LAYER:
            case VNGN_OP_LAYER:
            case VNGN_OP_ZORDER:
            case VNGN_OP_AT:
            case VNGN_OP_POS:
            case VNGN_OP_MOVE:
            case VNGN_OP_TWEEN:
            case VNGN_OP_TRANSITION:
            case VNGN_OP_CAMERA:
            case VNGN_OP_PAN:
            case VNGN_OP_ZOOM:
            case VNGN_OP_ROTATE:
            case VNGN_OP_SHAKE:
                vm->runtime.on_visual(vm->runtime.user, vngn_opcode_name(insn->op), raw);
                vm->ip += 1;
                break;

            case VNGN_OP_BGM:
            case VNGN_OP_BGM_QUEUE:
            case VNGN_OP_BGM_STOP:
            case VNGN_OP_BGM_FADE:
            case VNGN_OP_SFX:
            case VNGN_OP_SFX_STOP:
            case VNGN_OP_VOICE:
            case VNGN_OP_VOICE_STOP:
            case VNGN_OP_AMBIENT:
            case VNGN_OP_AMBIENT_STOP:
            case VNGN_OP_VOLUME:
            case VNGN_OP_PAN_AUDIO:
            case VNGN_OP_DUCK_AUDIO:
            case VNGN_OP_AUDIO_BUS:
                vm->runtime.on_audio(vm->runtime.user, vngn_opcode_name(insn->op), raw);
                vm->ip += 1;
                break;

            case VNGN_OP_SET:
            case VNGN_OP_SET_LOCAL:
            case VNGN_OP_SET_GLOBAL:
            case VNGN_OP_SET_PERSIST:
            case VNGN_OP_FLAG:
            case VNGN_OP_UNFLAG:
            case VNGN_OP_TOGGLE:
            case VNGN_OP_INC:
            case VNGN_OP_DEC:
            case VNGN_OP_RANDOM:
            case VNGN_OP_SEED:
            case VNGN_OP_ARRAYSET:
            case VNGN_OP_MAPSET:
                vngn_exec_set(vm, raw);
                vm->runtime.on_log(vm->runtime.user, vngn_opcode_name(insn->op), raw);
                vm->ip += 1;
                break;

            case VNGN_OP_MENU:
            case VNGN_OP_OPTION:
            case VNGN_OP_CHOICE:
            case VNGN_OP_INPUT:
            case VNGN_OP_PROMPT:
            case VNGN_OP_TIMEDCHOICE:
            case VNGN_OP_ENABLE_OPTION:
            case VNGN_OP_DISABLE_OPTION:
            case VNGN_OP_DEFAULT_OPTION:
                vm->runtime.on_log(vm->runtime.user, vngn_opcode_name(insn->op), raw);
                vm->ip += 1;
                break;

            case VNGN_OP_IF:
            case VNGN_OP_ELIF:
            case VNGN_OP_ELSE:
            case VNGN_OP_SWITCH:
            case VNGN_OP_CASE:
            case VNGN_OP_DEFAULTCASE:
            case VNGN_OP_WHILE:
            case VNGN_OP_LOOP:
            case VNGN_OP_BREAK:
            case VNGN_OP_CONTINUE:
            case VNGN_OP_MODE:
            case VNGN_OP_APPEND:
            case VNGN_OP_NEWLINE:
            case VNGN_OP_PAGEBREAK:
            case VNGN_OP_WAIT_INPUT:
            case VNGN_OP_CLEAR_TEXT:
            case VNGN_OP_NAMEBOX:
            case VNGN_OP_WINDOW:
            case VNGN_OP_WINDOW_SHOW:
            case VNGN_OP_WINDOW_HIDE:
            case VNGN_OP_TEXT_SPEED:
            case VNGN_OP_FONT:
            case VNGN_OP_COLOR:
            case VNGN_OP_RUBY:
            case VNGN_OP_EMPHASIS:
            case VNGN_OP_SAVEPOINT:
            case VNGN_OP_CHECKPOINT:
            case VNGN_OP_LOADPOINT:
            case VNGN_OP_AUTOSAVE:
            case VNGN_OP_ROLLBACK_MARK:
            case VNGN_OP_HISTORY:
            case VNGN_OP_SKIPMODE:
            case VNGN_OP_AUTO_MODE:
            case VNGN_OP_UI_SHOW:
            case VNGN_OP_UI_HIDE:
            case VNGN_OP_CURSOR:
            case VNGN_OP_HOTSPOT:
            case VNGN_OP_NOTIFY:
            case VNGN_OP_LOG:
            case VNGN_OP_MACRO:
            case VNGN_OP_USE:
            case VNGN_OP_EXPAND:
            case VNGN_OP_EMIT:
            case VNGN_OP_PLUGIN:
            case VNGN_OP_BIND:
            case VNGN_OP_ALIAS:
                vm->runtime.on_log(vm->runtime.user, vngn_opcode_name(insn->op), raw);
                vm->ip += 1;
                break;

            case VNGN_OP_NATIVE:
            case VNGN_OP_HOSTCALL:
                native = vngn_find_native(vm->bindings, insn->arg1_sym);
                if (native != NULL && native->fn != NULL) {
                    if (native->fn(vm, raw, native->user) != VNGN_OK) {
                        return VNGN_ERR;
                    }
                } else {
                    name = vngn_text_or_empty(vm->symtab, insn->arg1_sym);
                    vm->runtime.on_log(vm->runtime.user, name, raw);
                }
                vm->ip += 1;
                break;

            default:
                vm->runtime.on_log(vm->runtime.user, "UNIMPLEMENTED", raw);
                vm->ip += 1;
                break;
        }
    }

    return VNGN_OK;
}
