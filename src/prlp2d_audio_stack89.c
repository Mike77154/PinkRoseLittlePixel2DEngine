#include "prlp2d_audio_stack89.h"

#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>

static PRLP2DAudioStack89 prlp2da89;

static void prlp2da89_copy(char *dst, unsigned int cap, const char *src)
{
    unsigned int i;
    if (!dst || cap == 0U) return;
    if (!src) { dst[0] = '\0'; return; }
    i = 0U;
    while (src[i] && i + 1U < cap) { dst[i] = src[i]; ++i; }
    dst[i] = '\0';
}

static int prlp2da89_ieq(const char *a, const char *b)
{
    unsigned char ca;
    unsigned char cb;
    if (!a || !b) return 0;
    while (*a && *b) {
        ca = (unsigned char)tolower((unsigned char)*a++);
        cb = (unsigned char)tolower((unsigned char)*b++);
        if (ca != cb) return 0;
    }
    return *a == '\0' && *b == '\0';
}

static void prlp2da89_trim(char *s)
{
    unsigned int i;
    unsigned int j;
    unsigned int n;
    if (!s) return;
    n = (unsigned int)strlen(s);
    while (n > 0U && isspace((unsigned char)s[n - 1U])) s[--n] = '\0';
    i = 0U;
    while (s[i] && isspace((unsigned char)s[i])) ++i;
    if (i > 0U) {
        j = 0U;
        while (s[i]) s[j++] = s[i++];
        s[j] = '\0';
    }
}


static int prlp2da89_join3(char *dst, unsigned int cap, const char *a, const char *b, const char *c)
{
    unsigned int n;
    unsigned int i;
    const char *parts[3];
    unsigned int pi;
    if (!dst || cap == 0U) return 0;
    parts[0] = a ? a : ""; parts[1] = b ? b : ""; parts[2] = c ? c : "";
    n = 0U;
    for (pi = 0U; pi < 3U; ++pi) {
        i = 0U;
        while (parts[pi][i]) {
            if (n + 1U >= cap) { dst[0] = '\0'; return 0; }
            dst[n++] = parts[pi][i++];
        }
    }
    dst[n] = '\0';
    return 1;
}

static int prlp2da89_parse_backend(const char *value)
{
    if (!value || !value[0] || prlp2da89_ieq(value, "default") || prlp2da89_ieq(value, "auto")) return KNM_BACKEND_DEFAULT;
    if (prlp2da89_ieq(value, "null") || prlp2da89_ieq(value, "memory")) return KNM_BACKEND_NULL;
    if (prlp2da89_ieq(value, "winmm")) return KNM_BACKEND_WINMM;
    if (prlp2da89_ieq(value, "wasapi")) return KNM_BACKEND_WASAPI;
    if (prlp2da89_ieq(value, "alsa")) return KNM_BACKEND_ALSA;
    if (prlp2da89_ieq(value, "pulse") || prlp2da89_ieq(value, "pulseaudio")) return KNM_BACKEND_PULSEAUDIO;
    if (prlp2da89_ieq(value, "pipewire")) return KNM_BACKEND_PIPEWIRE;
    if (prlp2da89_ieq(value, "jack")) return KNM_BACKEND_JACK;
    if (prlp2da89_ieq(value, "coreaudio")) return KNM_BACKEND_COREAUDIO;
    return KNM_BACKEND_DEFAULT;
}

