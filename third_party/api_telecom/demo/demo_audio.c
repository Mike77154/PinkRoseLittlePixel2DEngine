/* demo_audio.c - example "API wrapper module" registering commands into API Telecom.
   This file represents your "bind layer" sitting between Telecom and a real library.
*/

#include <stdio.h>
#include "api_telecom.h"
#include "api_telecom_bind.h"

typedef struct AudioSys {
    int sf2_loaded;
    int midi_loaded;
} AudioSys;

static void audio_load_sf2(void *ud, const char *path) {
    AudioSys *a;
    a = (AudioSys*)ud;
    a->sf2_loaded += 1;
    printf("[audio] load_sf2: %s (count=%d)\n", path, a->sf2_loaded);
}

static void audio_load_midi(void *ud, const char *path) {
    AudioSys *a;
    a = (AudioSys*)ud;
    a->midi_loaded += 1;
    printf("[audio] load_midi: %s (count=%d)\n", path, a->midi_loaded);
}

/* Generate commands (FILE SCOPE) */
API_TC_DEF_VOID_UD_STR(cmd_load_sf2,  "load_sf2",  "Load a SoundFont (.sf2)", "path", audio_load_sf2);
API_TC_DEF_VOID_UD_STR(cmd_load_midi, "load_midi", "Load & play a MIDI file",  "path", audio_load_midi);

int demo_audio_bind_register(api_tc_ctx *tc, AudioSys *audio) {
    int rc;

    rc = api_tc_register_tpl(tc, &cmd_load_sf2_tpl, (void*)audio);
    if (rc != API_TC_OK) return rc;

    rc = api_tc_register_tpl(tc, &cmd_load_midi_tpl, (void*)audio);
    if (rc != API_TC_OK) return rc;

    return API_TC_OK;
}
