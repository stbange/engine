# Platform, Windowing, Rebindable Input, Mobile Touch & WebXR Specification

## Purpose
Defines SDL3 window/context management (`eng_platform`), OpenGL function loading (`eng_gl`), unified action-mapped input (`eng_input`), automatic mobile web touch controls, and stereo WebXR (`eng_xr`).

## Requirements

### Requirement: Cross-Platform SDL3 Windowing and Headless Dummy Mode
The engine SHALL manage OpenGL 3.3 Core (Desktop) and WebGL2 / GLES 3.0 (Web) contexts via SDL3, supporting resizing, fullscreen/borderless toggles, multi-monitor placement, VSync, HiDPI scaling, and GPU-less `--headless` execution.

#### Scenario: Headless initialization in CI
- **WHEN** `engine` starts with `--headless` on a machine without a physical display or audio card
- **THEN** `eng_platform` initializes `SDL_VIDEODRIVER=dummy` and `SDL_AUDIODRIVER=dummy` with a software/offscreen GL target and runs deterministically

### Requirement: Rebindable Logical Action and Axis Mapping
The engine SHALL map keyboard (with primary and alternate key bindings per action so `WASD` and `Arrows` work simultaneously), mouse, SDL3 gamepad, touch, and WebXR controller inputs onto named actions and axes persisted in JSON, including configurable input buffering, coyote-time helpers, and relative mouse/pointer lock (`eng_platform_set_mouse_lock`, `eng_platform_is_mouse_lock`, `eng.input.set_mouse_lock`, `eng.input.mouse_delta`, `eng.camera.fps_steer`).

#### Scenario: Runtime action rebinding
- **WHEN** a player or Lua script rebinds action `"jump"` from `Space` to `GamepadSouth` and saves bindings
- **THEN** `eng_input_pressed("jump")` triggers on `GamepadSouth` and persists cleanly to JSON

#### Scenario: Pointer-locked mouse look and camera-relative WASD strafing
- **WHEN** a first-person or free-roam game requests mouse lock (`eng.input.set_mouse_lock(true)` or `eng.camera.fps_steer`) and the player clicks the canvas on Web or Desktop
- **THEN** pointer lock engages (`ESC` releases), mouse movement rotates camera yaw/pitch freely, and both `W`/`S`/`A`/`D` and `Arrow` keys steer forward/backward and strafe left/right relative to camera yaw without orbiting a fixed point

### Requirement: Multi-Player Local Input (Per-Player Gamepads and Split Keyboard Zones)
The engine SHALL support up to 4 independent local player input slots (`1..4`), hot-plugging SDL3 gamepads by device ID across Desktop and Web while providing optional non-overlapping 4-zone split-keyboard bindings (`WASD`, `Arrows`, `IJKL`, `TFGH`/`Numpad`) and per-player virtual input injection for playtests.

#### Scenario: Four-player mixed gamepad and split-keyboard input isolation
- **WHEN** split-keyboard mode is enabled and multiple SDL3 gamepads connect
- **THEN** each player slot (`1..4`) independently reads its assigned keyboard zone and/or dedicated gamepad axes and buttons via `eng.input.player_*` without cross-talk between players

### Requirement: Automatic Mobile Web Touch Controls
The engine SHALL detect touch-primary mobile browsers on Web builds and activate an adaptive, safe-area-aware touch UI matching `touch_preset` (`dual_stick` analog thumbstick + touch-look pad, `dpad_buttons` 8-way D-pad, `steering` paddles/pedals, or `tap_drag`), with live orientation resize sync, zen bar hide, and a mobile settings drawer.

#### Scenario: Mobile browser touch activation
- **WHEN** a game loads in a mobile touch browser (`maxTouchPoints > 0` / touch event detected) or rotates between portrait and landscape
- **THEN** the Web player syncs canvas dimensions via `eng_web_resize`, activates the matching virtual touch preset (`dual_stick`, `dpad_buttons`, `tap_drag`, or `steering`) with customizable layout/sensitivity/opacity/left-handed settings, and feeds analog stick, look deltas, and action buttons into `eng_input`

### Requirement: Full Stereo WebXR Immersive-VR Support
The engine SHALL support WebXR `immersive-vr` sessions (`XRWebGLLayer`), rendering left and right eye viewports with per-eye view/projection matrices and mapping headset + dual 6DoF hand-controller poses into `eng_xr` and `eng_input`.

#### Scenario: Stereo WebXR frame submission
- **WHEN** a user enters VR via `"Enter VR"` in any game (`diorama`, `cockpit`, `first_person`, or `6dof` mode)
- **THEN** `eng_xr` binds `XRWebGLLayer.framebuffer` and renders both stereo eye views without overwriting FBO `0`