int prlp2d_audio89_bus_from_name(const char *name)
{
    if (!name || !name[0] || prlp2da89_ieq(name, "master")) return PRLP2DA89_BUS_MASTER;
    if (prlp2da89_ieq(name, "dialogue") || prlp2da89_ieq(name, "dialog") || prlp2da89_ieq(name, "voice")) return PRLP2DA89_BUS_DIALOGUE;
    if (prlp2da89_ieq(name, "sfx") || prlp2da89_ieq(name, "sound")) return PRLP2DA89_BUS_SFX;
    if (prlp2da89_ieq(name, "weapons") || prlp2da89_ieq(name, "weapon")) return PRLP2DA89_BUS_WEAPONS;
    if (prlp2da89_ieq(name, "ui") || prlp2da89_ieq(name, "interface")) return PRLP2DA89_BUS_UI;
    if (prlp2da89_ieq(name, "ambience") || prlp2da89_ieq(name, "ambient")) return PRLP2DA89_BUS_AMBIENCE;
    if (prlp2da89_ieq(name, "air")) return PRLP2DA89_BUS_AIR;
    if (prlp2da89_ieq(name, "biofauna") || prlp2da89_ieq(name, "fauna")) return PRLP2DA89_BUS_BIOFAUNA;
    if (prlp2da89_ieq(name, "crowd") || prlp2da89_ieq(name, "people")) return PRLP2DA89_BUS_CROWD;
    if (prlp2da89_ieq(name, "music")) return PRLP2DA89_BUS_MUSIC;
    if (prlp2da89_ieq(name, "rhythm")) return PRLP2DA89_BUS_RHYTHM;
    if (prlp2da89_ieq(name, "drums") || prlp2da89_ieq(name, "drum")) return PRLP2DA89_BUS_DRUMS;
    if (prlp2da89_ieq(name, "bass")) return PRLP2DA89_BUS_BASS;
    if (prlp2da89_ieq(name, "harmony") || prlp2da89_ieq(name, "harmonic")) return PRLP2DA89_BUS_HARMONY;
    return -1;
}

const char *prlp2d_audio89_bus_name(int bus_id)
{
    static const char *names[PRLP2DA89_BUS_COUNT] = {
        "MASTER", "Dialogue", "SFX", "Weapons", "UI", "Ambience", "Air",
        "Biofauna", "Crowd", "Music", "Rhythm", "Drums", "Bass", "Harmony"
    };
    if (bus_id < 0 || bus_id >= PRLP2DA89_BUS_COUNT) return "unknown";
    return names[bus_id];
}

static short prlp2da89_percent_q15(int percent)
{
    long v;
    if (percent < 0) percent = 0;
    if (percent > 200) percent = 200;
    v = ((long)GOLDIE_AUDIO89_Q15_UNITY * (long)percent) / 100L;
    if (v > 32767L) v = 32767L;
    return (short)v;
}

static void prlp2da89_defaults(void)
{
    int i;
    memset(&prlp2da89, 0, sizeof(prlp2da89));
    goldie_audio89_config_init(&prlp2da89.config);
    prlp2da89.enabled = 1;
    prlp2da89.backend_requested = KNM_BACKEND_DEFAULT;
#if !defined(_WIN32) && !defined(_WIN64)
    prlp2da89.backend_requested = KNM_BACKEND_NULL;
#endif
    prlp2da89.config.backend = prlp2da89.backend_requested;
    prlp2da89.config.frames_per_buffer = 512U;
    prlp2da89.config.buffer_count = 4U;
    prlp2da89.config.max_consoles = 24U;
    for (i = 0; i < PRLP2DA89_BUS_COUNT; ++i) {
        prlp2da89.buses[i] = goldie_audio89_invalid_console();
        prlp2da89.bus_gain_percent[i] = 100;
    }
}

