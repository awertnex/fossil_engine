# changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to
[Semantic Versioning](https://semver.org/spec/v2.0.0.html).

>**NOTES:**
>- the changelog format is based on
   [Keep a Changelog](https://keepachangelog.com/en/1.1.0/) since engine version
   `v0.16.0-beta`, with some modification: changelogs start as lower-case,
   change headers are level 4 instead of level 3.
>- history is mixed with the repo
   [heaven-hell_continuum](https://github.com/awertnex/heaven-hell_continuum)
   since this engine originated from the making of that game and later was moved
   here at engine version `v0.3.3-beta` (2026-01-24), which makes `v0.3.4-beta`
   the first version of the engine as standalone in this repo.

## [0.24.0-beta] - 2026-12-10

#### added
- add log dir separation by session ID: each session spawns its own subdirectory
  within the main log directory 'fossil/fossil/fossil/logs/' at deployment root.
- add function `fsl_ui_element_flags_add()`: add flags for things like expand-X
  and expand-Y, center-X and center-Y.
    - flags at enum `fsl_ui_element_flag`.
- add function `fsl_ui_element_flags_remove()`: remove flags like expand-X and
  expand-Y.
    - flags at enum `fsl_ui_element_flag`.

#### removed
- remove function `fsl_render_set()`.

#### fixed
- fix UI element parent-child relationship bug: child elements potentially
  copying stale bake transforms from the parent before parent bakes, the fix was
  dirty but I don't mind it right now, it's to check if the parent needs baking
  before the child bakes its transform.

## [0.23.1-beta] - 2026-12-09

#### fixed
- add missing `GLFW_INCLUDE_NONE` define 'src/input/input_key_codes.c'.

## [0.23.0-beta] - 2026-12-09

#### added
- add better handling of input key codes between keyboard and mouse codes.
- add symlinks for engine binary versioning.
- add Makefile, currently builds debug version only.
- add generational index for render size and UI elements.
- add UI label rendering: `fsl_ui_element_label`.
- add functions:
    - `fsl_ui_element_text_font_set()`: set font to use for a label.
    - `fsl_ui_element_text_shadow_set()`: enable/disable drop-shadow for
      a label and specify shadow distance.
    - `fsl_ui_element_text_shadow_tint_hex_set()`: set label tint in HEX
      format.
    - `fsl_ui_element_text_shadow_tint_rgba_set()`: set label tint in
      RGBA format.
    - `fsl_ui_element_text_string_set()`: set label string.
- add parameters `multisample` and `samples` to struct `fsl_fbo`.

#### changed
- update buildtool version to `v1.9.0`.
- change function name `input_key_states_update_internal()` ->
  `input_state_update_internal()`.
- change function name `fsl_ui_element_callback_set()` ->
  `fsl_ui_element_event_callback_set()`.

#### removed
- remove parameter `roll` from function `fsl_projection_perspective_update()`.
- remove parameters `multisample` and `samples` from function
  `fsl_fbo_realloc()` because they're now cached in the struct itself.

#### fixed
- fix roll rotation in function `fsl_projection_perspective_update()`.
- fix UI element parent-child relationships:
    - children now do push onto the parents' array.
    - dirty parent now bakes children.

#### security
- the function `fsl_projection_perspective_update()` has gimbal lock.
- UI elements bake every time you call a modification function on it. (e.g.,
  calling `fsl_ui_element_position_set()`.)

## [0.22.0-beta] - 2026-12-03

#### changed
- rename global platform string `FSL_PLATFORM` for windows: `win` -> `windows`.
- change global memory handles to buffers, handles are now managed internally:
    - `fsl_texture_buf`.
    - `fsl_shader_buf`.
    - `fsl_font_buf`.
    - `fsl_mesh_buf`.
- rename memory arena `mem_arena_internal` -> `mem_arena_engine_assets_internal`
  and move intialization and freeing from engine module to assets module.
- move file 'src/time/' and its header into a new module 'time/'.
- logger buffer is now managed internally and its pointer cache is refreshed
  when needed.
- move linux and windows memory function implementations from
  'src/platform_linux.c' and 'src/platform_windows.c' to the 'memory/' module.
- move linux and windows file_io function implementations from
  'src/platform_linux.c' and 'src/platform_windows.c' to the 'file_io/' module.
- move linux and windows process function implementations from
  'src/platform_linux.c' and 'src/platform_windows.c' to the new 'process/'
  module.

#### removed
- remove global platform string `FSL_FILE_NAME_PLATFORM`, use `FSL_PLATFORM`.

## [0.21.1-beta] - 2026-12-03

#### fixed
- fix UI event "hold" continuously writing the mouse position diff.
- fix function `fsl_mem_arena_callback_remap_set()` to match function's internal
  name.

## [0.21.0-beta] - 2026-12-02

#### added
- add function `fsl_mem_arena_remap_callback_set()`: set a callback to be
  invoked when memory arena expands.
- add function `fsl_mem_handle_cache()`: cache handle's pointer into the handle.
- add dynamic allocation for UI elements, now you can declare a
  `fsl_ui_element`, initialize it using `fsl_ui_element_init()`, pass the
  element type and it will allocate the required resources internally based on
  type, and save their address in the header.

#### changed
- change function name `fsl_ui_element_type_set()` -> `fsl_ui_element_init()`.
- pushing a memory handle onto a memory arena will cache its pointer by default.

#### removed
- remove UI element header from all element types, now element types are
  allocated internally and returned to the header as its data.
- remove struct definition `fsl_ui_element_header`, no longer needed due to new
  architecture.

## [0.20.3-beta] - 2026-12-01

#### fixed
- fix weird lingering font size state when drawing with multiple font sizes in
  the same text batch.

## [0.20.2-beta] - 2026-12-01

#### added
- add support for text indent size alignment.

#### fixed
- fix text Y-alignment not working on single-line text.

## [0.20.1-beta] - 2026-12-01

#### added
- add mouse-hold support for UI elements.
- add tint support for UI elements:
    - `fsl_ui_element_sprite`.
    - `fsl_ui_element_panel`.
    - `fsl_ui_element_button`.
- add parameter `mouse_release_pos` for mouse release event in UI element
  listening.
- add UI element unique ID for better debugging, with better error messages.

#### changed
- change function name `fsl_ui_element_tint_rgba_set_func()` ->
  `fsl_ui_element_tint_set_func()` so to use same function for both HEX and RGBA
  function macro-wrappers.

#### removed
- remove function `fsl_ui_element_tint_hex_set_func()`.
- remove tint clamping UI elements. (values outside of range [0.0, 1.0] are now
  possible.)

#### fixed
- fix UI element interpreting mouse hold as mouse click.
- fix UI element responding to mouse hold while entering element with the mouse
  button held.

## [0.20.0-beta] - 2026-12-01

#### added
- add UI element double-assignment checking to prevent unnecessary re-baking.
- add basic support for UI custom drawables. (element type
  `fsl_ui_element_custom`.)

#### changed
- change UI element struct name `fsl_ui_element_panel_9_slice` to
  `fsl_ui_element_panel`.
- change UI element type name `FSL_UI_ELEMENT_TYPE_PANEL_9_SLICE` to
  `FSL_UI_ELEMENT_TYPE_PANEL`.
- change function name `fsl_ui_element_9_slice_set()` to
  `fsl_ui_element_corner_size_set()`.

#### removed
- remove parameter `fbo` from function `fsl_ui_element_draw_callback_set()`.
- remove deprecated parameter `texture` from struct `fsl_ui_element_header`.
- remove parameter `texture` from struct `fsl_ui_element_rectangle`.
- remove deprecated parameter `is_9_slice` from function
  `fsl_ui_element_9_slice_set()`. (function now named
  `fsl_ui_element_corner_size_set()`.)

#### fixed
- fix incorrect 9-slice UV measurements.
- fix function `fsl_text_start()` redoing font rasterization when font size
  didn't change.

## [0.19.0-beta] - 2026-11-16

#### added
- add plugin `big_num_separator`: separate big numbers with commas.
- add function `fsl_ui_element_tint_rgba_set()`: set tint/color of a UI element,
  in RGBA format.
- add function `fsl_ui_element_tint_hex_set()`: set tint/color of a UI element,
  in hex format.
- add function `fsl_str_to_i32()`: convert a string to a signed 32-bit integer.
- add function `fsl_ui_element_draw_callback_set()` for custom drawables.
- add function `fsl_ui_element_type_set()`: set element type and default values.
- add type `fsl_ui_quad_1_slice`: a 1-slice quad. (a sprite)
- add type `fsl_ui_quad_9_slice`: a 9-slice quad.
- add type `fsl_ui_element_rectangle`: solid colored rectangle.
- add type `fsl_ui_element_container`: invisible container to attach other UI
  elements to.
- add type `fsl_ui_element_button`: basic button panel.
- add error code `FSL_ERR_TYPE_MISMATCH`: data types not matching requirements.

#### changed
- change struct name `fsl_ui_element_panel` to `fsl_ui_element_sprite`.
- move parameter `slice_size` from struct `fsl_ui_transform` to struct
  `fsl_ui_quad_9_slice`.

#### deprecated
- deprecated parameter `is_9_slice` in function `fsl_ui_element_9_slice_set()`,
  9-slice is now reliant on element type.

#### removed
- remove parameters `uv_pos_baked`, `uv_size_baked`, `pos_baked` and
  `size_baked` from struct `fsl_ui_transform` and put in new struct
  `fsl_ui_quad`.
- remove struct `fsl_ui_drawable_quad` and replace with struct `fsl_ui_quad`.
- remove deprecated struct `fsl_ui_panel_nine_slice`.

## [0.18.0-beta] - 2026-11-02

#### added
- add 'len' and 'distance' functions to `math/` module.

#### changed
- change function name `fsl_ui_element_set_callback()` to
  `fsl_ui_element_callback_set()`.
- change function name `fsl_ui_element_set_9_slice()` to
  `fsl_ui_element_9_slice_set()`.
- change function name `fsl_ui_element_set_alignment()` to
  `fsl_ui_element_alignment_set()`.
- change function name `fsl_ui_element_set_scale()` to
  `fsl_ui_element_scale_set()`.
- change function name `fsl_ui_element_set_size()` to
  `fsl_ui_element_size_set()`.
- change function name `fsl_ui_element_set_position()` to
  `fsl_ui_element_position_set()`.
- change function name `fsl_ui_element_set_uv()` to
  `fsl_ui_element_uv_set()`.
- change function name `fsl_ui_element_set_texture()` to
  `fsl_ui_element_texture_set()`.
- change function name `fsl_get_text_height()` to `fsl_text_height_get()`.
- change function name `fsl_engine_set_runtime_path()` to
  `fsl_engine_runtime_path_set()`.
- change function name `fsl_engine_link_libs()` to `fsl_engine_libs_link()`.
- change function name `fsl_convert_u64_to_str()` to `fsl_u64_to_str()`.
- change function name `fsl_convert_i32_to_str()` to `fsl_i32_to_str()`.
- change function name `fsl_convert_str_to_f64()` to `fsl_str_to_f64()`.
- change function name `fsl_convert_str_to_f32()` to `fsl_str_to_f32()`.
- change function name `fsl_convert_str_to_i64()` to `fsl_str_to_i64()`.
- change function name `fsl_convert_str_to_u64()` to `fsl_str_to_u64()`.
- change function name `fsl_convert_str_to_u32()` to `fsl_str_to_u32()`.
- change function name `fsl_convert_char_to_int()` to `fsl_char_to_int()`.
- change function name `fsl_find_token()` to `fsl_token_find()`.
- change function name `fsl_strip_non_printable()` to
  `fsl_non_printable_strip()`.
- change function name `fsl_skip_spaces()` to `fsl_whitespace_skip()`.
- change function name `fsl_swap_string_char()` to `fsl_string_swap_char()`.
- change function name `fsl_swap_strings()` to `fsl_string_swap()`.
- change function name `fsl_swap_bits_u64()` to `fsl_bits_swap_u64()`.
- change function name `fsl_swap_bits_u32()` to `fsl_bits_swap_u32()`.
- change function name `fsl_swap_bits_u8()` to `fsl_bits_swap_u8()`.
- change function name `fsl_swap_bits()` to `fsl_bits_swap()`.
- change function name `fsl_print_bits()` to `fsl_bits_print()`.
- change function name `fsl_log_output_internal()` to `fsl_log_output_func()`.
- change function name `fsl_get_base_name()` to `fsl_base_name_get()`.
- change function name `fsl_retract_path()` to `fsl_path_retract()`.
- change function name `fsl_posix_slash()` to `fsl_slash_posix()`.
- change function name `fsl_normalize_slash()` to `fsl_slash_normalize()`.
- change function name `fsl_check_slash()` to `fsl_slash_check()`.
- change function name `fsl_get_path_absolute()` to `fsl_path_absolute_get()`.
- change function name `fsl_append_file()` to `fsl_file_append()`.
- change function name `fsl_write_file()` to `fsl_file_write()`.
- change function name `fsl_copy_dir()` to `fsl_dir_copy()`.
- change function name `fsl_copy_file()` to `fsl_file_copy()`.
- change function name `fsl_get_dir_entry_count()` to
  `fsl_dir_entry_count_get()`.
- change function name `fsl_get_dir_contents()` to `fsl_dir_contents_get()`.
- change function name `fsl_get_file_contents()` to `fsl_file_contents_get()`.
- change function name `fsl_get_file_type()` to `fsl_file_type_get()`.
- change function name `fsl_change_dir()` to `fsl_dir_change()`.
- change function name `fsl_make_dir()` to `fsl_dir_make()`.
- change function name `fsl_is_dir_exists()` to `fsl_dir_is_exists()`.
- change function name `fsl_is_file_exists()` to `fsl_file_is_exists()`.
- change function name `fsl_log_output_internal()` to `fsl_log_output_func()`.
- change symbol `logger_core` to `fsl_log_core`.
- change function name `fsl_get_time_raw_nsec()` to `fsl_time_raw_nsec_get()`.
- change function name `fsl_get_time_raw_usec()` to `fsl_time_raw_usec_get()`.
- change function name `fsl_get_time_nsec()` to `fsl_time_nsec_get()`.
- change function name `fsl_get_time_nsecf()` to `fsl_time_nsecf_get()`.
- change function name `fsl_get_time_delta_nsec()` to
  `fsl_time_delta_nsec_get()`.
- change function name `fsl_get_time_str()` to `fsl_time_str_get()`.
- change function name `fsl_limit_framerate()` to `fsl_framerate_limit()`.
- change function name `fsl_get_path_bin_root()` to `fsl_path_bin_root_get()`.
- change function name `fsl_process_screenshot_request()` to
  `fsl_screenshot_request_respond()`.
- change function name `fsl_request_skip_mouse_delta()` to
  `fsl_request_mouse_delta_skip()`.
- change function name `fsl_change_render()` to `fsl_render_set()`.
- change function name `fsl_engine_get_string()` to `fsl_engine_string_get()`.
- change function name `fsl_update_render_settings()` to
  `fsl_render_settings_update()`.
- change function name `fsl_engine_running()` to `fsl_engine_is_running()`.
- change function name `fsl_asset_get_metadata()` to `fsl_asset_metadata_get()`.
- change function name `fsl_asset_set_metadata()` to `fsl_asset_metadata_set()`.
- change files 'assets/fonts/dejavu-fonts-ttf/*ansi.ttf' to
  'assets/fonts/dejavu-fonts-ttf/*latin_1.ttf'.
- change file 'src/dir.c' to 'src/file_io/file_io.c' and update all references.
- change file 'src/h/dir.h' to 'src/file_io/file_io.h' and update all
  references.

## [0.17.0-beta] - 2026-10-18

#### added
- add basic 'README.md' documentation and overview.

#### changed
- update 'glad' version: `v0.1.36` -> `v2.0.8`.
- change directory name 'tests/' to 'examples/'.
- change math 'length' and 'distance' functions names to 'squared' variants
  (non-squared variants will be added in a future version so to not introduce
  silent bugs).
- change entire plug-in function names and plug-in name from 'noise_sampler' to
  'torus_noise' (Torus Noise).

#### security
- the 'obj' loader possibly has a bug due to hash-table collisions:
    - sometimes faces disappear when ordered in specific ways in the obj file.
- the 'obj' loader does not handle concave faces smartly, just loads them as
  they are.
- function `fsl_mem_arena_pop()` does not use arena's freelist yet.

## [0.16.0-beta] - 2026-07-11

#### changes
- re-wrote math library to include implementations of all math functions for all
  math types.
- changed all matrix functions names from 'fsl_matrix_*' to 'fsl_*_<type>'.
- changed function `fsl_get_swept_aabb()` from floats to doubles.

#### additions
- added model asset-type.
- added model transform baking and model drawing with textures.
- added engine prefix to transform types.
- added kinematics types and functions, and physics materials.

#### known bugs and flaws
- the 'obj' loader possibly has a bug due to hash-table collisions:
    - sometimes faces disappear when ordered in specific ways in the obj file.
- the 'obj' loader does not handle concave faces smartly, just loads them as
  they are.
- function `fsl_mem_arena_pop()` does not use arena's freelist yet.

## [0.15.0-beta] - 2026-07-01

#### changes
- improved perlin-noise performance by changing interpolation per axis to
  corner weight multiplication.
- improved perlin-noise gradient axis hashing randomness.
- shortened double-press time interval to half as long.

#### additions
- new seamless-tiling noise sampler plug-in.
- added functions `fsl_bilerp_f32()` and `fsl_trilerp_f32()` for
  bi-linear interpolation and tri-linear interpolation.

#### known bugs and flaws
- the 'obj' loader possibly has a bug due to hash-table collisions:
    - sometimes faces disappear when ordered in specific ways in the obj file.
- the 'obj' loader does not handle concave faces smartly, just loads them as
  they are.
- function `fsl_mem_arena_pop()` does not use arena's freelist yet.

## [0.14.0-beta] - 2026-06-22

#### fixes
- fixed mouse delta spike when resizing window.

#### changes
- enabled compiler optimizations (-Ofast).
- change disivion by `frequency` in perlin-noise functions to multiplication.
- change parameters in perlin-noise functions from integer coordinates to
  floating point coordinates.
- optimized perlin-noise functions by expanding interpolation math to
  weighted-sum math.

#### deletions
- removed function `fsl_lerp_cubic_f32()` because it was smoothstep, not cubic
  interpolation, use `fsl_smoothstep_f32()` instead.

#### known bugs and flaws
- the 'obj' loader possibly has a bug due to hash-table collisions:
    - sometimes faces disappear when ordered in specific ways in the obj file.
- the 'obj' loader does not handle concave faces smartly, just loads them as
  they are.
- function `fsl_mem_arena_pop()` does not use arena's freelist yet.

## [0.13.0-beta] - 2026-06-17

#### additions
- added function `fsl_request_skip_mouse_delta()` to skip garbage delta when
  centering/setting mouse position.
- added new perlin-noise section in 'math/' module.

#### known bugs and flaws
- the 'obj' loader possibly has a bug due to hash-table collisions:
    - sometimes faces disappear when ordered in specific ways in the obj file.
- the 'obj' loader does not handle concave faces smartly, just loads them as
  they are.

## [0.12.1-beta] - 2026-06-15

#### fixes
- fixed build script not copying header 'buildtool_config.h' to deployment
  directory.

#### known bugs and flaws
- the 'obj' loader possibly has a bug due to hash-table collisions:
    - sometimes faces disappear when ordered in specific ways in the obj file.
- the 'obj' loader does not handle concave faces smartly, just loads them as
  they are.

## [0.12.0-beta] - 2026-06-15

#### additions
- added 'button_pressed' texture.

#### changes
- updated test `game_hhc` to a later version of 'Heaven-Hell Continuum' in
  mid-development.
- move header 'buildtool_config.h' to the root of engine source.

#### fixes
- fixed weird UI 9-slice dimensions.
- fixed UI panel texture not showing up as transparent (the texture file
  itself was fully opaque).
- fixed UI element not regestering mouse RELEASE event.

#### deletions
- removed deprecated shader `ui_9_slice`.
- removed function `fsl_ui_push_panel()` since it was never completed and never
  used.
- removed deprecated parameters `offset_x`, `offset_y`, `align_x` and `align_y`
  in function `fsl_ui_draw()`.
- removed deprecated parameter `nine_slice` in function `fsl_ui_start()`.
- removed deprecated function `fsl_ui_draw_9_slice()`.
- removed deprecated functions `fsl_input_context_set()` and
  `fsl_key_bind_attach()`.
- removed deprecated parameter `context` in function `fsl_key_bind_init()`.

#### known bugs and flaws
- the 'obj' loader possibly has a bug due to hash-table collisions:
    - sometimes faces disappear when ordered in specific ways in the obj file.
- the 'obj' loader does not handle concave faces smartly, just loads them as
  they are.

## [0.11.0-beta] - 2026-06-12

#### changes
- changed size parameter in UI element drawing from UV-relative to constant
  pixel size.
- changed parameter `usage` in function `fsl_mesh_generate()` to `draw_type`,
  with type `fsl_draw_type`.
- changed UI drawing from using uniforms to pass position and size to uploading
  position and size to a dynamic vertex buffer.

#### additions
- added UI element attachment and position following of parent.
- added UI element detachment from parent.
- added UI event listening and callback attachment to elements:
    - added ENTER, HOVER, LEAVE, CLICK, HOLD and RELEASE event listening and
      handling.
    - added function `fsl_ui_element_set_callback()` for attaching callbacks to
      elements (listening happens within function `fsl_ui_element_draw()`).
- added UI 9-slice setter function `fsl_ui_element_set_9_slice()`.
- added support for drawing 9-slice using the same functions and struct as a
  regular element.
- exposed function `fsl_ui_element_bake()` to manually bake/refresh element
  parameters (also called automatically from function `fsl_ui_element_draw()` if
  transform dirty).

#### deletions
- removed deprecations from v0.9.0-beta and earlier:
    - struct `fsl_mesh` parameters `vbo`, `vbo_len`, `vbo_data`, `ebo`,
      `ebo_len` and `ebo_data`.
    - function `fsl_get_camera_lookat_angles()`.
    - shader 'ui_deprecated'.

#### deprecations
- deprecated parameter `nine_slice` in function `fsl_ui_start()`.
- deprecated shader `ui_9_slice`, shader `ui` will be used instead.
- deprecated functions `fsl_key_bind_attach()` and `fsl_input_context_set()`.
- deprecated parameter `context` in function `fsl_key_bind_init()`.

#### bugs and flaws
- the 'obj' loader possibly has a bug due to hash-table collisions:
    - sometimes faces disappear when ordered in specific ways in the obj file.
- the 'obj' loader does not handle concave faces smartly, just loads them as
  they are.
- game UI is clunky right now because new UI API and didn't bother to change it,
  yet.

## [0.10.1-beta] - 2026-06-10

#### additions
- (2026-06-09): added new UI module with panel-baking and easier drawing.

#### fixes
- (2026-06-10): fixed nonexistent alpha in UI shader.
- (2026-06-09): fixed wrong alpha calculation in macro `fsl_color_v4_to_hex()`.

#### deprecations
- (2026-06-09): deprecated parameters `offset_x`, `offset_y`, `align_x` and
                `align_y` in function `fsl_ui_draw()`, use new UI module
                'src/ui/ui.h' instead:
                    - function `ui_element_set_texture()` to set a texture for
                      an element.
                    - function `ui_element_set_uv()` to set UV coordinates of an
                      element in its texture.
                    - function `ui_element_set_position()` to position an
                      element on screen.
                    - `ui_element_set_size()` to set size of an element on
                      screen.
                    - `ui_element_set_scale()` to set scaling of an element for
                      its 'scaled' parameters.
                    - `ui_element_set_alignment()` to set align an element on
                      screen in respect to its final position and size.
                    - `ui_element_attach()` to attach a UI element to another
                      (e.g., button in a menu).
                    - `ui_element_draw()` to draw UI element and its children,
                      recursively and in order of attachment.

#### bugs and flaws
- the 'obj' loader possibly has a bug due to hash-table collisions:
    - sometimes faces disappear when ordered in specific ways in the obj file.
- the 'obj' loader does not handle concave faces smartly, just loads them as
  they are.
- game UI is clunky right now because new UI API and didn't bother to change it,
  yet.

## [0.10.0-beta] - 2026-06-07

#### changes
- (2026-06-07): made copying of a directory and a sub directory of the same name
                not place them inside each other.
- (2026-06-07): added copying of empty directories to function `fsl_copy_dir()`.
- (2026-06-06): deprecated function `fsl_get_camera_lookat_angles()`.
- (2026-06-06): added function `fsl_camera_lookat_update()`.
- (2026-06-06): function `fsl_camera_movement_update()` now actually updates
                camera perspective (calls `fsl_projection_perspective_update()`
                automatically).
- (2026-06-06): camera struct now has a projection `fsl_projection` in it.
- (2026-06-03): added new standard mesh 'skybox'.
- (2026-06-02): added function `fsl_rle()` for run-length data compression.

## [0.9.0-beta] - 2026-05-31

#### changes
- (2026-05-29): added math types `angle_f32` and `angle_f64` to store an angle
                along with its cached sine, cosine and tangent values, and
                functions `fsl_angle_f32()` and `fsl_angle_f64()` to calculate
                all three.
- (2026-05-29): added engine's mesh format 'Fossil Mesh' (.fmesh), now, loaded
                meshes get automatically cooked into '.fmesh' for next time
                and will be loaded instead when found.
- (2026-05-27): deprecate `vbo_data` and `ebo_data` arrays in struct `fsl_mesh`.
- (2026-05-27): added `fsl_vbo` data type and its initialization and freeing
                functions.
- (2026-05-27): added string functions:
                - `fsl_is_digit()`.
                - `fsl_skip_spaces()`.
                - `fsl_strip_non_printable()`.
                - `fsl_convert_char_to_int()`.
                - `fsl_convert_str_to_u32()`.
                - `fsl_convert_str_to_u64()`.
                - `fsl_convert_str_to_f32()`.
                - `fsl_convert_str_to_f64()`.
                - `fsl_hash_djb2_u64()`.
                - `fsl_hash_fnv1a_u64()`.
                - `fsl_find_hash_u64()`.
- (2026-05-27): added mesh-drawing function `fsl_mesh_draw()`.
- (2026-05-27): moved camera structs and functions from 'engine/' module to
                'assets/' module.
- (2026-05-25): added 'Wavefront OBJ' mesh format loader:
                - parses vertices (x, y, z[, w]), normals (x, y, z), UVs
                  (u[, v]) and, of course, faces.
                - skips all non-printable characters.
                - handles optional parameters.
                - hashes vertex entries to de-duplicate.
                - triangulates faces in fan-pattern.
- (2026-05-14): removed 'TRACE' logs from release builds completely.
- (2026-05-14): added feature 'input contexts' (input layers), and made context
                0 the default input context (always active).
- (2026-05-13): including dependency 'stb_truetype.h' is no longer required in
                order to use assets module externally.
- (2026-05-12): added parameters `size_x` and `size_y` to functions
                `fsl_fbo_init()` and `fsl_fbo_realloc()`.

#### bugs and flaws
- function `fsl_mem_arena_pop()` removes the member but doesn't use the freelist.
- test 'game_hhc' saves chunks as separate files on disk, in one directory,
  which is very taxing for file I/O.

## [0.8.0-beta] - 2026-05-11

#### changes
- (2026-05-11): replaced all `PATH_MAX` and `NAME_MAX` with `FSL_PATH_CAP` and
                `FSL_ID_CAP` respectively.
- (2026-05-11): removed standard header 'limits.h' from engine header 'limits.h'.
- (2026-05-11): added function `fsl_mem_arena_pop()`.
- (2026-05-10): changed memory arena internals from pointers to offsets.
- (2026-05-06): removed functions `fsl_mem_request_page_size()` and
                `_fsl_mem_request_page_size()`, no longer needed.
- (2026-05-06): added guards around log macros to check for log level, the old
                system used to be that 'DEBUG' and 'TRACE' logs were removed by
                the pre-processor in release builds, it's changed so that log
                calls are always there, but there's a cheap if-guard around
                them.
- (2026-05-05): removed parameter `_render` from function `fsl_engine_init()`.
- (2026-05-05): added parameter `bindless` to function `fsl_texture_init()`
                and combined `fsl_texture_generate()` with `fsl_texture_init()`.
- (2026-05-05): removed member `format_internal` and `buf` from struct
                `fsl_texture`.
- (2026-05-05): removed parameter `format_internal` from functions
                `fsl_texture_init()` and `fsl_texture_generate()`.
- (2026-05-04): added parameters `name`, `file` and `path` to functions:
                - `fsl_texture_init()`.
                - `fsl_mesh_generate()`.
                - `fsl_font_init()`.
- (2026-05-04): added asset module.
- (2026-04-29): updated 'buildtool' version to 'v1.8.4-beta'.
- (2026-04-29): moved 'logger.c' and 'logger.h' into their own directory
                'logger/'.
- (2026-04-29): hide function `fsl_logger_init()` and change name to
                `_fsl_logger_init()` (automatically called from
                `fsl_engine_init()`).
- (2026-04-29): remove param `log_dir_not_found` from function
                `fsl_logger_init()`.
- (2026-04-29): remove param `_log_dir` from function `fsl_engine_init()` and
                function `fsl_logger_init()`.
- (2026-04-28): add math functions:
                - `fsl_min_v3f64(v3f64 v)`.
                - `fsl_max_v3f64(v3f64 v)`.
                - `fsl_min_axis_v3f64(v3f64 v)`.
                - `fsl_max_axis_v3f64(v3f64 v)`.
- (2026-04-28): add shader hot reloading support (just call the function
                `fsl_shader_program_init()` again on the same
                `fsl_shader_program` struct) with fallback support (hot
                reloading and fallback won't work for the function
                `fsl_shader_init()`).
- (2026-04-28): add struct `fsl_key_bind` to define key combinations more
                easily.

## bugs and flaws
- `fsl_mem_arena_push()` doesn't have a proper implementation for the freelist,
  even tho a freelist is defined within the arena, same deal with
  `fsl_mem_arena_pop()` and `fsl_mem_arena_init()`.
- UI module is still very weak, but it can draw text, textures and 9-slice
  textures.

## [0.7.0-beta] - 2026-04-27

#### changes
- (2026-04-23): add engine version to the stdout info on engine start
- (2026-04-15): many small bug fixes
- (2026-04-13): officially compile the engine in C89
- (2026-04-13): change function `fsl_log_output()` to take a string instead of
                variadic arguments
- (2026-02-07): remove parameter `size` from function `fsl_texture_init()`
                because not needed
- (2026-02-07): add cflag `-Wpedantic` to engine build and fix all pedantic
                warnings
- (2026-02-06): remove function `fsl_text_stop()`, use `fsl_ui_stop()` instead

#### bugs and flaws
- floating point exception when flying too fast horizontally at a dense area of
  objects (yes, I broke it again, but this time it's weirdly stable at fast
  vertical collisions)

## [0.6.0-beta] - 2026-02-06

#### changes
- (2026-02-04): change `fsl_ui_fbo_blit()` and `fsl_text_fbo_blit()` to
                `fsl_fbo_blit()` and move from `text.h` and `ui.h` to `core.h`
- (2026-02-04): hide function `fsl_text_init()` and move inside function
                `fsl_ui_init()`
- (2026-02-04): remove parameter `*fbo` from function `fsl_ui_start()`
- (2026-02-04): change flag `FSL_FLAG_LOAD_DEFAULT_SHADERS` to
                `FSL_FLAG_NO_DEFAULT_SHADERS` to make loading default shaders
                the default choice
- (2026-02-04): merge `src/h/text.h` into `src/h/ui.h` and use single fbo for
                both
- (2026-02-03): make multisampled text rendering
- (2026-02-03): remove `fbo` parameter from function `fsl_text_start()`
- (2026-02-03): optimize text rendering: change texture atlas to texture array
- (2026-02-02): group logger globals into one struct `fsl_logger_core`

## [0.5.0-beta] - 2026-02-01

#### changes
- (2026-01-31): Add text window restriction
- (2026-01-31): Fix missing `fsl_render.ndc_scale` at init time
- (2026-01-31): Add 9-slice UI
- (2026-01-31): Add test `nine_slice`
- (2026-01-31): Split `fsl_str_libs[][]` into internal and external arrays
- (2026-01-31): Add internal framebuffer size callback and an optional pointer
                to an additional framebuffer size callback
- (2026-01-30): Package engine-specific boilerplate into engine init functions
- (2026-01-30): Optimize text rendering by removing geometry shader and going
                with instanced rendering
- (2026-01-30): Add "catch-up" behavior to function `fsl_on_time_interval()`
- (2026-01-30): Update buildtool version `v1.7.0-beta` -> `v1.8.1-beta`
- (2026-01-30): Add `fsl_mkdir()`, `fsl_chdir()`, `fsl_stat()` and
                `fsl_chmod()` for platform abstraction
- (2026-01-30): Move functions `fsl_make_dir()` and `fsl_change_dir()`
                implementations to file `dir.c`
- (2026-01-30): Treat symlinks as files in function `fsl_is_file_exists()`
- (2026-01-30): Use proper error-handling for function `readlink()` in
                function `fsl_get_path_bin_root()`
- (2026-01-30): Terminate string buffer in function `fsl_get_path_bin_root()`
- (2026-01-30): Preserve symlinks when using `copy_file()` and `copy_dir()`
- (2026-01-30): Fix function `fsl_get_file_type()` doing funky bitwise
- (2026-01-30): Add enum `fsl_file_type_index()` for file type checking
                gymnastics
- (2026-01-30): Add error code `FSL_ERR_READ_LINK_FAIL`
- (2026-01-29): Change `str_libs` `"-Llib/"PLATFORM`:
    - For engine: `"-Llib/"PLATFORM`
    - For software that uses the engine: `"-Lfossil/lib/"PLATFORM`
- (2026-01-29): Change `CHANGELOG.md` order of history from oldest top to
                newest top
- (2026-01-29): Change `CHANGELOG.md` format to include date in changes
- (2026-01-29): Change date format in text files `(YYYY-MMM-DD)` ->
                `(YYYY-MM-DD)`

## [0.4.0-beta] - 2026-Jan-29

#### changes
- `copy_file()` bug fix and new features:
    - Replace clunky usage of `strrchr()` with `fsl_get_base_name()`
    - Copy file permissions
    - Copy file access and modification times
- `copy_dir()` bug fix and new features:
    - Fix parameter `contents_only` not working
    - Copy directory permissions
    - Copy directory access and modification times
- Add error code `FSL_ERR_FILE_STAT_FAIL`
- Add guards around copying `tv_nsec` in `fsl_copy_dir()` and `fsl_copy_file()`
- Fix function `fsl_on_time_interval()` triggering once on first call
- Change C standard to C89
- Modify 'stb' headers to comply with the C89 standard:
    - Make all // comments /* */ block comments
- Change directory structure of tests
- Change build source of building tests
- Update buildtool version `v1.6.2` -> `v1.7.0-beta`

## [0.3.4-beta] - 2026-Jan-28

#### changes
- Move engine from game repo "heaven-hell_continuum" into its own repo
- First version of engine as separate from the game
- Move engine build tool into its own repo and re-introduce as dependency
- Upgrade license from "MIT" license to "Apache 2.0" license
- Change functios:
    - `fsl_get_string()` -> `fsl_get_engine_string()`
    - `fsl_init()` -> `fsl_engine_init()`
    - `fsl_running()` -> `fsl_engine_running()`
    - `fsl_close()` -> `fsl_engine_close()`
- Re-write `README.md` and `TASKS.md`
- Add function `fsl_request_engine_close()` to terminate application
- Add function `fsl_on_time_interval()` to execute code on specific time
  intervals
- Add function `fsl_limit_framerate()` to limit framerate
- Change function `fsl_get_timer()` -> `fsl_is_in_time_window()`
- Change function `fsl_link_libs()` -> `fsl_engine_link_libs()`
- Add function `fsl_engine_set_runtime_path()` to link engine's dependencies
  with the including software for run time

## [0.3.3-beta] - 2026-Jan-24

#### changes
- Make logger easier to use via flags
- Add logger's own little 'check if dir' and 'write file' functions to
  write to its log destinations on disk without modifying global error variable
- Add guards around definitions `TRUE` and `FALSE`

## [0.3.2-beta] - 2026-Jan-24

#### changes
- Add page size alignment for `sys/mman.h` functions:
- Add better memory alignment for memory arena pushes but also tight-packing for
  small pushes:
    I made it so that multiple pushes can use the same memory page as long as
    they're small enough to fit, otherwise the overlapping block will be pushed
    to the next page
- Change macros:
    - `USEC2NSEC` -> `SEC2MSEC`
    - `NSEC2USEC` -> `MSEC2SEC`
- Add ifder wrappers for game release build macro (to use in build tool)
- Improve documentation drastically and organize things
- separate parameter `pos` in function `text_push()` into `pos_x` and `pos_y`
- Put '#include h/common.h' before all includes
- Move build tool out of the engine
- Add defensive check in function `_mem_alloc_buf()`
- Change some logs to the proper log level
- Make logging for debug and release builds toggled at compile time
- Add better 'release' and 'debug' build separation for the engine in the
    build source
- Add function `fsl_get_string()` to get engine-related strings (e.g. title, version)
- Fix very sneaky and annoying segfault:
    - I wrongfully assumed since "if (!p)" protected against `NULL` pointers,
      then it must protect against un-allocated memory... and then I ate dirt
- Advance logger, now logs to console, to screen, to file, and takes flags for
  custom options
- Add function `fsl_shader_free()` to unload individual shaders

## [0.3.1-beta] - 2026-Jan-19

#### changes
- Optimize text rendering loop
- Add arena allocators
- Add function `_mem_remap()` for linux
- Add memory alignment functions:
    `_mem_request_page_size()` (internal use)
    `mem_request_page_size()` (internal use)
    `round_up_u64()`
- Add memory arena allocation functions:
    `_mem_map_arena()`
    `_mem_push_arena()`
    `_mem_unmap_arena()`
- Fix header documentation in `engine/h/memory.h`

## [0.2.0-beta] - 2026-Jan-19

#### changes
- Add engine API exposure definitions in 'h/common.h' for FSLAPI
- Add function 'dir.c/get_base_name()'
- Change 'h/platform.h' -> 'h/process.h'
- Add helpful build commands:
    self: Build build tool
    all: Build build tool and engine
    noproject: don't execute the build function passed to `engine_build()`

# previous history, from repo: [heaven-hell_continuum](https:/github.com/awertnex/heaven-hell_continuum)

## Heaven-Hell Continuum - v0.4.0-dev

#### changes
- fixed engine build tool not copying required libraries to deployment directory
- improved logging of commands:
    - chunk boundary toggling commands
    - chunk queue visualizer toggling commands
    - bounding box toggling commands
    - flashlight toggling commands
- added function 'engine/dir.c/get_base_name()'
- fixed misaligned GUI logger strings
- added engine API exposure definitions in 'engine/h/common.h'
- changed 'engine/h/platform.h' -> 'engine/h/process.h'
- added helpful build commands:
    - self: build build tool
    - all: build build tool, engine and game
    - noproject: don't execute the build function passed to 'engine_build()'
- added memory manamgement stuff:
    - arena allocators:
        - function '_mem_map_arena()'
        - cool function '_mem_push_arena()', grows dynamically and auto-relocates all resident pointers with it
        - function '_mem_unmap_arena()'
        - functions '_mem_request_page_size()' and 'mem_request_page_size()' (internal use)
    - function '_mem_remap()'
- added page size alignment for 'sys/mman.h' functions
- added better memory alignment for memory arena pushes but also tight-packing for small pushes:
    - I made it so that multiple pushes can use the same memory page as long as they're small enough to fit within it,
      otherwise the overlapping block will be pushed to the next page
- removed build tool into its own repository and re-introduced as a dependency
- advanced logger, now logs to console, to screen, to file, and takes flags for custom options
- fixed very sneaky and annoying segfault:
    - I wrongfully assumed since "if (!p)" protected against NULL pointers it protected against un-allocated memory... and then I ate dirt
- added function 'fsl_shader_free()' to unload individual shaders
- added mouse wheel scrolling in GUI logger (press 'Tab' for 'super debug' to scroll)

#### bugs and flaws
- segfault when allocating smaller than 256 bytes for 'size' in function 'mem_alloc_buf()'

## Heaven-Hell Continuum - v0.4.0-beta (2026-Jan-18)

#### changes
- added player air control while not flying
- made movement kinematic (physically-based):
    - acceleration_rate
    - input: vector that takes raw keyboard input * acceleration_rate
    - acceleration: vector that takes 'Player.input'
    - velocity: vector that accumulates 'Player.acceleration'
    - 'Player.pos' accumulates 'Player.velocity'
    - Player.drag: air drag
- added working collision even at high speeds (see 'bugs and fixes')
- fixed double click infinite loop when a release state is recorded between
  a key press and a key hold (when pressing and releasing too quick)
- added nice color variation to chunk gizmo (Alt + G)
- added caves, a sand biome, and better terrain in general
- added multi-block placement (numbers 1..0, or scroll wheel to select)
- added more blocks
- fixed texture colors (semi-transparency used to be fully opaque)
- added camera mode 'stalker':
    - camera anchors itself to a random block within a certain distance from the
      player and stalks the player, changes anchor if distance increases,
      the distance limit is either the closer between max render distance or the
      hard-coded max anchor distance
    - mouse movement and keyboard controls still control the player,
      not the camera
- added screenshot support
- added logger buffer, now it draws logs on screen
- added logger saving to files on disk (see 'bugs and flaws')
- added command logging (prints only the text to logger buffer, unless error, then prints tag and error code)
- added player death and some death messages
- optimized text rendering
- added coloring per string for text rendering
- added ui drawing module for engine (see 'bugs and flaws')

#### bugs and flaws
- extremely high speeds (e.g. 3000 m/s) break collision detection
- high speeds now segfault
- if logger can't find log directory, it saves logs to engine log directory, if not found, it saves to current working directory (it should not save at all if so)
- 'draw_ui_9_slice()' function doesn't work yet

## Heaven-Hell Continuum - v0.3.0-beta (2025-Dec-10)

#### changes
- nudging the major version up by 1 is an understatement, this is almost
  an entirely different game from the previous version
- changed directory structure completely
- removed instance directories, now the main directory is the only instance
- added baking for lookup tables for faster runtime fetching
- fixed many chunk priority queue bugs
- added bounding boxes for 'player chunk' and 'player collision-check
  bounding-box'
- added more detail to terrain generation
- made post-processing juicier
- added cool textures
- revived old code completely and removed all scrap code
- fixed chunk queue offset miscalculation
- fixed windows support (2025-Dec-10: actually broke it later)
- fixed z-fighting between overlapped quads and lines
- added basic AABB collision
- added proper skybox and stars
- fixed memory leak from forgetting to zero chunk VAOs and VBOs after deleting
- fixed 'chunk_tab' shifting overhead from resetting all chunks when player
  chunk delta is too large, by skipping zeroing chunks when popping and only
  zeroing chunks when pushing to 'chunk_buf'
- added OpenGL extension: GL_ARB_bindless_texture
- added texturing per block face
- added more textures and assets
- added inventory slots and block selection
- optimized chunking in general quite hard
- improved readability and documentation
- fixed wrong indexing caused by my terrible idea to shift chunks only one axis
  per frame, instead prioritized shifting all required axes before allowing
  anything else to interact with chunks
- added zooming
- added smooth movement
- improved physics a lot
- added player overflow logic:
    - if player crosses 1 chunk boundary beyond world edge, they're teleported
      to 1 chunk boundary before opposite world edge
    - if player enters region of certain distance of chunks near world edge,
      their overflow flag for that axis is triggered, for future, very cool
      logic
- un-spaghettified a lot of code, notably:
    - function 'logic.c/player_state_update()', when handling player movement
      flags, now instead of checking 'if player is flying' with every other
      if-statement that needs it, everything is under one 'if player is
      flying' statement
    - in 'chunking.c', combined functions 'chunk_tab_shift()',
      'chunking_update()' and chain of 'chunk_queue_update()' calls into one
      function 'chunking_update()' (actually makes readability more difficult
      but since it's internal it's better to just call that one function in
      'main.c' and let it handle things related to chunking
- made build tool build engine separately into a dynamic shared library
- simplified build tool by removing some unnecessary commands

## Heaven-Hell Continuum - v0.2.3-beta (2025-Oct-16)

#### changes
- added image loading with stb_image.h
- added UI parsing shaders
- fixed patchy chunk generation
- fixed player place block and break block
- switched from malloc to mmap for faster and more efficient memory management
- switched tables from stack to heap (beyond a certain render distance,
  nothing allocated, and just froze there)
- baked chunk order indices to a table on disk to avoid runtime re-calculation

## Heaven-Hell Continuum - v0.2.2-beta (2025-Oct-12)

#### changes
- optimized chunk rendering:
    - added queues for processing chunks at a reasonable rate per frame
    - changed block data from 'u64' -> 'u32' to save memory, and sacrifice
      some performance by calculating position data at meshing time
    - removed render flags from invisible inside chunks
    - meshed each chunk and loaded only the blocks with faces into an array
      to send to the gpu
    - added 'vbo_len' member to struct 'Chunk' to determine draw-call length
      (major performance gain)
    - changed some loop iteration to linear pointer iteration
- added silly fog
- better chunk rendering:
    - added buffer that sorts chunks based on distance from player:
        - helped push dirty chunks to meshing queue based on distance
        - leveraged buffer advantage for depth sorting as well
        - leveraged buffer for breaking the draw loop short
- better chunk generation performance:
    - added chunk queue buffer to process dirty chunks:
        - added 'rate_chunk' to limit number of chunks processed per frame
        - added 'rate_block' to limit number of blocks processed per chunk

## Heaven-Hell Continuum - v0.2.0-beta (2025-Oct-05)

#### changes
- added skybox colors for day/night cycle
- fixed menu buttons not disappearing after leaving menu (forgot to clear background)
- added windows support for building launcher and tests
- removed 'draw_text_centered()', added arguments 'alignX' and 'alignY' to 'draw_text()'
- added text alignment to left, center, right, top, center and bottom
- added window resize poll events
- fixed bug centering cursor to center of screen instead of center of viewport
- added texture alignment to left, center, right, top, center and bottom
- added functions kill_player() and respawn_player()
- changed chunk drawing into entire chunkBuf drawing
- added block texturing
- fixed player movement
- fixed player bounding box slidy
- fixed window close bugs
- fixed menu input events
- added <shift> + <F3> combination for special debug (e.g. draw bounding boxes)
- fixed bug mouse movement not registering with intended precision
- added secure malloc, free and zero memory
- added secure loading and unloading chunks
- added more definitions for world size and chunk size for more precision
- added get/set block data macros
- added player-position-relative chunk-loading
- added render-distance-based chunk loading
- added block_parse_limit optimization to limit block parsing to last non-air block in chunk block array
- added chunk_tab shifting to correct player targeting
- added world directory structure creation
- added basic terrain generation
- changed chunking system from 2d to 3d chunks (took me like 20 minutes)
    - removed block_parse_limit optimization, because 3d chunks
- added basic 3d renderer in opengl
    - added skybox colors for day/night cycle in renderer
- simplified build tool
- localized dependencies' headers and shared libraries
- changed project name "minecraft.c" -> "heaven-hell_continuum"
- added self-rebuild logic for build tool
- made dynamically-linked libraries local, still dynamic
- removed raylib
- improved engine directory handling (src/engine/dir.c)
- improved memory safety (src/engine/memory.c)
- improved platform abstraction:
    - (src/engine/platform_<platform>.c)
    - (src/engine/h/platform.h)
    - (src/platform_<platform>.c)
    - (src/h/platform.h)
- broke windows support, will fix in next version
- made asset-fetching independent from user's current working directory:
    - fetch '/proc/self/exe' on linux (the executed process' current directory)
- improved logging:
    - added log colors
    - added LOGTRACE for extremely verbose logging
- added font loading and font atlas baking
- added image reading/writing (stb_image_write.h)
- optimized and expanded input handling
- fixed gravity's framerate-dependence
- added easy motion
- added text newline wrapping
- added text alignment support for all 6 modes
- added anti-aliasing
- recovered chunk drawing and chunk generation
- added chunk gizmo
- added debug info for opengl version and other general info

#### bugs
- chunk rendering draws chunk boundary faces for the furthest chunks at chunk-shift direction
- chunk gizmo size is screen size dependent
- gizmo size is screen size dependent
- geometry shaders' precision errors show up sometimes in DEBUG_MORE mode (semi-transparent blocks)
- setting render distance to 0 segfaults (ofc, but I'm not gonna patch that)

## Heaven-Hell Continuum - v0.1.4-alpha (2025-Apr-08)

#### changes
- added windows support for build tool
- created minecraft.c logo 'resources/logo/'
- added platform layer C files 'linux_minecraft.c' and 'windows_minecraft.c'
- compiled and ran on windows successfully
- added game ticking
- added day/night cycle
- added compiled release_build for windows

## Heaven-Hell Continuum - v0.1.3 (2025-Apr-03)

#### changes
- fixed segfault while placing or breaking blocks in non-allocated chunk area
- switched to C99 standard
- changed original resources to avoid copyright
- made build system more difficult to read but easier to use (not tested on windows)

## Heaven-Hell Continuum - v0.1.2 (2025-Apr-01)

#### changes
- can break and place blocks
- added menu navigation
- fixed breaking and placing blocks in other chunks than 'xy: 0, 0'
- fixed segfault while wandering into unloaded chunks (I returned 0 while I was supposed to return NULL...)
- fixed chunk states shifting by one block into a specific direction with each chunk in the positive direction and shift into the opposite direction with each chunk in the negative direction
    now I know why, I was doing 'at player target xyz', apparently I forgot to do 'at player target xyz % CHUNK_SIZE'.
    I abandoned this project for over 3 months because I couldn't figure out... somehow.
    so the chunk states weren't shifting by one block, they were shifting by a familiar value, if I printed the index number I was targeting I would have gotten somewhere maybe, but doesn't matter, I fixed it
- created instance directory structure
- created info/ directory to populate assets and array info
- wrote a proper logger
- instance directory structure creation successful
- added game launcher
- changed build system from Bash to C
- made 'defines.h' a local file

## Heaven-Hell Continuum - v0.1.1 (2025-Mar-27)

#### changes
- added many button names for menus and containers enum
- added all menu names enum
- added all container names enum
- implemented more menus (just 1 more, now I have title screen and game menu working well, next I'll do Options)
- got title screen working fine
- organized game flow a little better
- clicking 'Singleplayer' loads the world
- clicking 'Save and Quit to Title' goes back to title screen, but doesn't save, just keeps the game state saved for the session
- fixed fullscreen (it's actually borderless windowed mode)
- made the codebase a lot more readable
- added delta time

## Heaven-Hell Continuum - v0.1.0 (2025-Mar-24)

**first version, as I have started this project long before I version-controlled it with git**

#### features
- basic gui functionality
- centering text vertically and horizontally
- basic controls:
    - player movement: sprinting, crouching and jumping
    - build, break, look around
    - 5 camera modes:
        - 1st person
        - 3rd person: back
        - 3rd person: front
        - cinematic (anchors to random blocks and targets player)
        - spectator (like the original, but without dragging the player character along)
    - open inventory gui
    - switch active inventory slot
    - show/hide hud
    - show/hide debug info (F3)
- pause screen, back to game and quit game
- minecraft instance directory creation or opening if exists (instance name = argv 1)
- basic chunking, rigid, buggy, but there.
- basic debugger interface, doesn't do anything, just pops up and shows bounding boxes
- my favorite: segfaulting while wandering into unloaded chunks
- my 2nd favorite: chunk states shift by one block into a specific direction with each chunk in the positive direction and shift into the opposite direction with each chunk in the negative direction, don't know why, I've never encountered such goofy behavior and I'm stuck here
