#include "spinwin_audio_channels.h"

#include <assert.h>
#include <stdio.h>

#define MAX_EVENTS 8

typedef enum Operation {
    OP_PLAY, OP_PLAY_EX, OP_FREQUENCY, OP_VOLUME, OP_PAN,
    OP_PAUSE, OP_STOP, OP_MASTER
} Operation;

typedef struct Event {
    Operation op;
    int32_t a, b;
    const void *sample;
    void *dsp;
} Event;

typedef struct Mock {
    Event events[MAX_EVENTS];
    size_t count;
    int32_t result;
    SpinWinAudioState *state;
    int32_t state_seen_by_master;
} Mock;

static void add(Mock *m, Event e)
{
    assert(m->count < MAX_EVENTS);
    m->events[m->count++] = e;
}

static int32_t play(void *p, int32_t ch, const void *s)
{
    Mock *m = p;
    add(m, (Event){OP_PLAY, ch, 0, s, NULL});
    return m->result;
}
static int32_t play_ex(void *p, int32_t ch, const void *s, void *d, int32_t paused)
{
    Mock *m = p;
    add(m, (Event){OP_PLAY_EX, ch, paused, s, d});
    return m->result;
}
static void frequency(void *p, int32_t ch, int32_t v)
{ add(p, (Event){OP_FREQUENCY, ch, v, NULL, NULL}); }
static void volume(void *p, int32_t ch, int32_t v)
{ add(p, (Event){OP_VOLUME, ch, v, NULL, NULL}); }
static void pan(void *p, int32_t ch, int32_t v)
{ add(p, (Event){OP_PAN, ch, v, NULL, NULL}); }
static void paused(void *p, int32_t ch, int32_t v)
{ add(p, (Event){OP_PAUSE, ch, v, NULL, NULL}); }
static void stop(void *p, int32_t ch)
{ add(p, (Event){OP_STOP, ch, 0, NULL, NULL}); }
static void master(void *p, int32_t v)
{
    Mock *m = p;
    add(m, (Event){OP_MASTER, v, 0, NULL, NULL});
    m->state_seen_by_master = m->state->last_sfx_master_volume_41f070;
}
static SpinWinAudioApi api_for(Mock *m)
{
    SpinWinAudioApi a = {m, play, play_ex, frequency, volume, pan, paused, stop, master};
    return a;
}

static void test_one_shot_uses_auto_channel(void)
{
    Mock m = {0}; SpinWinAudioApi a = api_for(&m); const void *s = (void *)0x1234;
    m.result = 9;
    assert(spinwin_audio_play_one_shot(&a, s) == 9);
    assert(m.count == 1 && m.events[0].op == OP_PLAY);
    assert(m.events[0].a == -1 && m.events[0].sample == s);
}

static void test_configured_play_orders_all_operations(void)
{
    Mock m = {0}; SpinWinAudioApi a = api_for(&m); const void *s = (void *)0x2345;
    m.result = 12;
    assert(spinwin_audio_play_configured(&a, s, 22050, 200, 64) == 12);
    assert(m.count == 5);
    assert(m.events[0].op == OP_PLAY_EX && m.events[0].a == -1);
    assert(m.events[0].b == -1 && m.events[0].dsp == NULL && m.events[0].sample == s);
    assert(m.events[1].op == OP_FREQUENCY && m.events[1].a == 12 && m.events[1].b == 22050);
    assert(m.events[2].op == OP_VOLUME && m.events[2].b == 200);
    assert(m.events[3].op == OP_PAN && m.events[3].b == 64);
    assert(m.events[4].op == OP_PAUSE && m.events[4].a == 12 && m.events[4].b == 0);
}

static void test_negative_overrides_are_skipped(void)
{
    Mock m = {0}; SpinWinAudioApi a = api_for(&m); m.result = 21;
    (void)spinwin_audio_play_configured(&a, (void *)0x3456, -1, -1, -1);
    assert(m.count == 2 && m.events[0].op == OP_PLAY_EX && m.events[1].op == OP_PAUSE);
}

static void test_each_override_is_optional(void)
{
    Mock m = {0}; SpinWinAudioApi a = api_for(&m); m.result = 22;
    (void)spinwin_audio_play_configured(&a, (void *)1, 1, -1, -1);
    assert(m.events[1].op == OP_FREQUENCY && m.count == 3);
    m.count = 0;
    (void)spinwin_audio_play_configured(&a, (void *)1, -1, 2, -1);
    assert(m.events[1].op == OP_VOLUME && m.count == 3);
    m.count = 0;
    (void)spinwin_audio_play_configured(&a, (void *)1, -1, -1, 3);
    assert(m.events[1].op == OP_PAN && m.count == 3);
}

static void test_stop_forwards_channel(void)
{
    Mock m = {0}; SpinWinAudioApi a = api_for(&m);
    spinwin_audio_stop_channel(&a, 77);
    assert(m.count == 1 && m.events[0].op == OP_STOP && m.events[0].a == 77);
}

static void test_master_volume_saves_global_first(void)
{
    Mock m = {0}; SpinWinAudioApi a = api_for(&m); SpinWinAudioState state = {0};
    m.state = &state;
    spinwin_audio_set_sfx_master_volume(&a, &state, 177);
    assert(state.last_sfx_master_volume_41f070 == 177);
    assert(m.count == 1 && m.events[0].op == OP_MASTER && m.events[0].a == 177);
    assert(m.state_seen_by_master == 177);
}

int main(void)
{
    test_one_shot_uses_auto_channel();
    test_configured_play_orders_all_operations();
    test_negative_overrides_are_skipped();
    test_each_override_is_optional();
    test_stop_forwards_channel();
    test_master_volume_saves_global_first();
    puts("spinwin_audio_channels: 6 tests passed");
    return 0;
}