int prlp2d_audio89_load_config_text(const char *config_text)
{
    char buf[8192];
    char section[64];
    char *line;
    if (!config_text) return 0;
    prlp2da89_copy(buf, (unsigned int)sizeof(buf), config_text);
    section[0] = '\0';
    line = strtok(buf, "\r\n");
    while (line) {
        char *eq;
        prlp2da89_trim(line);
        if (line[0] == '\0' || line[0] == ';' || line[0] == '#') { line = strtok((char *)0, "\r\n"); continue; }
        if (line[0] == '[') {
            char *r;
            r = strchr(line, ']');
            if (r) { *r = '\0'; prlp2da89_copy(section, (unsigned int)sizeof(section), line + 1); }
            line = strtok((char *)0, "\r\n");
            continue;
        }
        if (!prlp2da89_ieq(section, "Audio")) { line = strtok((char *)0, "\r\n"); continue; }
        eq = strchr(line, '=');
        if (eq) {
            char *key;
            char *val;
            int bus;
            *eq = '\0'; key = line; val = eq + 1;
            prlp2da89_trim(key); prlp2da89_trim(val);
            if (prlp2da89_ieq(key, "Enabled")) prlp2da89.enabled = atoi(val) ? 1 : 0;
            else if (prlp2da89_ieq(key, "Backend")) prlp2da89.backend_requested = prlp2da89_parse_backend(val);
            else if (prlp2da89_ieq(key, "SampleRate")) prlp2da89.config.sample_rate = (unsigned long)atoi(val);
            else if (prlp2da89_ieq(key, "Channels")) prlp2da89.config.channels = (unsigned int)atoi(val);
            else if (prlp2da89_ieq(key, "FramesPerBuffer")) prlp2da89.config.frames_per_buffer = (unsigned int)atoi(val);
            else if (prlp2da89_ieq(key, "BufferCount")) prlp2da89.config.buffer_count = (unsigned int)atoi(val);
            else if (prlp2da89_ieq(key, "LowLatency")) prlp2da89.config.prefer_low_latency = atoi(val) ? 1 : 0;
            else if (strlen(key) > 4U && (key[0] == 'B' || key[0] == 'b') && (key[1] == 'u' || key[1] == 'U') && (key[2] == 's' || key[2] == 'S') && key[3] == '.') {
                bus = prlp2d_audio89_bus_from_name(key + 4);
                if (bus >= 0) prlp2da89.bus_gain_percent[bus] = atoi(val);
            }
        }
        line = strtok((char *)0, "\r\n");
    }
    prlp2da89.config.backend = prlp2da89.backend_requested;
    return 1;
}

static int prlp2da89_create_bus(int id, int parent_id, const char *name)
{
    goldie_audio89_console_handle parent;
    if (id == PRLP2DA89_BUS_MASTER) {
        prlp2da89.buses[id] = goldie_audio89_master_console(&prlp2da89.audio);
        return goldie_audio89_console_is_valid(&prlp2da89.audio, prlp2da89.buses[id]);
    }
    if (parent_id < 0 || parent_id >= PRLP2DA89_BUS_COUNT) return 0;
    parent = prlp2da89.buses[parent_id];
    if (!goldie_audio89_console_is_valid(&prlp2da89.audio, parent)) return 0;
    return goldie_audio89_console_create(&prlp2da89.audio, parent, name, &prlp2da89.buses[id]) == GOLDIE_AUDIO89_OK;
}

