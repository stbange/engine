#ifndef ENG_INPUT_H
#define ENG_INPUT_H

#include "eng_math.h"
#include "eng_platform.h"

#include <SDL3/SDL_events.h>
#include <SDL3/SDL_gamepad.h>
#include <SDL3/SDL_scancode.h>
#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    ENG_TOUCH_DUAL_STICK = 0,
    ENG_TOUCH_DPAD_BUTTONS,
    ENG_TOUCH_TAP_DRAG,
    ENG_TOUCH_STEERING
} eng_touch_preset_t;

typedef struct eng_input_s eng_input_t;

eng_input_t *eng_input_create(void);
void eng_input_destroy(eng_input_t *inp);

/* Advance frame state (clears per-frame pressed/released/deltas, ticks input buffers). */
void eng_input_begin_frame(eng_input_t *inp, float dt);
void eng_input_process_event(eng_input_t *inp, eng_platform_t *plat, const SDL_Event *ev);
void eng_input_poll_sdl(eng_input_t *inp, eng_platform_t *plat);

/* Rebindable logical actions & axes */
bool eng_input_bind_key(eng_input_t *inp, const char *action, SDL_Scancode key);
bool eng_input_bind_mouse_button(eng_input_t *inp, const char *action, uint8_t button);
bool eng_input_bind_gamepad_button(eng_input_t *inp, const char *action, SDL_GamepadButton button);
bool eng_input_bind_axis_keys(eng_input_t *inp, const char *axis_name, SDL_Scancode neg_key, SDL_Scancode pos_key);
bool eng_input_bind_axis_gamepad(eng_input_t *inp, const char *axis_name, SDL_GamepadAxis axis, float scale);

bool eng_input_down(const eng_input_t *inp, const char *action);
bool eng_input_pressed(const eng_input_t *inp, const char *action);
bool eng_input_released(const eng_input_t *inp, const char *action);
float eng_input_axis(const eng_input_t *inp, const char *axis_name);

/* Mouse & Touch state */
eng_vec2_t eng_input_mouse_pos(const eng_input_t *inp);
eng_vec2_t eng_input_mouse_delta(const eng_input_t *inp);
float eng_input_mouse_wheel(const eng_input_t *inp);

void eng_input_set_touch_preset(eng_input_t *inp, eng_touch_preset_t preset);
eng_touch_preset_t eng_input_get_touch_preset(const eng_input_t *inp);
bool eng_input_is_touch_active(const eng_input_t *inp);
void eng_input_set_touch_active(eng_input_t *inp, bool active);
void eng_input_set_virtual_stick(eng_input_t *inp, float x, float y);

/* Game-feel helpers: Input Buffer (120ms) & Coyote Time (100ms) */
bool eng_input_buffered(const eng_input_t *inp, const char *action, float buffer_window_sec);
void eng_input_consume_buffer(eng_input_t *inp, const char *action);
bool eng_input_update_coyote(float *coyote_timer, bool is_grounded, float dt, float grace_sec);

/* Synthetic test/XR injection */
void eng_input_inject_action(eng_input_t *inp, const char *action, bool down);
void eng_input_inject_axis(eng_input_t *inp, const char *axis_name, float value);
void eng_input_inject_mouse_delta(eng_input_t *inp, float dx, float dy);

/* Multi-player local input (slots 0..3: dedicated SDL3 gamepads + 4-zone split keyboard) */
#define ENG_MAX_PLAYERS 4

typedef enum {
    ENG_PDEV_AUTO = 0,     /* Dedicated gamepad + keyboard zone */
    ENG_PDEV_KEYBOARD = 1, /* Keyboard zone only */
    ENG_PDEV_GAMEPAD = 2   /* Dedicated gamepad only */
} eng_player_dev_t;

void eng_input_set_split_keyboard(eng_input_t *inp, bool enabled);
bool eng_input_is_split_keyboard(const eng_input_t *inp);
void eng_input_set_player_device(eng_input_t *inp, int player_idx, eng_player_dev_t mode, int pad_slot);
int eng_input_gamepad_count(const eng_input_t *inp);
bool eng_input_player_has_gamepad(const eng_input_t *inp, int player_idx);
bool eng_input_player_down(const eng_input_t *inp, int player_idx, const char *action);
bool eng_input_player_pressed(const eng_input_t *inp, int player_idx, const char *action);
eng_vec2_t eng_input_player_move(const eng_input_t *inp, int player_idx);
eng_vec2_t eng_input_player_look(const eng_input_t *inp, int player_idx);
void eng_input_inject_player_action(eng_input_t *inp, int player_idx, const char *action, bool down);

/* Deterministic frame snapshot & replay playback injection */
#define ENG_INPUT_MAX_SNAP_AXES 32

typedef struct {
    float dt;
    uint64_t action_mask;
    uint8_t axis_count;
    uint8_t axis_idx[ENG_INPUT_MAX_SNAP_AXES];
    float axis_val[ENG_INPUT_MAX_SNAP_AXES];
    eng_vec2_t mouse_pos;
    eng_vec2_t mouse_delta;
    float wheel_y;
    uint8_t player_mask[ENG_MAX_PLAYERS];
    eng_vec2_t player_move[ENG_MAX_PLAYERS];
    eng_vec2_t player_look[ENG_MAX_PLAYERS];
} eng_input_frame_t;

size_t eng_input_action_count(const eng_input_t *inp);
const char *eng_input_action_name(const eng_input_t *inp, size_t idx);
size_t eng_input_axis_count(const eng_input_t *inp);
const char *eng_input_axis_name(const eng_input_t *inp, size_t idx);
void eng_input_capture_frame(const eng_input_t *inp, float dt, eng_input_frame_t *out);
void eng_input_apply_frame(eng_input_t *inp, const eng_input_frame_t *frame,
                           const char *const *action_names, size_t action_count,
                           const char *const *axis_names, size_t axis_count);
void eng_input_clear_replay_override(eng_input_t *inp);

/* JSON serialization for rebindable controls */
size_t eng_input_save_bindings_json(const eng_input_t *inp, char *out_buf, size_t out_cap);
bool eng_input_load_bindings_json(eng_input_t *inp, const char *json_src, char *err_buf, size_t err_cap);

#ifdef __cplusplus
}
#endif

#endif /* ENG_INPUT_H */