static int prlp2da89_build_bus_tree(void)
{
    int i;
    if (!prlp2da89_create_bus(PRLP2DA89_BUS_MASTER, -1, "MASTER")) return 0;
    if (!prlp2da89_create_bus(PRLP2DA89_BUS_DIALOGUE, PRLP2DA89_BUS_MASTER, "Dialogue")) return 0;
    if (!prlp2da89_create_bus(PRLP2DA89_BUS_SFX, PRLP2DA89_BUS_MASTER, "SFX")) return 0;
    if (!prlp2da89_create_bus(PRLP2DA89_BUS_WEAPONS, PRLP2DA89_BUS_MASTER, "Weapons")) return 0;
    if (!prlp2da89_create_bus(PRLP2DA89_BUS_UI, PRLP2DA89_BUS_MASTER, "UI")) return 0;
    if (!prlp2da89_create_bus(PRLP2DA89_BUS_AMBIENCE, PRLP2DA89_BUS_MASTER, "Ambience")) return 0;
    if (!prlp2da89_create_bus(PRLP2DA89_BUS_AIR, PRLP2DA89_BUS_AMBIENCE, "Air")) return 0;
    if (!prlp2da89_create_bus(PRLP2DA89_BUS_BIOFAUNA, PRLP2DA89_BUS_AMBIENCE, "Biofauna")) return 0;
    if (!prlp2da89_create_bus(PRLP2DA89_BUS_CROWD, PRLP2DA89_BUS_AMBIENCE, "Crowd")) return 0;
    if (!prlp2da89_create_bus(PRLP2DA89_BUS_MUSIC, PRLP2DA89_BUS_MASTER, "Music")) return 0;
    if (!prlp2da89_create_bus(PRLP2DA89_BUS_RHYTHM, PRLP2DA89_BUS_MUSIC, "Rhythm")) return 0;
    if (!prlp2da89_create_bus(PRLP2DA89_BUS_DRUMS, PRLP2DA89_BUS_RHYTHM, "Drums")) return 0;
    if (!prlp2da89_create_bus(PRLP2DA89_BUS_BASS, PRLP2DA89_BUS_MUSIC, "Bass")) return 0;
    if (!prlp2da89_create_bus(PRLP2DA89_BUS_HARMONY, PRLP2DA89_BUS_MUSIC, "Harmony")) return 0;
    for (i = 0; i < PRLP2DA89_BUS_COUNT; ++i) {
        (void)goldie_audio89_console_set_gain_q15(&prlp2da89.audio, prlp2da89.buses[i], prlp2da89_percent_q15(prlp2da89.bus_gain_percent[i]));
    }
    return 1;
}

int prlp2d_audio89_init(const char *game_root, AssetRoute89 *routes, const char *config_text)
{
    int rc;
    prlp2da89_defaults();
    prlp2da89_copy(prlp2da89.root, (unsigned int)sizeof(prlp2da89.root), game_root ? game_root : "game");
    prlp2da89.routes = routes;
    if (config_text) (void)prlp2d_audio89_load_config_text(config_text);
    if (!prlp2da89.enabled) return 1;
    rc = goldie_audio89_init(&prlp2da89.audio, &prlp2da89.config);
    if (rc != GOLDIE_AUDIO89_OK) {
        prlp2da89_copy(prlp2da89.last_error, (unsigned int)sizeof(prlp2da89.last_error), goldie_audio89_last_error(&prlp2da89.audio));
        return 0;
    }
    if (!prlp2da89_build_bus_tree()) {
        prlp2da89_copy(prlp2da89.last_error, (unsigned int)sizeof(prlp2da89.last_error), "could not build Goldie Matryoshka bus tree");
        goldie_audio89_shutdown(&prlp2da89.audio);
        return 0;
    }
    rc = goldie_audio89_start(&prlp2da89.audio);
    if (rc != GOLDIE_AUDIO89_OK) {
        prlp2da89_copy(prlp2da89.last_error, (unsigned int)sizeof(prlp2da89.last_error), goldie_audio89_last_error(&prlp2da89.audio));
        goldie_audio89_shutdown(&prlp2da89.audio);
        return 0;
    }
    prlp2da89.started = 1;
    prlp2da89.ready = 1;
    return 1;
}

void prlp2d_audio89_shutdown(void)
{
    if (prlp2da89.ready || prlp2da89.audio.initialized) goldie_audio89_shutdown(&prlp2da89.audio);
    prlp2da89.ready = 0;
    prlp2da89.started = 0;
}

int prlp2d_audio89_ready(void) { return prlp2da89.ready; }
PRLP2DAudioStack89 *prlp2d_audio89_state(void) { return &prlp2da89; }

static int prlp2da89_ends_with(const char *s, const char *suffix)
{
    unsigned int ns;
    unsigned int nx;
    if (!s || !suffix) return 0;
    ns = (unsigned int)strlen(s); nx = (unsigned int)strlen(suffix);
    if (nx > ns) return 0;
    return prlp2da89_ieq(s + (ns - nx), suffix);
}

static int prlp2da89_resolve_path(const char *request, char *out_path, unsigned int cap)
{
    FILE *f;
    char candidate[PRLP2DA89_PATH_CAP];
    if (!request || !request[0] || !out_path || cap == 0U) return 0;
    if (prlp2da89.routes && ar89_resolve_request(prlp2da89.routes, AR89_KIND_AUDIO, request, out_path, cap)) return 1;
    f = fopen(request, "rb");
    if (f) { fclose(f); prlp2da89_copy(out_path, cap, request); return 1; }
    if (!prlp2da89_join3(candidate, (unsigned int)sizeof(candidate), prlp2da89.root, "/", request)) return 0;
    f = fopen(candidate, "rb");
    if (f) { fclose(f); prlp2da89_copy(out_path, cap, candidate); return 1; }
    if (!prlp2da89_join3(candidate, (unsigned int)sizeof(candidate), prlp2da89.root, "/audio/", request)) return 0;
    f = fopen(candidate, "rb");
    if (f) { fclose(f); prlp2da89_copy(out_path, cap, candidate); return 1; }
    return 0;
}

static PRLP2DAudioAsset89 *prlp2da89_find_asset(const char *path)
{
    unsigned int i;
    for (i = 0U; i < prlp2da89.asset_count; ++i) {
        if (prlp2da89.assets[i].used && strcmp(prlp2da89.assets[i].path, path) == 0) return &prlp2da89.assets[i];
    }
    return (PRLP2DAudioAsset89 *)0;
}

static PRLP2DAudioAsset89 *prlp2da89_load_asset(const char *request)
{
    PRLP2DAudioAsset89 *a;
    goldie_audio89_pcm_view view;
    char path[PRLP2DA89_PATH_CAP];
    char err[256];
    unsigned long cap;
    unsigned long samples;
    int rc;
    if (!prlp2da89_resolve_path(request, path, (unsigned int)sizeof(path))) {
        prlp2da89_copy(prlp2da89.last_error, (unsigned int)sizeof(prlp2da89.last_error), "audio asset not found");
        return (PRLP2DAudioAsset89 *)0;
    }
    a = prlp2da89_find_asset(path);
    if (a) { prlp2da89.stats.cache_hits++; return a; }
    if (prlp2da89.asset_count >= PRLP2DA89_MAX_ASSETS || prlp2da89.pcm_used >= PRLP2DA89_PCM_POOL_SAMPLES) {
        prlp2da89_copy(prlp2da89.last_error, (unsigned int)sizeof(prlp2da89.last_error), "audio asset cache exhausted");
        return (PRLP2DAudioAsset89 *)0;
    }
    cap = PRLP2DA89_PCM_POOL_SAMPLES - prlp2da89.pcm_used;
    memset(&view, 0, sizeof(view));
    err[0] = '\0';
    if (prlp2da89_ends_with(path, ".wav")) {
        rc = goldie_audio89_decode_wav_file(path, prlp2da89.file_workspace, PRLP2DA89_FILE_WORKSPACE_BYTES,
                                            prlp2da89.pcm_pool + prlp2da89.pcm_used, cap, &view);
    } else if (prlp2da89_ends_with(path, ".mp3")) {
        rc = goldie_audio89_decode_mp3_file(path, prlp2da89.pcm_pool + prlp2da89.pcm_used, cap, &view,
                                            err, (unsigned int)sizeof(err));
    } else {
        prlp2da89_copy(prlp2da89.last_error, (unsigned int)sizeof(prlp2da89.last_error), "Goldie engine bridge currently accepts WAV and MP3 assets");
        return (PRLP2DAudioAsset89 *)0;
    }
    if (rc != GOLDIE_AUDIO89_OK) {
        prlp2da89.stats.decode_failures++;
        prlp2da89_copy(prlp2da89.last_error, (unsigned int)sizeof(prlp2da89.last_error), err[0] ? err : goldie_audio89_result_string(rc));
        return (PRLP2DAudioAsset89 *)0;
    }
    samples = view.frame_count * (unsigned long)view.channels;
    if (samples == 0UL || samples > cap) return (PRLP2DAudioAsset89 *)0;
    a = &prlp2da89.assets[prlp2da89.asset_count++];
    memset(a, 0, sizeof(*a));
    prlp2da89_copy(a->request, (unsigned int)sizeof(a->request), request);
    prlp2da89_copy(a->path, (unsigned int)sizeof(a->path), path);
    a->sample_offset = prlp2da89.pcm_used;
    a->sample_count = samples;
    a->pcm = view;
    a->pcm.samples = prlp2da89.pcm_pool + a->sample_offset;
    a->used = 1U;
    prlp2da89.pcm_used += samples;
    return a;
}

int prlp2d_audio89_play_bus(const char *request, int bus_id, int loop)
{
    PRLP2DAudioAsset89 *a;
    goldie_audio89_voice_handle vh;
    int rc;
    prlp2da89.stats.play_requests++;
    if (!prlp2da89.ready || !request || bus_id < 0 || bus_id >= PRLP2DA89_BUS_COUNT) return 0;
    a = prlp2da89_load_asset(request);
    if (!a) return 0;
    rc = goldie_audio89_console_play_pcm_s16(&prlp2da89.audio, prlp2da89.buses[bus_id], &a->pcm, loop ? 1 : 0, &vh);
    if (rc != GOLDIE_AUDIO89_OK) {
        prlp2da89_copy(prlp2da89.last_error, (unsigned int)sizeof(prlp2da89.last_error), goldie_audio89_result_string(rc));
        return 0;
    }
    prlp2da89.stats.play_success++;
    return 1;
}

int prlp2d_audio89_play(const char *request, const char *bus_name, int loop)
{
    int bus;
    bus = prlp2d_audio89_bus_from_name(bus_name);
    if (bus < 0) bus = PRLP2DA89_BUS_SFX;
    return prlp2d_audio89_play_bus(request, bus, loop);
}

int prlp2d_audio89_stop_all(void)
{
    if (!prlp2da89.ready) return 0;
    return goldie_audio89_stop_all(&prlp2da89.audio) == GOLDIE_AUDIO89_OK;
}

int prlp2d_audio89_pause(void)
{
    if (!prlp2da89.ready) return 0;
    return goldie_audio89_pause(&prlp2da89.audio) == GOLDIE_AUDIO89_OK;
}

int prlp2d_audio89_resume(void)
{
    if (!prlp2da89.ready) return 0;
    return goldie_audio89_resume(&prlp2da89.audio) == GOLDIE_AUDIO89_OK;
}

void prlp2d_audio89_service(unsigned int frames)
{
    if (!prlp2da89.ready) return;
    if (goldie_audio89_backend(&prlp2da89.audio) == KNM_BACKEND_NULL) {
        if (goldie_audio89_service(&prlp2da89.audio, frames) == GOLDIE_AUDIO89_OK) prlp2da89.stats.services++;
    }
}

int prlp2d_audio89_set_bus_gain_percent(int bus_id, int percent)
{
    if (!prlp2da89.ready || bus_id < 0 || bus_id >= PRLP2DA89_BUS_COUNT) return 0;
    prlp2da89.bus_gain_percent[bus_id] = percent;
    return goldie_audio89_console_set_gain_q15(&prlp2da89.audio, prlp2da89.buses[bus_id], prlp2da89_percent_q15(percent)) == GOLDIE_AUDIO89_OK;
}

int prlp2d_audio89_set_bus_mute(int bus_id, int mute_on)
{
    if (!prlp2da89.ready || bus_id < 0 || bus_id >= PRLP2DA89_BUS_COUNT) return 0;
    return goldie_audio89_console_set_mute(&prlp2da89.audio, prlp2da89.buses[bus_id], mute_on ? 1 : 0) == GOLDIE_AUDIO89_OK;
}

void prlp2d_audio89_get_stats(PRLP2DAudioStats89 *out_stats)
{
    if (out_stats) *out_stats = prlp2da89.stats;
}
