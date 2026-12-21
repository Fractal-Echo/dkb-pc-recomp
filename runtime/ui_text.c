// Catalog of the text the host shows the player (ui_text.h). One array per catalog language, indexed by UiTextId: a new
// string gets an id in ui_text.h and an entry in every language that has one (a missing entry falls back to English).
// The menu has every language the game ships (Brazilian Portuguese as its own "pt-BR" row); the game-language row "pt"
// holds only the software keyboard's text.
#include <stdatomic.h>
#include <string.h>

#include "cfg.h"
#include "ov.h"
#include "platform/platform.h"
#include "ui_text.h"

typedef struct { const char *lang; const char *const *text; } Row;

// The language names are the same in every row.
#define LANG_NAMES \
    [UI_MENU_LANGNAME_EN] = "English", [UI_MENU_LANGNAME_JA] = "日本語", [UI_MENU_LANGNAME_FR] = "Français", \
    [UI_MENU_LANGNAME_DE] = "Deutsch", [UI_MENU_LANGNAME_IT] = "Italiano", [UI_MENU_LANGNAME_ES] = "Español", \
    [UI_MENU_LANGNAME_NL] = "Nederlands", [UI_MENU_LANGNAME_RU] = "Русский", \
    [UI_MENU_LANGNAME_ZH_HANS] = "简体中文", [UI_MENU_LANGNAME_ZH_HANT] = "繁體中文", [UI_MENU_LANGNAME_KO] = "한국어", \
    [UI_MENU_LANGNAME_PT_BR] = "Português (Brasil)", [UI_MENU_LANGNAME_PL] = "Polski", \
    [UI_MENU_LANGNAME_EN_GB] = "English (UK)", [UI_MENU_LANGNAME_FR_CA] = "Français (Canada)", \
    [UI_MENU_LANGNAME_ES_419] = "Español (Latinoamérica)", [UI_MENU_LANGNAME_TH] = "ไทย"

// SWKBD: TITLE, PROMPT, DEFAULT_NAME (at most 9 UTF-16 units, no '@' '%' '\'), OK, CANCEL, PAD_HINT.
#define SWKBD(title, prompt, name, ok, cancel, hint) \
    [UI_SWKBD_TITLE] = title, [UI_SWKBD_PROMPT] = prompt, [UI_SWKBD_DEFAULT_NAME] = name, [UI_SWKBD_OK] = ok, \
    [UI_SWKBD_CANCEL] = cancel, [UI_SWKBD_PAD_HINT] = hint, LANG_NAMES

static const char *const text_en[UI_TEXT_COUNT] = {
    [UI_MENU_SPLASH_STARTING] = "STARTING UP", [UI_MENU_SPLASH_SHADERS] = "PREPARING SHADERS",
    [UI_MENU_SPLASH_PIPELINES] = "BUILDING PIPELINES", [UI_MENU_SPLASH_GAME] = "STARTING THE GAME",
    [UI_MENU_SPLASH_COUNT_SHADERS] = "%s of %s shaders", [UI_MENU_SPLASH_COUNT_PIPELINES] = "%s of %s pipelines",
    [UI_MENU_SPLASH_LEFT_SECONDS] = "about %d s left for this step",
    [UI_MENU_SPLASH_LEFT_MINUTES] = "about %d min left for this step",
    [UI_MENU_SPLASH_VERSION] = "v%s  \xc2\xb7  game %s",
    [UI_MENU_SPLASH_TIP_FULLSCREEN] = "F11 switches between a window and full screen.",
    [UI_MENU_SPLASH_TIP_SETTINGS] = "In the game, F1 or Esc opens the settings, and so does a gamepad's Home button.",
    [UI_MENU_SPLASH_TIP_OVERLAY] = "In the game, F10 shows the performance overlay.",
    [UI_MENU_SPLASH_TIP_GRAPHICS] = "The upscaler and HDR are on the Graphics tab of the settings.",
    [UI_MENU_SPLASH_TIP_FRAME_RATE] = "The frame rate limit and frame generation are on the Display tab of the settings.",
    [UI_MENU_SPLASH_TIP_REMAP] = "Buttons and keys can be remapped on the Controls tab of the settings.",
    [UI_MENU_SPLASH_TIP_KEPT] = "What is prepared now is kept, so the next starts are quicker.",
    [UI_MENU_SPLASH_TIP_TABS] = "In the settings, Q and E switch between the tabs.",
    [UI_MENU_PAD_DEVICE] = "Controller Device", [UI_MENU_PAD_DEVICE_AUTO_FMT] = "Auto: %s",
    [UI_MENU_PAD_DEVICE_DESC] = "Choose which controller to use. Changes take effect immediately.\n\n"
        "With Co-op off, newly connected controllers can take over Player 1. If the active controller disconnects, another available controller takes over.\n\n"
        "Manual choices apply immediately. Single-player and co-op save separate Player 1 assignments. "
        "Auto starts with an available controller.\n\n"
        "Keyboard and mouse remain available.",
    [UI_MENU_COOP] = "Co-op",
    [UI_MENU_COOP_DESC] = "On: a second connected controller can play as Player 2.\n\n"
        "Off: a newly connected controller can take over as Player 1. Reconnect a controller that is already connected, or select it under Controller Device.",
    [UI_MENU_PAD2_DEVICE] = "Player 2 Controller",
    [UI_MENU_PAD2_DEVICE_DESC] = "Auto uses an available controller. A manual assignment reserves that controller for Player 2 "
        "when another controller can play as Player 1. Player 1 has priority if both assignments name the same controller.",
    [UI_MENU_PAD2_NEEDS_COOP] = "Requires Co-op",
    [UI_MENU_PAD_SHORTCUTS] = "Controller shortcuts",
    [UI_MENU_PAD_SHORTCUTS_DESC] = "On: Plus + Minus or Guide/Home opens settings, L3 + R3 steps the performance overlay.\n\nOff: the controller has no shortcuts and every button goes to the game (useful on Steam Deck, whose own shortcuts use these buttons). Keyboard F1 still opens settings.",
    [UI_MENU_PAD_FULLSCREEN_HOLD] = "Fullscreen hold shortcut",
    [UI_MENU_PAD_FULLSCREEN_HOLD_DESC] = "Off: Plus + Minus opens or closes settings.\n\nOn: hold Plus + Minus for 0.5 seconds to toggle fullscreen instead.\n\nGuide/Home and keyboard F1 remain available in either mode.",
    [UI_MENU_SHORTCUT_SETTINGS_COMBO_DESC] = "Press both displayed Plus and Minus bindings together to open or close settings.\n\nThis shortcut follows the current button bindings.\n\nKeyboard equivalent: F1.",
    [UI_MENU_SHORTCUTS] = "Shortcuts",
    [UI_MENU_SHORTCUT_READONLY] = "Read-only shortcuts",
    [UI_MENU_SHORTCUT_SETTINGS] = "Open settings menu",
    [UI_MENU_SHORTCUT_SETTINGS_DESC] = "Press the Guide or Home button to open or close settings.\n\nKeyboard equivalent: F1.\n\nThe client or operating system must pass this button to the game.",
    [UI_MENU_SHORTCUT_FULLSCREEN] = "Toggle fullscreen",
    [UI_MENU_SHORTCUT_FULLSCREEN_DESC] = "Hold both displayed buttons together for 0.5 seconds to toggle fullscreen.\n\nRelease both before repeating.\n\nKeyboard equivalent: F11.",
    [UI_MENU_SHORTCUT_PERFORMANCE] = "Toggle performance data",
    [UI_MENU_SHORTCUT_PERFORMANCE_DESC] = "Press both stick-click bindings together to cycle performance data: Off, FPS, Full, then Breakdown.\n\nThis shortcut follows the current stick-click bindings.\n\nKeyboard equivalent: F10.",
    [UI_MENU_PAD_CONNECTED] = "Connected",
    [UI_MENU_PAD_WAITING] = "Connect a controller to resume",
    [UI_MENU_PAD_NONE] = "No controller connected",
    [UI_MENU_PAD_SAVED] = "Saved controller",
    SWKBD("Text entry", "Enter a name", "Horse", "OK", "Cancel", "Controller: A = OK, B = Cancel"),

    [UI_MENU_TITLE] = "Settings",
    [UI_MENU_TAB_DISPLAY] = "Display", [UI_MENU_TAB_GRAPHICS] = "Graphics",
    [UI_MENU_TAB_GAME] = "Game", [UI_MENU_TAB_SOUND] = "Sound",
    [UI_MENU_TAB_CONTROLS] = "Controls", [UI_MENU_TAB_MENU] = "Menu", [UI_MENU_TAB_ADVANCED] = "Advanced",
    [UI_MENU_TAB_AMIIBO] = "Amiibo",
    [UI_MENU_CONTINUE] = "Continue", [UI_MENU_QUIT] = "Quit game",
    [UI_MENU_ON] = "On", [UI_MENU_OFF] = "Off", [UI_MENU_AUTO] = "Automatic", [UI_MENU_IS_DEFAULT] = "Default",
    [UI_MENU_AFTER_RESTART] = "Restart required", [UI_MENU_SET_BY_ENV] = "Locked by environment variable",
    [UI_MENU_SAVE_FAILED] = "could not save settings",
    [UI_MENU_VERSION] = "DKB Recomp %s, game %s",
    [UI_MENU_SUPPORT] = "Support the project: ko-fi.com/lucasblippng",

    [UI_MENU_FULLSCREEN] = "Fullscreen", [UI_MENU_FULLSCREEN_DESC] = "Fills the screen with the game; F11 toggles it.",
    [UI_MENU_WINDOW_MODE] = "Window mode",
    [UI_MENU_WINDOW_MODE_DESC] = "F11 switches between Windowed and the last fullscreen mode you used.",
    [UI_MENU_WINDOW_MODE_WINDOWED] = "Windowed", [UI_MENU_WINDOW_MODE_BORDERLESS] = "Borderless",
    [UI_MENU_WINDOW_MODE_FULLSCREEN] = "Fullscreen",
    [UI_MENU_WINDOW_SIZE] = "Window size", [UI_MENU_WINDOW_SIZE_DESC] = "Sets the size of the desktop window in Windowed mode.",
    [UI_MENU_WINDOW_SIZE_CUSTOM] = "Custom",
    [UI_MENU_WINDOWED_ONLY] = "Only available in windowed mode",
    [UI_MENU_PRESENT] = "Frame sync", [UI_MENU_PRESENT_DESC] = "VSync waits for the display to refresh.\n"
                             "Mailbox shows the latest finished frame at each refresh when supported.\n"
                             "Immediate sends frames as soon as they are ready and can cause tearing.",
    [UI_MENU_PRESENT_MAILBOX] = "Mailbox", [UI_MENU_PRESENT_VSYNC] = "VSync", [UI_MENU_PRESENT_IMMEDIATE] = "Immediate",
    [UI_MENU_PRESENT_IN_USE] = "in use: %s",
    [UI_MENU_FRAME_GEN] = "Frame generation (experimental)",
    [UI_MENU_FRAME_GEN_DESC] = "Shows generated frames between each two of the game's frames for smoother motion, at the cost of some input delay. "
                               "Fast motion and camera cuts can show artifacts.\n\n"
                               "Off: only the game's own frames, no added delay. Automatic: a frame for each refresh of the display, "
                               "shown one game frame later. 2x to 8x: that many frames for each of the game's, and no more than the display can show.\n\n"
                               "It needs Frame sync set to Mailbox or Immediate. "
                               "Generated frames are left out after a hitch and when the game's next frame is already waiting.",
    [UI_MENU_FRAME_GEN_2X] = "2x", [UI_MENU_FRAME_GEN_3X] = "3x", [UI_MENU_FRAME_GEN_4X] = "4x", [UI_MENU_FRAME_GEN_5X] = "5x",
    [UI_MENU_FRAME_GEN_6X] = "6x", [UI_MENU_FRAME_GEN_7X] = "7x", [UI_MENU_FRAME_GEN_8X] = "8x",
    [UI_MENU_FRAME_GEN_VSYNC] = "inactive with VSync",
    [UI_MENU_FRAME_GEN_BY] = "Frame generation made by",
    [UI_MENU_FRAME_GEN_BY_DESC] = "Built-in makes the frames from the picture alone. AMD FSR 3.1 also uses the scene's depth and motion "
                                  "and an optical flow, which takes more GPU time. NVIDIA DLSS uses the same inputs with DLSS Frame Generation, "
                                  "on an RTX 40 or newer (NGX decides; Windows only). "
                                  "Both make the 2x frames only.\n\n"
                                  "Both need a temporal upscaler (DLSS, FSR 3.1 or FSR 4) with the 3D drawn below the output size; "
                                  "a frame they cannot make gets the built-in one.\n\n"
                                  "AMD FSR 4 (ML) makes them with AMD's machine-learning frame generation, from a pack you make "
                                  "from your own copy of AMD's library (docs/dkb-framegen.md). It needs the same upscaler, and "
                                  "a restart after it is first chosen.",
    [UI_MENU_FRAME_GEN_BUILTIN] = "Built-in", [UI_MENU_FRAME_GEN_FSR3] = "AMD FSR 3.1", [UI_MENU_FRAME_GEN_FSR4] = "AMD FSR 4 (ML)",
    [UI_MENU_FRAME_GEN_DLSS] = "NVIDIA DLSS",
    [UI_MENU_FRAME_GEN_BY_NEEDS] = "needs DLSS, FSR 3.1 or FSR 4 with the 3D below the output size",
    [UI_MENU_MIRROR_BUDGET] = "Mirror memory limit",
    [UI_MENU_MIRROR_BUDGET_DESC] = "A ceiling on the video memory the copies of game memory (GPU memory mode: Mirror) take together, so that they leave room for textures on a small card. "
                                   "Automatic allows a quarter of the card, at most 3 GiB, and an eighth on a card of 4.5 GiB or less. "
                                   "Memory refused a copy is read by the GPU from system memory instead. Try it when the game slows down after a while on a card with 8 GB or less.",
    [UI_MENU_MIRROR_BUDGET_NONE] = "No limit", [UI_MENU_FMT_MIB] = "%s MiB",
    [UI_MENU_LOD_BIAS] = "Texture detail with upscaling (experimental)",
    [UI_MENU_LOD_BIAS_AMD] = "AMD's rule",
    [UI_MENU_LOD_BIAS_DESC] = "With FSR 3.1, FSR 4 or DLSS and 3D scene resolution not Full, textures are chosen for the small picture and stay soft after upscaling.\n\n"
                              "Off: the game's own texture detail. Automatic: textures are chosen for the upscaled size, so surfaces and text on them are sharper; "
                              "fine patterns can shimmer more. AMD's rule: one step sharper than Automatic, as AMD's FSR documentation recommends; "
                              "fine patterns can shimmer even more. It has no effect with the game's own upscaler.\n\nApplies after a restart.",
    [UI_MENU_GPU] = "Graphics card", [UI_MENU_GPU_DESC] = "Choose which graphics card runs the game. Use Automatic unless you need to select a specific card.",
    [UI_MENU_GPU_AUTO] = "Automatic",
    [UI_MENU_PERF_OVERLAY] = "Performance overlay",
    [UI_MENU_PERF_OVERLAY_DESC] = "Shows FPS in the top right. Counter shows it as a large number with no background. Full also shows a frame time graph and hardware statistics. "
                                  "Breakdown splits each frame in the graph into its parts: the game's own work, the GPU frame prep, "
                                  "the waits by what was waited for, and the frame rate limit. Press F10 to cycle through the modes.",
    [UI_MENU_PERF_OFF] = "Off", [UI_MENU_PERF_FPS] = "FPS", [UI_MENU_PERF_FULL] = "Full", [UI_MENU_PERF_BREAKDOWN] = "Breakdown",
    [UI_MENU_PERF_COUNTER] = "Counter",
    // printf format of the overlay line in FPS mode: the frame rate
    [UI_PERF_LINE_FPS] = "%.0f fps",
    [UI_PERF_LINE_FPS_FG] = "%.0f fps (%.0f) FG",
    // the small label beside the number in Counter mode
    [UI_PERF_FPS_LABEL] = "FPS",
    [UI_MENU_RESOLUTION_GROUP] = "Resolution",
    [UI_MENU_DISPLAY_OUTPUT] = "Display output",
    [UI_MENU_RENDER_OPTIONS] = "Render Options",
    [UI_MENU_OUTPUT_RES] = "Render resolution",
    [UI_MENU_ULTRAWIDE] = "Ultrawide",
    [UI_MENU_ENABLE_ULTRAWIDE] = "Enable ultrawide",
    [UI_MENU_ULTRAWIDE_DESC] = "Widens the game view for 21:9 and 32:9 displays.",
    [UI_MENU_WIDE_RES] = "Render resolution",
    [UI_MENU_WIDE_RES_DESC] = "Sets the resolution of the game image before it is scaled to your display. "
                             "Higher resolutions can look sharper and use more GPU power and video memory.\n\n"
                             "Enable Ultrawide for 21:9 and 32:9 options.",
    [UI_MENU_HUD_POSITION] = "HUD position",
    [UI_MENU_HUD_POSITION_DESC] = "Place corner displays near the screen edges, or keep them inside a centered 16:9 "
                                 "area. Menus and aiming markers stay centered.",
    [UI_MENU_HUD_EDGES] = "Screen edges", [UI_MENU_HUD_CENTERED] = "Centered (16:9)",
    [UI_MENU_WIDE_DISABLED] = "Enable Ultrawide first",
    [UI_MENU_OUTPUT_RES_DESC] = "The size the game draws its picture and interface in. Above 1920 x 1080 the game needs "
                                "more video memory and GPU time. A wider size (21:9) widens the camera's view and moves "
                                "the HUD to the screen's corners; a taller one (16:10, Steam Deck) moves it to the top "
                                "and bottom edges.",
    [UI_MENU_RENDER_SCALE] = "3D render scale",
    [UI_MENU_RENDER_SCALE_DESC] = "Size of the 3D scene relative to the game resolution; the game's FSR scales it to "
                                  "that size. Above 100 % smooths jagged edges (supersampling) at a high GPU cost.",
    [UI_MENU_RENDER_SCALE_GAME] = "Game (83 %)",
    [UI_MENU_SCENE_RES] = "3D scene resolution",
    [UI_MENU_SCENE_RES_DESC] = "Auto lets the game scale its 3D scene by load, usually to two thirds of the render resolution "
                               "on each side, then upscale it. Full draws the 3D scene at the whole render resolution: a "
                               "sharper picture at a higher GPU cost, and the upscaler and DLSS are not used. Applies at the next start.",
    [UI_MENU_SCENE_RES_AUTO] = "Auto (game)", [UI_MENU_SCENE_RES_FULL] = "Full",
    [UI_MENU_UPSCALER] = "Upscaling method",
    [UI_MENU_UPSCALER_DESC] = "What scales the game's 3D scene up. Game's own keeps the game's upscaler. NVIDIA DLSS (Windows or Linux build, RTX GPU, "
                              "its model next to the game: nvngx_dlss.dll, or libnvidia-ngx-dlss.so.<version> on Linux), AMD FSR 3.1, AMD FSR 4 and Intel XeSS (libxess.dll next to dkb.exe) replace it; DLSS applies at the next start. "
                              "How the finished picture is then fitted to the window is the Window scaling filter's.",
    [UI_MENU_UPSCALER_GAME] = "Game's own", [UI_MENU_UPSCALER_DLSS] = "NVIDIA DLSS",
    [UI_MENU_UPSCALER_FSR3] = "AMD FSR 3.1", [UI_MENU_UPSCALER_FSR4] = "AMD FSR 4", [UI_MENU_UPSCALER_XESS] = "Intel XeSS",
    [UI_MENU_DLSS_NOT_IN_BUILD] = "DLSS requires the Windows or Linux build",
    [UI_MENU_PRESET] = "Performance preset",
    [UI_MENU_PRESET_DESC] = "Sets the render resolution, upscaler, texture compression and frame generation "
                            "for a class of PC. Recommended picks the level from your GPU memory, RAM and processor count. "
                            "Options you set by hand override the preset. Applies at the next start.",
    [UI_MENU_PRESET_CUSTOM] = "Custom", [UI_MENU_PRESET_RECOMMENDED] = "Recommended", [UI_MENU_PRESET_MINIMUM] = "1 Minimum",
    [UI_MENU_PRESET_LOW] = "2 Low", [UI_MENU_PRESET_MEDIUM] = "3 Medium", [UI_MENU_PRESET_HIGH] = "4 High",
    [UI_MENU_PRESET_ULTRA] = "5 Ultra",
    [UI_MENU_PRESET_DECK_ACTIVE] = "Handheld profile active",
    [UI_MENU_PRESET_DECK_DESC] = "The handheld profile (device_profile) supplies its own defaults. You can adjust individual settings. "
                                 "To use performance presets, set device_profile to desktop and restart.",
    [UI_MENU_DLSS_MODE] = "Upscaler quality mode",
    [UI_MENU_DLSS_MODE_DESC] = "How far the 3D scene is scaled up by DLSS, FSR 3.1 or FSR 4: DLAA draws it at the output size, "
                               "Ultra Performance at a third of it. Used while the 3D scene resolution is Auto. Applies at the next start.",
    [UI_MENU_DLSS_MODE_DLAA] = "DLAA (native)", [UI_MENU_DLSS_MODE_QUALITY] = "Quality",
    [UI_MENU_DLSS_MODE_BALANCED] = "Balanced", [UI_MENU_DLSS_MODE_PERFORMANCE] = "Performance",
    [UI_MENU_DLSS_MODE_ULTRA_PERF] = "Ultra Performance",
    [UI_MENU_DLSS_PRESET] = "DLSS model",
    [UI_MENU_DLSS_PRESET_DESC] = "Which DLSS model upscales. Automatic uses the transformer model K, and L in Ultra Performance. J and K are DLSS 4's transformer models, L and M DLSS 4.5's; M is sharper but costs about three times the GPU time of K. Applies at the next upscale.",
    [UI_MENU_DLSS_PRE_TONEMAP] = "Pre-tonemap DLSS",
    [UI_MENU_DLSS_PRE_TONEMAP_DESC] = "Upscales the raw 3D lighting before bloom, glow and color grading, then runs those effects cleanly at full screen resolution. "
                                      "Cuts down on shimmering highlights, sparkles and dark halos in both SDR and HDR, using slightly more GPU and VRAM.",
    [UI_MENU_DLSS_PRE_TONEMAP_DOF] = "Background blur (DoF)",
    [UI_MENU_DLSS_PRE_TONEMAP_DOF_DESC] = "When Pre-tonemap DLSS is on, picks when the game's everyday background blur runs. "
                                          "Before DLSS keeps the game's order with smoother foreground edges; After DLSS sharpens the 3D world first and blurs the background at full resolution.",
    [UI_MENU_DLSS_PRE_TONEMAP_DOF_PRE] = "Before DLSS",
    [UI_MENU_DLSS_PRE_TONEMAP_DOF_POST] = "After DLSS",
    [UI_MENU_FILTER] = "Window scaling filter",
    [UI_MENU_FILTER_DESC] = "How the finished picture is scaled to the window, with any Upscaling method. AMD FSR 1, the default, "
                            "enlarges with AMD's edge-adaptive upscaler where the window is larger than the picture, as before. "
                            "Linear is the plainest and softest; Catmull-Rom and Lanczos keep edges sharper, Lanczos the most. "
                            "These three also sharpen with Sharpness at any window size and scale the game's own HDR picture. "
                            "A window smaller than the picture is filtered over the pixels each window pixel covers.",
    [UI_MENU_FILTER_LINEAR] = "Linear", [UI_MENU_FILTER_CATMULL_ROM] = "Catmull-Rom", [UI_MENU_FILTER_LANCZOS] = "Lanczos",
    [UI_MENU_FILTER_FSR1] = "AMD FSR 1",
    [UI_MENU_FILTER_SHARPNESS_ONLY] = "window = output: only matters for Sharpness",
    [UI_MENU_ASPECT] = "Display scaling",
    [UI_MENU_ASPECT_DESC] = "Default keeps the game's shape and adds black bars if needed.\n"
                            "Stretch to fill uses the whole window or screen. The image stretches only if the shapes differ.",
    [UI_MENU_ASPECT_FIT] = "Default", [UI_MENU_ASPECT_STRETCH] = "Stretch to fill",
    [UI_MENU_FOV] = "Field of view",
    [UI_MENU_FOV_DESC] = "Adjusts the camera's view as a percentage of the original angle. 100% uses the game's default view.",
    [UI_MENU_SHARPNESS] = "Sharpness",
    [UI_MENU_SHARPNESS_DESC] = "Sharpens the finished picture as it is scaled to the window: with AMD FSR 1 where it enlarges, and "
                               "with Linear, Catmull-Rom or Lanczos at any window size, the output's size included. 0 turns it off. "
                               "Too much shows halos around edges.",
    [UI_MENU_SHARPNESS_NO_EFFECT] = "no effect with this scaling filter here: choose another",
    [UI_MENU_NO_UPSCALING] = "Requires a smaller game image",
    [UI_MENU_SMAA] = "Anti-aliasing",
    [UI_MENU_SMAA_DESC] = "Smooths jagged edges in the game image and HUD. Higher settings use more GPU time; FXAA is the cheapest and softest.",
    [UI_MENU_SMAA_LOW] = "Low", [UI_MENU_SMAA_MEDIUM] = "Medium", [UI_MENU_SMAA_HIGH] = "High", [UI_MENU_SMAA_FXAA] = "FXAA (fastest)",
    [UI_MENU_AO] = "Ambient occlusion",
    [UI_MENU_AO_DESC] = "Soft contact shadows in corners, under objects and in grooves, from the scene depth. Medium works at half resolution; High costs more GPU time.",
    [UI_MENU_DRAW_DISTANCE] = "Decoration distance",
    [UI_MENU_DRAW_DISTANCE_DESC] = "How far grass, weeds, flowers and small rocks are drawn. Lower is lighter on the CPU and GPU (at half the distance, about 40 percent fewer draws), with decoration appearing nearer; higher shows it farther.\n\nApplies after a restart.",
    [UI_MENU_SHADOW_HIGH] = "High-resolution shadows",
    [UI_MENU_SHADOW_HIGH_DESC] = "Draws the sun's shadows into a shadow map twice as wide and tall (four times the detail): sharper shadow edges and less shimmering, for a little GPU time and about 50 MB more video memory.\n\nApplies after a restart.",
    [UI_MENU_SHADOW_FAR] = "Far shadows",
    [UI_MENU_SHADOW_FAR_DESC] = "Doubles the distance the sun's shadow map covers, from 350 to 700 metres. The same shadow map then covers twice the distance, so shadows past 40 metres get softer: pair it with high-resolution shadows.\n\nApplies after a restart.",
    [UI_MENU_HUD_MINIMAL] = "Minimal HUD",
    [UI_MENU_HUD_MINIMAL_DESC] = "Hides the counters (gold, chips, items, return balloons and life bottles) and keeps the hearts, the objective and the prompts, for less on screen and less risk of burn-in on OLED and plasma screens.\n\nApplies after a restart.",
    [UI_MENU_HUD_COUNTERS] = "HUD counters",
    [UI_MENU_HUD_COUNTERS_DESC] = "Dynamic fades the counters (gold, chips, items, return balloons, life and adrenaline bottles, cannon barrels) out and brings each back for 4 seconds when its number changes. Hidden keeps them off.\n\nApplies at once.",
    [UI_MENU_HUD_OBJECTIVE] = "HUD objective",
    [UI_MENU_HUD_OBJECTIVE_DESC] = "Dynamic fades the objective line out and brings it back for 8 seconds when its text changes. Hidden keeps it off.\n\nApplies at once.",
    [UI_MENU_HUD_HEARTS] = "HUD hearts",
    [UI_MENU_HUD_HEARTS_DESC] = "Dynamic fades the hearts out and brings them back for 4 seconds after damage, and for as long as health is low. Hidden keeps them off.\n\nApplies at once.",
    [UI_MENU_HUD_SHOWN] = "Shown",
    [UI_MENU_HUD_DYNAMIC] = "Dynamic",
    [UI_MENU_HUD_HIDDEN] = "Hidden",
    [UI_MENU_CRT] = "CRT filter",
    [UI_MENU_CRT_DESC] = "Gives the finished picture, the game's HUD included, the look of a CRT screen. This menu and the overlay stay clean. "
                         "Changes at once.\n\n"
                         "Off: no extra passes and no extra memory. Lottes aperture grille: Timothy Lottes' crt-lottes, a flat aperture grille "
                         "(a PVM-like look, not a calibrated model). Lottes consumer TV: the same shader, curved, with a shadow mask and beam "
                         "bloom. Hyllian Fast: Hyllian's crt-hyllian-fast, scanlines and a magenta and green mask. zfast CRT: Greg Hogan's "
                         "zfast, softer scanlines and a monochrome aperture mask.\n\n"
                         "These are SDR filters: with the game's own HDR they are bypassed, and the choice is kept.",
    [UI_MENU_CRT_LOTTES_GRILLE] = "Lottes aperture grille", [UI_MENU_CRT_LOTTES_TV] = "Lottes consumer TV",
    [UI_MENU_CRT_HYLLIAN] = "Hyllian Fast", [UI_MENU_CRT_ZFAST] = "zfast CRT",
    [UI_MENU_CRT_NATIVE_HDR] = "bypassed with the game's own HDR",
    [UI_MENU_CRT_LINES] = "CRT lines",
    [UI_MENU_CRT_LINES_DESC] = "The lines of the virtual CRT screen the picture is drawn on, not the render resolution. At most half "
                               "the window's height; the width follows the picture's shape. A window height that is not a whole "
                               "multiple of the lines can show moire.",
    [UI_MENU_CRT_LINES_240] = "240", [UI_MENU_CRT_LINES_480] = "480", [UI_MENU_CRT_LINES_720] = "720",
    [UI_MENU_COLOR] = "Color",
    [UI_MENU_COLOR_PRESET] = "Color profile",
    [UI_MENU_COLOR_PRESET_DESC] = "Game default uses the original colors.\nVivid (OLED) boosts contrast and color.\n"
                                  "Clarity makes the image a little brighter and more vivid.\n\n"
                                  "Adjusting any slider switches the profile to Custom.",
    [UI_MENU_COLOR_DEFAULT] = "Game default", [UI_MENU_COLOR_VIVID] = "Vivid (OLED)", [UI_MENU_COLOR_CLARITY] = "Clarity",
    [UI_MENU_COLOR_CUSTOM] = "Custom",
    [UI_MENU_COLOR_BRIGHTNESS] = "Brightness", [UI_MENU_COLOR_BRIGHTNESS_DESC] = "Makes the image brighter or darker. The default is 0%.",
    [UI_MENU_COLOR_CONTRAST] = "Contrast",
    [UI_MENU_COLOR_CONTRAST_DESC] = "Higher values make dark areas darker and bright areas brighter. The default is 100%.",
    [UI_MENU_COLOR_SATURATION] = "Saturation",
    [UI_MENU_COLOR_SATURATION_DESC] = "Higher values make colors more vivid. The default is 100%.",
    [UI_MENU_COLOR_GAMMA] = "Gamma",
    [UI_MENU_COLOR_GAMMA_DESC] = "Below 1.00 brightens shadows and midtones. Above 1.00 darkens them.",
    [UI_MENU_HDR_GROUP] = "HDR (experimental)",
    [UI_MENU_HDR] = "HDR output",
    [UI_MENU_HDR_DESC] = "Brightens highlights in the game's SDR image on an HDR display.\n\n"
                         "Enable HDR in your system display settings first.",
    [UI_MENU_HDR_NATIVE] = "Game's own HDR",
    [UI_MENU_HDR_NATIVE_DESC] = "Uses the game’s own HDR on update 3.2.0. Highlights follow Peak brightness up to 1400 nits. "
                                "This mode disables FSR 1, SMAA, and color adjustments.",
    [UI_MENU_HDR_PEAK] = "Peak brightness",
    [UI_MENU_HDR_PEAK_DESC] = "Set the brightest highlights to match your display's peak brightness in nits.",
    [UI_MENU_HDR_GAME] = "Game brightness",
    [UI_MENU_HDR_GAME_DESC] = "Sets the brightness of ordinary whites in the game and HUD. Raise it if the picture looks too dim.",
    [UI_MENU_HDR_UI] = "Settings menu brightness",
    [UI_MENU_HDR_UI_DESC] = "Sets the brightness of whites in this settings menu. The game HUD follows Game brightness.",

    [UI_MENU_FRAME_RATE_GROUP] = "Frame rate",
    [UI_MENU_FPS_LIMIT] = "Frame rate limit",
    [UI_MENU_DKB_FPS_LIMIT_DESC] = "Caps the game’s frame rate. Monitor refresh uses the current refresh rate of your display.",
    [UI_MENU_FPS_LIMIT_DESC] = "The most frames per second the game draws. Above 60 is experimental and needs Game speed "
                               "follows the clock. Unlimited is experimental.",
    [UI_MENU_FPS_30] = "30 FPS", [UI_MENU_FPS_40] = "40 FPS", [UI_MENU_FPS_45] = "45 FPS",
    [UI_MENU_FPS_60] = "60 FPS", [UI_MENU_FPS_90] = "90 FPS", [UI_MENU_FPS_120] = "120 FPS", [UI_MENU_FPS_144] = "144 FPS",
    // the monitor's refresh rate; printf format with the rate in Hz when it is known
    [UI_MENU_FPS_DISPLAY] = "Monitor refresh", [UI_MENU_FPS_DISPLAY_HZ] = "Monitor refresh (%.0f Hz)",
    // the monitor's rate divided evenly (frame_rate.c match_hz); printf format with that frame rate when it is known
    [UI_MENU_FPS_MATCH] = "Match monitor", [UI_MENU_FPS_MATCH_HZ] = "Match monitor (%.0f FPS)",
    [UI_MENU_FPS_UNLIMITED] = "Unlimited",
    [UI_MENU_FPS_NEEDS_REALTIME] = "Enable \"Allow higher frame rates\" and restart",
    [UI_MENU_REALTIME] = "Game speed follows the clock",
    [UI_MENU_REALTIME_DESC] = "Steps the game by real time, so a slow frame does not slow the game down.",
    [UI_MENU_DKB_REALTIME] = "Allow higher frame rates",
    [UI_MENU_DKB_REALTIME_DESC] = "Unlocks the Frame rate limit setting, including rates above 60 FPS. "
                                "Game timing adapts as FPS changes. This mode is experimental.",
    [UI_MENU_ANTILAG] = "AMD Anti-Lag 2 (experimental)",
    [UI_MENU_ANTILAG_DESC] = "AMD GPUs: each frame starts as late as it can, for less input delay. Shown only where the "
                             "driver supports it.",
    [UI_MENU_REFLEX] = "NVIDIA Reflex",
    [UI_MENU_REFLEX_DESC] = "NVIDIA GPUs: each frame starts as late as it can, for less input delay. Not used with frame "
                            "generation. Shown only where the driver supports it.",
    [UI_MENU_REFLEX_ON] = "On", [UI_MENU_REFLEX_BOOST] = "On + Boost",
    [UI_MENU_REFLEX2] = "NVIDIA Reflex 2 (Frame Warp)",
    [UI_MENU_REFLEX2_DESC] = "NVIDIA GPUs (nvngx_latewarp.dll): warps each frame right before display with the newest "
                             "mouse turn. Mutually exclusive with Reflex 1; not used with frame generation.",
    [UI_MENU_CLOTH_REALTIME] = "Cloth on the clock",
    [UI_MENU_CLOTH_REALTIME_DESC] = "Steps cloth and hair by real time as well.",
    [UI_MENU_HIGHFPS_FIX] = "High frame rate fixes",
    [UI_MENU_HIGHFPS_FIX_DESC] = "Corrects physics that misbehave above 30 frames per second, and objects that stay see-through or invisible above 60.",
    [UI_MENU_GAME_LANG] = "Game language", [UI_MENU_GAME_LANG_DESC] = "Language of the game's text and voices.",
    [UI_MENU_GAME_LANG_AUTO] = "Automatic",
    [UI_MENU_OPERATION_MODE] = "Console mode",
    [UI_MENU_OPERATION_MODE_DESC] = "Choose which Switch mode the game uses. Docked is the TV profile. Handheld uses the portable profile.",
    [UI_MENU_MODE_DOCKED] = "Docked", [UI_MENU_MODE_HANDHELD] = "Handheld",
    [UI_MENU_ASSUME_FOCUS] = "Keep running in background",
    [UI_MENU_ASSUME_FOCUS_DESC] = "Keeps the game running while you use another window. Turn it off to pause when you switch away.\n\n"
                                  "Pausing during a load can prevent it from completing.",

    [UI_MENU_AMIIBO_FOLDER] = "Amiibo folder",
    [UI_MENU_AMIIBO_FOLDER_DESC] = "Which subfolder of your amiibo folder the list below shows.",
    [UI_MENU_AMIIBO_TOP] = "Top folder",
    [UI_MENU_AMIIBO] = "Amiibo at the reader",
    [UI_MENU_AMIIBO_DESC] = "The amiibo the game finds when it asks you to scan one. Pick it, then use the game's amiibo "
                            "option or talk to a character who asks for one; it is scanned each time the game looks.\n\n"
                            "None: the game is told there is no NFC reader.",
    [UI_MENU_AMIIBO_NONE] = "None",
    [UI_MENU_AMIIBO_EMPTY] = "No amiibo files yet. Open the amiibo folder below and put your own tag dumps in it "
                             "(.bin or Flipper .nfc), in subfolders if you like. They show up here within seconds.",
    [UI_MENU_AMIIBO_OPEN] = "Amiibo files",
    [UI_MENU_AMIIBO_OPEN_DO] = "Open folder",
    [UI_MENU_AMIIBO_OPEN_DESC] = "Opens the folder your amiibo files are read from, so you can add or remove them. "
                                 "The setup program's home screen can copy files or a whole folder into it too.\n\n"
                                 "amiibo_dir in dkb.ini names another folder.",

    [UI_MENU_VOLUME] = "Volume", [UI_MENU_VOLUME_DESC] = "Adjusts the overall game volume. Set it to 0% to mute the game.", [UI_MENU_MUSIC_VOLUME] = "Music volume", [UI_MENU_MUSIC_VOLUME_DESC] = "The music alone, under the volume above. At 0 the music is off and the effects and voices stay.",
    [UI_MENU_AUDIO_CHANNELS] = "Audio output",
    [UI_MENU_AUDIO_CHANNELS_DESC] = "Choose Stereo or 5.1 surround. Automatic uses 5.1 when your default audio device supports at least six channels.",
    [UI_MENU_CHANNELS_AUTO] = "Automatic", [UI_MENU_CHANNELS_STEREO] = "Stereo", [UI_MENU_CHANNELS_51] = "5.1 surround",

    [UI_MENU_CONTROLLER] = "Controller", [UI_MENU_MOUSE_KEYBOARD] = "Mouse & Keyboard",
    [UI_MENU_MOTION] = "Motion controls", [UI_MENU_MOTION_DESC] = "Aiming with the controller's gyroscope.",
    [UI_MENU_GYRO_CALIBRATION] = "Gyro bias calibration",
    [UI_MENU_GYRO_CALIBRATION_DESC] = "Subtracts the controller's resting drift, measured with the calibrate row "
                                      "below. The measured values stay saved when this is off.",
    [UI_MENU_GYRO_CALIBRATE] = "Calibrate gyro",
    [UI_MENU_GYRO_CALIBRATE_DESC] = "Measures the gyroscope's resting drift and removes it. Put the controller down or "
                                    "hold it still for two seconds.",
    [UI_MENU_GYRO_CALIBRATE_WAIT] = "Calibrating...",
    [UI_MENU_GYRO_CALIBRATED] = "%s, calibrated",
    [UI_MENU_GYRO_CALIBRATE_FAILED] = "Calibration failed",
    [UI_MENU_GYRO_CALIBRATE_MOVED] = "Controller moved: hold it still and try again",
    [UI_MENU_GYRO_AUTO_BIAS] = "Gyro drift learning at rest",
    [UI_MENU_GYRO_AUTO_BIAS_DESC] = "Learns the drift left in the gyro whenever the controller lies still on a "
                                    "table, and subtracts it. For an aim that slowly slides even after "
                                    "calibration. A controller held in the hand is not learned from. Experimental.",
    [UI_MENU_RUMBLE_STRENGTH] = "Vibration strength",
    [UI_MENU_RUMBLE_STRENGTH_DESC] = "How strong the controller vibrates.",
    [UI_MENU_RUMBLE_CURVE] = "Vibration curve",
    [UI_MENU_RUMBLE_CURVE_DESC] = "Lower values make subtle vibration easier to feel.",
    [UI_MENU_RUMBLE_TRIGGERS] = "Trigger vibration (Xbox)",
    [UI_MENU_RUMBLE_TRIGGERS_DESC] = "Enables vibration in the triggers on supported Xbox controllers.",
    [UI_MENU_RENHDRUM] = "Detailed haptics (RenHDrum)",
    [UI_MENU_RENHDRUM_DESC] = "Plays the game's HD vibration through RenHDrum on DualSense, Switch Pro and Xbox controllers. Automatic uses RenHDrum's library when it sits next to the game (setup downloads it); Off never loads it, for example if a third-party Switch Pro pad misbehaves. Applies at the next start.",
    [UI_MENU_RENHDRUM_SPEAKER] = "Controller speaker volume (DualSense)",
    [UI_MENU_RENHDRUM_SPEAKER_DESC] = "Volume of the DualSense controller speaker used by RenHDrum's detailed haptics. Set it to 0% to mute the controller speaker while keeping haptic vibration and adaptive triggers.",
    [UI_MENU_SWITCH2] = "Switch 2 controllers (Bluetooth)",
    [UI_MENU_SWITCH2_DESC] = "Joy-Con 2 and Pro Controller 2 over Bluetooth, with HD rumble. To pair one, hold its Sync button with the game open; after that any button reconnects it. Over USB they work without this setting. Applies at the next start.",
    [UI_MENU_PAD_LIBUSB] = "Switch 2 controllers (USB / libusb)",
    [UI_MENU_PAD_LIBUSB_DESC] = "Controls SDL's libusb backend, which wakes Switch 2 controllers and Nintendo GameCube adapters over USB without Steam. Automatic enables it on Windows only when one is already connected at startup, avoiding freezes with some XInput controllers; On keeps it enabled for hot-plugging; Off never loads libusb. Applies at the next start.",
    [UI_MENU_PAD_LAYOUT] = "Button Layout",
    [UI_MENU_PAD_LAYOUT_DESC] = "Choose the physical face-button layout. Automatic uses the Switch layout when the right "
                                "button is labelled A and swaps A/B and X/Y otherwise.\n\n"
                                "Switch layout puts A on the right and X at the top. Swap A/B and X/Y puts A at the bottom "
                                "and X on the left while keeping the usual letter prompts.\n\n"
                                "Switch layout + swapped letters keeps the Switch button positions and swaps A/B and X/Y "
                                "in letter prompts after a restart. PlayStation symbols follow the layout at startup.",
    [UI_MENU_PAD_LAYOUT_AUTO] = "Automatic", [UI_MENU_PAD_LAYOUT_NINTENDO] = "Switch layout",
    [UI_MENU_PAD_LAYOUT_XBOX] = "Swap A/B and X/Y", [UI_MENU_PAD_LAYOUT_XBOX_PROMPTS] = "Switch layout + swapped letters",
    [UI_MENU_PAD_LAYOUT_IN_USE] = "in use: %s",
    [UI_MENU_PAD_LAYOUT_PROMPTS_MISSING] = "prompt files missing: run the setup again",
    [UI_MENU_PAD_LAYOUT_PROMPTS_RESTART] = "Prompts change after restart",
    [UI_MENU_DKB_PAD_LAYOUT_RESTART_DETAIL] = "Restart the game to update the on-screen button prompts to match the selected layout.",
    [UI_MENU_PAD_PROMPTS] = "Button Prompt Style",
    [UI_MENU_DKB_PAD_LAYOUT_DESC] = "Switch layout puts A on the right and X at the top. "
                                    "Swap A/B and X/Y puts A at the bottom and X on the left. The controls change "
                                    "immediately. On-screen prompts update after a restart.",
    [UI_MENU_PAD_PROMPTS_DESC] = "Choose the on-screen button icons. Nintendo and Xbox use their respective letters. "
                                "PlayStation uses symbols. Automatic detects PlayStation controllers at startup. "
                                "All prompt styles take effect after a restart.",
    [UI_MENU_PAD_PROMPTS_NINTENDO] = "Nintendo", [UI_MENU_PAD_PROMPTS_XBOX] = "Xbox",
    [UI_MENU_PAD_PROMPTS_PLAYSTATION] = "PlayStation",
    [UI_MENU_PAD_PROMPTS_KEYBOARD] = "Keyboard",
    [UI_MENU_PAD_PROMPTS_KEYBOARD_SETUP] = "Keyboard prompts need the setup run again (or tools/dkb_ps_prompts.py --keyboard)",
    [UI_MENU_STICK_DEADZONE] = "Stick dead zone",
    [UI_MENU_STICK_DEADZONE_DESC] = "Sets how far either stick must move before it registers. Raise it if the character or camera drifts.",
    [UI_MENU_TRIGGER_THRESHOLD] = "Trigger threshold",
    [UI_MENU_TRIGGER_THRESHOLD_DESC] = "How far ZL and ZR must be pressed to count as pressed. Lower reacts sooner.",
    [UI_MENU_PAD_BACKGROUND] = "Controller input in background",
    [UI_MENU_PAD_BACKGROUND_DESC] = "On: the controller keeps playing while another window is in front.\n\n"
                                   "Off: the game ignores the controller until its window is in front again, as it does with the keyboard. "
                                   "Buttons held when the window comes back count once released.",
    [UI_MENU_MOUSE_CAMERA] = "Direct mouse camera",
    [UI_MENU_MOUSE_CAMERA_DESC] = "Mouse movement turns the follow camera directly. Other camera modes interpret mouse movement as stick input.",
    [UI_MENU_MOUSE_SENS] = "Mouse sensitivity",
    [UI_MENU_MOUSE_SENS_DESC] = "Sets how far the camera turns when you move the mouse.",

    [UI_BINDS_HELP_KEYS] = "Click a binding or press Enter, then press a key or mouse button. Delete or Backspace clears it. "
                           "A key already in use moves to the new action.",
    [UI_BINDS_HELP_PAD] = "Press A on a binding, then press a controller button. X clears it. Buttons already in use "
                          "swap. The left stick moves and the right stick controls the camera.",
    [UI_BINDS_COL_KEY1] = "Primary", [UI_BINDS_COL_KEY2] = "Secondary",
    [UI_BINDS_GROUP_BUTTONS] = "Buttons", [UI_BINDS_GROUP_MOVE] = "Movement", [UI_BINDS_GROUP_CAMERA] = "Camera",
    [UI_BINDS_PRESS_KEY] = "Press a key or mouse button for %s",
    [UI_BINDS_PRESS_PAD] = "Press a controller button for %s",
    [UI_BINDS_CANCEL_HINT] = "Esc cancels, or wait %d s",
    [UI_BINDS_TAKEN] = "%s was taken from %s", [UI_BINDS_SWAPPED] = "%s swapped with %s",
    [UI_BINDS_SET] = "Bindings for", [UI_BINDS_SET_PLAY] = "Play", [UI_BINDS_SET_MAP] = "Map",
    [UI_BINDS_SET_DESC] = "Play is the normal set. Map is a second set that applies only while the 3D map screen is open.",
    [UI_BINDS_HELP_MAP] = "These apply only while the map is open. A row left as \"Same as play\" keeps its play binding; "
                          "Delete or Backspace returns a row to it. A key given to a map row is taken from the other rows there.",
    [UI_BINDS_SAME] = "Same as play",
    [UI_BINDS_RESET] = "Reset all bindings",
    [UI_BINDS_RESET_DESC] = "Back to the default keys and controller buttons. The button layout above applies again: remapped controller buttons stay where you put them until this reset.",
    [UI_BIND_A] = "A", [UI_BIND_B] = "B", [UI_BIND_X] = "X", [UI_BIND_Y] = "Y",
    [UI_BIND_LCLICK] = "Left stick click", [UI_BIND_RCLICK] = "Right stick click", [UI_BIND_L] = "L",
    [UI_BIND_R] = "R", [UI_BIND_ZL] = "ZL", [UI_BIND_ZR] = "ZR", [UI_BIND_PLUS] = "Plus", [UI_BIND_MINUS] = "Minus",
    [UI_BIND_LEFT] = "D-pad left", [UI_BIND_UP] = "D-pad up", [UI_BIND_RIGHT] = "D-pad right",
    [UI_BIND_DOWN] = "D-pad down",
    [UI_BIND_LSTICK_LEFT] = "Move left", [UI_BIND_LSTICK_UP] = "Move forward", [UI_BIND_LSTICK_RIGHT] = "Move right",
    [UI_BIND_LSTICK_DOWN] = "Move back",
    [UI_BIND_RSTICK_LEFT] = "Camera left", [UI_BIND_RSTICK_UP] = "Camera up", [UI_BIND_RSTICK_RIGHT] = "Camera right",
    [UI_BIND_RSTICK_DOWN] = "Camera down",
    [UI_BIND_DESC_A] = "Interact, pick up, talk.", [UI_BIND_DESC_B] = "Run, cancel, go back.",
    [UI_BIND_DESC_X] = "Jump.", [UI_BIND_DESC_Y] = "Attack.", [UI_BIND_DESC_LCLICK] = "Crouch.",
    [UI_BIND_DESC_RCLICK] = "First-person view.", [UI_BIND_DESC_L] = "Abilities.",
    [UI_BIND_DESC_R] = "Throw a weapon.", [UI_BIND_DESC_ZL] = "Shield, lock on.", [UI_BIND_DESC_ZR] = "Bow.",
    [UI_BIND_DESC_PLUS] = "Menu, inventory.", [UI_BIND_DESC_MINUS] = "Map.",
    [UI_BIND_DESC_DPAD] = "Quick-select.",
    [UI_BIND_DESC_MOVE] = "Moves DK like the left stick. The controller's left stick always works too.",
    [UI_BIND_DESC_CAMERA] = "Turns the camera like the right stick. The mouse and the controller's right stick always "
                            "work too.",
    [UI_DKB_BIND_A] = "Jump. Confirms selections in menus.",
    [UI_DKB_BIND_B] = "Punch downward. Goes back in menus.",
    [UI_DKB_BIND_X] = "Punch upward.",
    [UI_DKB_BIND_Y] = "Punch forward or swing the chunk you're holding.",
    [UI_DKB_BIND_LCLICK] = "Use the left stick press action assigned in Bananza's controls.",
    [UI_DKB_BIND_RCLICK] = "Use the right stick press action assigned in Bananza's controls.",
    [UI_DKB_BIND_L] = "Hold to whistle and reveal the route to your objective.",
    [UI_DKB_BIND_R] = "Use Hand Slap to collect nearby items and reveal hidden objects.",
    [UI_DKB_BIND_ZL] = "Roll forward or Turf Surf while holding a chunk.",
    [UI_DKB_BIND_ZR] = "Grab a chunk of terrain or throw the chunk you're holding.",
    [UI_DKB_BIND_PLUS] = "Open the pause menu.",
    [UI_DKB_BIND_MINUS] = "Open the map.",
    [UI_DKB_BIND_LEFT] = "Cycle to the previous unlocked Bananza form.",
    [UI_DKB_BIND_UP] = "Open the Skills menu.",
    [UI_DKB_BIND_RIGHT] = "Cycle to the next unlocked Bananza form.",
    [UI_DKB_BIND_DOWN] = "Open Photo Mode when available.",
    [UI_DKB_BIND_MOVE] = "Move Donkey Kong in this direction.",
    [UI_DKB_BIND_CAMERA] = "Turn the camera in this direction.",
    [UI_KEY_SPACE] = "Space", [UI_KEY_TAB] = "Tab", [UI_KEY_LSHIFT] = "Left Shift", [UI_KEY_LCTRL] = "Left Ctrl",
    [UI_KEY_UP] = "Up arrow", [UI_KEY_DOWN] = "Down arrow", [UI_KEY_LEFT] = "Left arrow",
    [UI_KEY_RIGHT] = "Right arrow",
    [UI_KEY_MOUSE_L] = "Left mouse", [UI_KEY_MOUSE_R] = "Right mouse", [UI_KEY_MOUSE_M] = "Middle mouse",
    [UI_KEY_MOUSE_X1] = "Mouse 4", [UI_KEY_MOUSE_X2] = "Mouse 5",
    [UI_KEY_ENTER] = "Enter", [UI_KEY_BACKSPACE] = "Backspace", [UI_KEY_RSHIFT] = "Right Shift",
    [UI_KEY_RCTRL] = "Right Ctrl", [UI_KEY_LALT] = "Alt", [UI_KEY_CAPSLOCK] = "Caps Lock", [UI_KEY_INSERT] = "Insert",
    [UI_KEY_DELETE] = "Delete", [UI_KEY_HOME] = "Home", [UI_KEY_END] = "End", [UI_KEY_PAGEUP] = "Page Up",
    [UI_KEY_PAGEDOWN] = "Page Down", [UI_KEY_NUM_FMT] = "Num %s",
    [UI_KEY_WHEEL_UP] = "Wheel Up", [UI_KEY_WHEEL_DOWN] = "Wheel Down",
    [UI_PAD_SOUTH] = "Bottom button", [UI_PAD_EAST] = "Right button", [UI_PAD_WEST] = "Left button",
    [UI_PAD_NORTH] = "Top button", [UI_PAD_LSTICK] = "Left stick", [UI_PAD_RSTICK] = "Right stick",
    [UI_PAD_L] = "Left bumper", [UI_PAD_R] = "Right bumper", [UI_PAD_START] = "Start", [UI_PAD_BACK] = "Back",
    [UI_PAD_DPAD_LEFT] = "D-pad left", [UI_PAD_DPAD_UP] = "D-pad up", [UI_PAD_DPAD_RIGHT] = "D-pad right",
    [UI_PAD_DPAD_DOWN] = "D-pad down", [UI_PAD_ZL] = "Left trigger", [UI_PAD_ZR] = "Right trigger",
    [UI_PAD_LPADDLE1] = "Left back button", [UI_PAD_RPADDLE1] = "Right back button",
    [UI_PAD_LPADDLE2] = "Left back button 2", [UI_PAD_RPADDLE2] = "Right back button 2", [UI_PAD_TOUCHPAD] = "Touchpad",
    [UI_PAD_CROSS] = "Cross", [UI_PAD_CIRCLE] = "Circle", [UI_PAD_SQUARE] = "Square", [UI_PAD_TRIANGLE] = "Triangle",

    [UI_MENU_MENU_LANG] = "Settings language", [UI_MENU_MENU_LANG_DESC] = "Sets the language of the settings menu and performance overlay. System default follows "
                             "your system language when the menu has it, and English otherwise.",
    [UI_MENU_MENU_LANG_AUTO] = "System default",
    [UI_MENU_THEME] = "Menu theme", [UI_MENU_THEME_DK] = "Donkey Kong", [UI_MENU_THEME_CLASSIC] = "Classic",
    [UI_MENU_THEME_DESC] = "Choose the Donkey Kong theme or the classic green and gold theme.",
    [UI_MENU_HINT] = "Start-up hint", [UI_MENU_HINT_TEXT] = "F1 or Minus + Plus: settings and Quit game",
    [UI_MENU_STALE_BUILD] = "This game was built with %s; the setup is %s. Run the setup again to update the game.",
    [UI_MENU_HINT_DESC] = "Shows how to open the settings menu for a few seconds when the game starts.",

    [UI_MENU_ADV_WARNING] = "These settings are for testing and troubleshooting. Change them only when you know why.",
    [UI_MENU_GROUP_SCHED] = "Scheduling", [UI_MENU_GROUP_SHADERS] = "Shaders and pipelines",
    [UI_MENU_GROUP_TEXMEM] = "Textures and memory", [UI_MENU_GROUP_FIXES] = "Render fixes",
    [UI_MENU_GROUP_VULKAN] = "Vulkan", [UI_MENU_GROUP_DIAG] = "Diagnostics",
    [UI_MENU_ASYNC_PREEMPT] = "Virtual core preemption",
    [UI_MENU_ASYNC_PREEMPT_DESC] = "Lets a game thread interrupt another one on the same virtual core.",
    [UI_MENU_PREEMPT_OFF] = "Off", [UI_MENU_PREEMPT_ON] = "On", [UI_MENU_PREEMPT_INHERIT] = "Inheritance only",
    [UI_MENU_REPLAY_ASYNC] = "GPU frame prep on its own thread",
    [UI_MENU_REPLAY_ASYNC_DESC] = "Prepares frames for the GPU on a separate thread instead of the game thread. Adds up to one frame of latency.",
    [UI_MENU_REPLAY_THREADS] = "Threads recording big render passes",
    [UI_MENU_REPLAY_THREADS_DESC] = "Records the draws of big render passes on this many threads at once. Automatic uses 6 threads on 12 or more logical processors and 4 on 6 to 11 (on AMD only dedicated cards, on the proprietary driver or RADV, where it was measured); Off records them on one thread. Faster in busy areas on CPUs with many cores.",
    [UI_MENU_TIMER_1MS] = "1 ms Windows timer",
    [UI_MENU_TIMER_1MS_DESC] = "Raises the system timer resolution to 1 ms for steadier frame pacing.",
    [UI_MENU_PIPE_WAIT] = "Waiting draw handling",
    [UI_MENU_PIPE_WAIT_DESC] = "Default keeps the current scheduling with a reserved worker for waiting draws; Old (draw) uses the previous scheduling.",
    [UI_MENU_PIPE_WAIT_DEFAULT] = "Default", [UI_MENU_PIPE_WAIT_DRAW] = "Old (draw)",
    [UI_MENU_PIPE_SKIP] = "Draws skipped while a pipeline builds",
    [UI_MENU_PIPE_SKIP_DESC] = "Which draws are dropped instead of waiting for their pipeline.",
    [UI_MENU_PIPE_SKIP_STRICT] = "Strict", [UI_MENU_PIPE_SKIP_ANY] = "Any",
    [UI_MENU_PIPE_SKIP_FULLSCREEN] = "Fullscreen passes",
    [UI_MENU_LIB_PREBUILD] = "Stage library prebuild",
    [UI_MENU_LIB_PREBUILD_DESC] = "Builds shader stage libraries ahead of time in the background.",
    [UI_MENU_LIB_PREBUILD_THREADS] = "Stage library prebuild threads",
    [UI_MENU_LIB_PREBUILD_THREADS_DESC] = "Threads used for the prebuild; Automatic picks a number from your CPU.",
    [UI_MENU_PIPE_PREBUILD] = "Pipeline prebuild",
    [UI_MENU_PIPE_PREBUILD_DESC] = "Builds known pipelines ahead of time.",
    [UI_MENU_PREWARM_XLATE] = "Translator prewarm",
    [UI_MENU_PREWARM_XLATE_DESC] = "Threads that translate known shaders at start; Automatic takes half the CPU threads, at most 16.",
    [UI_MENU_GPL] = "Graphics pipeline library",
    [UI_MENU_GPL_DESC] = "Uses the Vulkan pipeline library extension; turn off if your driver misbehaves with it.",
    [UI_MENU_ASTC] = "ASTC texture decoding", [UI_MENU_ASTC_DESC] = "Where compressed ASTC textures are decoded.",
    [UI_MENU_ASTC_AUTO] = "Automatic", [UI_MENU_ASTC_GPU] = "GPU shader", [UI_MENU_ASTC_NATIVE] = "Native",
    [UI_MENU_ASTC_CPU] = "CPU",
    [UI_MENU_MEMORY] = "GPU memory mode", [UI_MENU_MEMORY_DESC] = "How game memory is shared with the GPU.",
    [UI_MENU_MEMORY_AUTO] = "Automatic", [UI_MENU_MEMORY_IMPORT] = "Import", [UI_MENU_MEMORY_MIRROR] = "Mirror",
    [UI_MENU_MEMORY_VERIFY] = "Verify",
    [UI_MENU_TEX_ALIAS] = "Texture aliasing", [UI_MENU_TEX_ALIAS_DESC] = "A new texture created over a live texture's memory starts with that content instead of empty.",
    [UI_MENU_TEX_VRAM_PRESSURE] = "Texture memory limit", [UI_MENU_TEX_VRAM_PRESSURE_DESC] = "Percent of video memory above which textures the game released are dropped (they come back from storage when used again). 0 keeps them.",
    [UI_MENU_ASTC_BC] = "Compress ASTC to BC3", [UI_MENU_ASTC_BC_DESC] = "With the GPU decoder: re-encodes decoded ASTC textures to BC3, a quarter of the video memory. For GPUs with 4 GB or less; textures look slightly blockier.",
    [UI_MENU_LOD_GUARD] = "LOD guard", [UI_MENU_LOD_GUARD_DESC] = "Prevents objects flashing in the wrong place or a flat far field for a frame, by waiting for the game to finish rewriting level-of-detail data before the GPU reads it.",
    [UI_MENU_FIX_C0] = "Constant buffer fix",
    [UI_MENU_FIX_C0_DESC] = "Fills the driver-reserved constant bank c0 (storage sizes, dispatch size, point size, base instance) instead of reading zeros.",
    [UI_MENU_FIX_ZERO] = "Zero new GPU memory",
    [UI_MENU_FIX_ZERO_DESC] = "New GPU memory pools start zero-filled, as Switch memory does.",
    [UI_MENU_LIST_RESTART] = "Primitive restart on lists",
    [UI_MENU_LIST_RESTART_DESC] = "Applies the game's primitive restart to triangle-list draws, as the Switch does. Without it the restart indices are drawn as vertices: long stretched triangles, for example on the map. Needs a GPU with primitiveTopologyListRestart.",
    [UI_MENU_BIND_SKIP] = "Skip repeated binds",
    [UI_MENU_BIND_SKIP_DESC] = "Optimisation: skips bindings that did not change.",
    [UI_MENU_SHADER_MEMO] = "Shader memo", [UI_MENU_SHADER_MEMO_DESC] = "Optimisation: remembers shader lookups.",
    [UI_MENU_PIPE_MEMO] = "Pipeline memo", [UI_MENU_PIPE_MEMO_DESC] = "Optimisation: reuses the previous draw's pipeline when its state repeats.",
    [UI_MENU_TEX_MEMO] = "Texture binding memo", [UI_MENU_TEX_MEMO_DESC] = "Optimisation: remembers texture descriptors between draws.",
    [UI_MENU_DESC_TEMPLATE] = "Descriptor templates",
    [UI_MENU_DESC_TEMPLATE_DESC] = "Optimisation: updates descriptors in bulk.",
    [UI_MENU_PUSH_SKIP] = "Skip repeated push constants",
    [UI_MENU_PUSH_SKIP_DESC] = "Optimisation: skips push constants that did not change.",
    [UI_MENU_SPLIT_DRAWS] = "Early GPU submission",
    [UI_MENU_SPLIT_DRAWS_DESC] = "Submits GPU work in parts every N draws between passes so the GPU starts earlier; 0 turns it off.",
    [UI_MENU_VK_VALIDATION] = "Validation layer",
    [UI_MENU_VK_VALIDATION_DESC] = "Checks every Vulkan call and slows the game down a lot.",
    [UI_MENU_VK_VALIDATION_MISSING] = "The validation layer is not installed.",
    [UI_MENU_VK_DYN_VERTEX] = "Dynamic vertex state",
    [UI_MENU_VK_DYN_VERTEX_DESC] = "Forces dynamic vertex input on or off; the default depends on the GPU.",
    [UI_MENU_VK_DYN_A2C] = "Dynamic alpha to coverage",
    [UI_MENU_VK_DYN_A2C_DESC] = "Forces dynamic alpha to coverage on or off. Default: off on AMD's driver for RDNA 2 and "
                                "older, which draws characters black with it, on elsewhere.",
    [UI_MENU_VK_SUBGROUP_PIN] = "Pin subgroup size", [UI_MENU_VK_SUBGROUP_PIN_DESC] = "Fixes the shader subgroup size.",
    [UI_MENU_TRACE] = "Performance log", [UI_MENU_TRACE_DESC] = "Writes frame timings to a file.",
    [UI_MENU_FLIGHT] = "Flight recorder",
    [UI_MENU_FLIGHT_DESC] = "Keeps a short history and saves it when a frame freezes.",
    [UI_MENU_FLIGHT_SPIKE_MS] = "Freeze threshold (ms)",
    [UI_MENU_FLIGHT_SPIKE_MS_DESC] = "Frame time that counts as a freeze.",
    [UI_MENU_INPUT_RECORD] = "Input recording",
    [UI_MENU_INPUT_RECORD_DESC] = "Writes your inputs to a file for bug reports.",
    [UI_MENU_OPEN_LOG] = "Open log folder", [UI_MENU_OPEN_LOG_DESC] = "Shows the folder with the log files.",
    [UI_MENU_COPY_INFO] = "Copy system info",
    [UI_MENU_COPY_INFO_DESC] = "Copies GPU, driver, CPU, RAM and changed settings to the clipboard.",
    [UI_MENU_SAVE_REPORT] = "Save bug report",
    [UI_MENU_SAVE_REPORT_DESC] = "Writes a zip with the system info, logs and settings to the reports folder beside dkb.exe and shows it. Attach it to a GitHub issue.",
    [UI_MENU_SAVE_REPORT_DONE] = "Saved",
    [UI_MENU_COPY_INFO_DONE] = "Copied", [UI_MENU_ACTION_FAILED] = "did not work",
    [UI_MENU_RESET] = "Reset all settings to defaults", [UI_MENU_RESET_DESC] = "Applies to every tab.",
    [UI_MENU_RESET_CONFIRM] = "Reset every setting to its default?", [UI_MENU_RESET_YES] = "Reset",
    [UI_MENU_RESET_NO] = "Cancel",
    [UI_MENU_TAB_MODS] = "Mods",
    [UI_MENU_MODS_NOTE] = "Changes apply at the next start. Click a mod or press A to switch it on or off; left and right move it in the order, and the first mod wins where two share a file.",
    [UI_MENU_MODS_EMPTY] = "No mods yet. Put each mod in its own folder inside the mods folder next to dkb.exe (Open mods folder below), then restart the game. See docs/mods.md.",
    [UI_MENU_MODS_OFF] = "Mods are off (DKB_ROMFS_MODS=0).",
    [UI_MENU_MODS_OPEN] = "Open mods folder",
    [UI_MENU_MODS_OPEN_DESC] = "Shows the mods folder next to dkb.exe, and creates it when it is missing.",
    [UI_MENU_MODS_LOOSE] = "Loose files",
    [UI_MENU_MODS_BY] = "by %s", [UI_MENU_MODS_FILES] = "%u files",
    [UI_MENU_MODS_OVERRIDDEN] = "%u overridden by higher mods",
    [UI_MENU_MODS_PATCHES] = "code patches need setup",
    [UI_MENU_MODS_DETAIL] = "%u replace, %u add. Folder: %s (%s layout).",
    [UI_MENU_TAB_DEBUG] = "Debug",
    [UI_MENU_DBG_NOTE] = "For testing and bug reports: shown because debug_menu is on in dkb.ini (or DKB_DEBUG_MENU=1). Changing a switch here can make the game slower or unstable.",
    [UI_MENU_DBG_GROUP_LIVE] = "Live numbers",
    [UI_MENU_DBG_GROUP_SWITCHES] = "Debug switches",
    [UI_MENU_DBG_GROUP_ACTIONS] = "Report",
    [UI_MENU_DBG_FPS] = "Frame rate",
    [UI_MENU_DBG_FRAME] = "Frame time",
    [UI_MENU_DBG_REPLAY] = "Replay time",
    [UI_MENU_DBG_DRAWS] = "Draws per frame",
    [UI_MENU_DBG_PIPES_BUILT] = "Pipelines built",
    [UI_MENU_DBG_PIPES_QUEUED] = "Pipelines queued",
    [UI_MENU_DBG_PIPES_DESC] = "Graphics pipelines built since the tab was first opened this session (the counters run while this tab or the full overlay is shown).",
    [UI_MENU_DBG_COUNTER_DESC] = "Read-only; refreshed while this tab is open.",
    [UI_MENU_DBG_STALLS] = "Stalls",
    [UI_MENU_DBG_STALLS_DESC] = "Times the stall watchdog found no frame presented for the Stall dump time; each one has a dump in the log.",
    [UI_MENU_DBG_PROFILE] = "Device profile",
    [UI_MENU_DBG_MODS] = "Active mods",
    [UI_MENU_DBG_BUILD] = "Game version",
    [UI_MENU_DBG_FIX_VS_FAULT] = "Light-quad skip",
    [UI_MENU_DBG_FIX_VS_FAULT_ALL] = "All GPUs",
    [UI_MENU_DBG_FIX_VS_FAULT_DESC] = "The skip of the vertex stage that faults NVIDIA GPUs in the Snow World descent (docs/dkb-testing.md). All GPUs runs it everywhere, to compare an AMD device loss.",
    [UI_MENU_DBG_STALL_DUMP] = "Stall dump time",
    [UI_MENU_DBG_STALL_DUMP_DESC] = "Seconds without a presented frame before the log gets the scheduler dump. 0 turns it off.",

    [UI_MENU_OV_FPS] = "%.0f FPS", [UI_MENU_OV_FPS_FG] = "%.0f (%.0f) FG", [UI_MENU_OV_FRAME_MS] = "%.1f ms", [UI_MENU_OV_GAME_PCT] = "game %.0f%%",
    [UI_MENU_OV_MAX_MS] = "max %.1f ms",
    [UI_MENU_OV_GPU] = "GPU", [UI_MENU_OV_CPU] = "CPU", [UI_MENU_OV_RAM] = "RAM", [UI_MENU_OV_VRAM] = "VRAM",
    [UI_MENU_OV_TEMP] = "Temperature", [UI_MENU_OV_POWER] = "Power", [UI_MENU_OV_CLOCK] = "Clock",
    [UI_MENU_OV_NONE] = "-",
    [UI_MENU_OV_REPLAY] = "GPU frame prep", [UI_MENU_OV_GPU_TIME] = "GPU busy per frame",
    [UI_MENU_OV_PIPE_WAIT] = "Pipeline waits",
    [UI_MENU_OV_SHADER_WAIT] = "Shader waits", [UI_MENU_OV_TEX_UPLOADS] = "Texture uploads",
    [UI_MENU_OV_PART_GAME] = "Game", [UI_MENU_OV_PART_TEX] = "Texture waits", [UI_MENU_OV_PART_FENCE] = "GPU waits",
    [UI_MENU_OV_PART_PRESENT] = "Present waits", [UI_MENU_OV_PART_PACE] = "Frame limit",
    [UI_MENU_OV_FMT_PCT] = "%.0f%%", [UI_MENU_OV_FMT_TEMP] = "%.0f °C", [UI_MENU_OV_FMT_POWER] = "%.0f W",
    [UI_MENU_OV_FMT_MHZ] = "%.0f MHz", [UI_MENU_OV_FMT_GB] = "%.1f GB", [UI_MENU_OV_FMT_GB_OF] = "/ %.1f GB",
    [UI_MENU_OV_GAME_GB] = "game %.1f GB", [UI_MENU_OV_FMT_MS] = "%.2f ms", [UI_MENU_OV_PER_FRAME] = "%.1f per frame",
    [UI_MENU_OV_WINDOW] = "Window", [UI_MENU_OV_OUTPUT] = "Game image", [UI_MENU_OV_SCENE] = "3D scene",
    [UI_MENU_OV_SCALING] = "Scaling", [UI_MENU_OV_LIMIT] = "Frame limit", [UI_MENU_OV_PRESENT] = "Presentation",
    [UI_MENU_OV_GAME_TIMING] = "Game timing",
    [UI_MENU_OV_FMT_SIZE] = "%ux%u", [UI_MENU_OV_FMT_SCENE] = "%ux%u, %.0f%%",
    [UI_MENU_OV_FMT_UPSCALE] = "%ux%u -> %ux%u",
    [UI_MENU_OV_NO_UPSCALER] = "no upscaler",
    [UI_MENU_OV_FMT_SHARP] = "%s, sharpness %d%%", [UI_MENU_OV_SCALE_NONE] = "none (1:1)",
    [UI_MENU_OV_SCALE_BILINEAR] = "bilinear",
};

static const char *const text_ru[UI_TEXT_COUNT] = {
    SWKBD("Ввод текста", "Введите имя", "Лошадь", "ОК", "Отмена", "Контроллер: A — ОК, B — отмена"),
    [UI_MENU_SPLASH_STARTING] = "ЗАПУСК", [UI_MENU_SPLASH_SHADERS] = "ПОДГОТОВКА ШЕЙДЕРОВ",
    [UI_MENU_SPLASH_PIPELINES] = "СБОРКА КОНВЕЙЕРОВ", [UI_MENU_SPLASH_GAME] = "ЗАПУСК ИГРЫ",
    [UI_MENU_SPLASH_COUNT_SHADERS] = "%s из %s шейдеров", [UI_MENU_SPLASH_COUNT_PIPELINES] = "%s из %s конвейеров",
    [UI_MENU_SPLASH_LEFT_SECONDS] = "этот шаг: ещё около %d с",
    [UI_MENU_SPLASH_LEFT_MINUTES] = "этот шаг: ещё около %d мин",
    [UI_MENU_SPLASH_VERSION] = "v%s  ·  игра %s",
    [UI_MENU_SPLASH_TIP_FULLSCREEN] = "F11 переключает окно и полный экран.",
    [UI_MENU_SPLASH_TIP_SETTINGS] = "В игре настройки открывает F1 или Esc, а также кнопка Home на геймпаде.",
    [UI_MENU_SPLASH_TIP_OVERLAY] = "В игре F10 показывает панель производительности.",
    [UI_MENU_SPLASH_TIP_GRAPHICS] = "Апскейлер и HDR — на вкладке «Графика» в настройках.",
    [UI_MENU_SPLASH_TIP_FRAME_RATE] = "Ограничение частоты кадров и генерация кадров — на вкладке «Экран» в настройках.",
    [UI_MENU_SPLASH_TIP_REMAP] = "Кнопки и клавиши можно переназначить на вкладке «Управление» в настройках.",
    [UI_MENU_SPLASH_TIP_KEPT] = "Подготовленное сейчас сохраняется, и следующие запуски быстрее.",
    [UI_MENU_SPLASH_TIP_TABS] = "В настройках вкладки переключают Q и E.",

    [UI_MENU_TITLE] = "Настройки",
    [UI_MENU_TAB_DISPLAY] = "Экран", [UI_MENU_TAB_GRAPHICS] = "Графика",
    [UI_MENU_TAB_GAME] = "Игра", [UI_MENU_TAB_SOUND] = "Звук",
    [UI_MENU_TAB_CONTROLS] = "Управление", [UI_MENU_TAB_MENU] = "Меню", [UI_MENU_TAB_ADVANCED] = "Дополнительно",
    [UI_MENU_CONTINUE] = "Закрыть настройки", [UI_MENU_QUIT] = "Выйти из игры",
    [UI_MENU_ON] = "Вкл.", [UI_MENU_OFF] = "Выкл.", [UI_MENU_AUTO] = "Автоматически",
    [UI_MENU_IS_DEFAULT] = "По умолчанию",
    [UI_MENU_AFTER_RESTART] = "Требуется перезапуск", [UI_MENU_SET_BY_ENV] = "Задано переменной окружения",
    [UI_MENU_SAVE_FAILED] = "не удалось сохранить настройки",
    [UI_MENU_VERSION] = "DKB Recomp %s, игра %s",
    [UI_MENU_SUPPORT] = "Поддержать проект: ko-fi.com/lucasblippng",

    [UI_MENU_FULLSCREEN] = "Полный экран", [UI_MENU_FULLSCREEN_DESC] = "Игра на весь экран; F11 переключает режим.",
    [UI_MENU_WINDOW_MODE] = "Режим окна",
    [UI_MENU_WINDOW_MODE_DESC] = "F11 переключает между оконным и последним выбранным полноэкранным режимом.",
    [UI_MENU_WINDOW_MODE_WINDOWED] = "В окне", [UI_MENU_WINDOW_MODE_BORDERLESS] = "Без рамки",
    [UI_MENU_WINDOW_MODE_FULLSCREEN] = "Полный экран",
    [UI_MENU_WINDOW_SIZE] = "Размер окна", [UI_MENU_WINDOW_SIZE_DESC] = "Размер окна игры вне полноэкранного режима.",
    [UI_MENU_WINDOW_SIZE_CUSTOM] = "Другой",
    [UI_MENU_WINDOWED_ONLY] = "Доступно только в оконном режиме",
    [UI_MENU_PRESENT] = "Синхронизация кадров", [UI_MENU_PRESENT_DESC] = "Вертикальная синхронизация ждёт обновления экрана.\n"
                             "Mailbox показывает последний готовый кадр при обновлении, если режим поддерживается.\n"
                             "Без ожидания кадры выводятся сразу, но возможны разрывы изображения.",
    [UI_MENU_PRESENT_MAILBOX] = "Mailbox", [UI_MENU_PRESENT_VSYNC] = "Вертикальная синхронизация",
    [UI_MENU_PRESENT_IMMEDIATE] = "Без ожидания",
    [UI_MENU_PRESENT_IN_USE] = "сейчас: %s",
    [UI_MENU_FRAME_GEN] = "Генерация кадров (экспериментально)",
    [UI_MENU_FRAME_GEN_DESC] = "Показывает сгенерированные кадры между кадрами игры: движение плавнее ценой небольшой задержки ввода. "
                               "При быстром движении и смене планов возможны артефакты.\n\n"
                               "Выкл.: только собственные кадры игры, без дополнительной задержки. Автоматически: кадр на каждое обновление экрана, "
                               "с задержкой в один кадр игры. От 2x до 8x: столько кадров на каждый кадр игры, но не больше, чем показывает экран.\n\n"
                               "В строке «Синхронизация кадров» нужен режим Mailbox или «Без ожидания». "
                               "Сгенерированные кадры пропускаются после рывка и когда следующий кадр игры уже ждёт.",
    [UI_MENU_FRAME_GEN_2X] = "2x", [UI_MENU_FRAME_GEN_3X] = "3x", [UI_MENU_FRAME_GEN_4X] = "4x", [UI_MENU_FRAME_GEN_5X] = "5x",
    [UI_MENU_FRAME_GEN_6X] = "6x", [UI_MENU_FRAME_GEN_7X] = "7x", [UI_MENU_FRAME_GEN_8X] = "8x",
    [UI_MENU_FRAME_GEN_VSYNC] = "не работает с вертикальной синхронизацией",
    [UI_MENU_FRAME_GEN_BY] = "Кадры создаёт",
    [UI_MENU_FRAME_GEN_BY_DESC] = "Встроенный способ делает кадры только по картинке. AMD FSR 3.1 использует ещё глубину и движение сцены "
                                  "и оптический поток, на что уходит больше времени видеокарты. NVIDIA DLSS берёт те же данные для DLSS Frame Generation "
                                  "на RTX 40 и новее (решает NGX; только Windows). "
                                  "Оба делают только кадры режима 2x.\n\n"
                                  "Обоим нужен временной апскейлер (DLSS, FSR 3.1 или FSR 4), при котором 3D рисуется в разрешении ниже выходного; "
                                  "кадр, который они не могут сделать, получается встроенным способом.\n\n"
                                  "AMD FSR 4 (ML) делает их машинным обучением AMD по набору, который вы собираете из своей копии "
                                  "библиотеки AMD (docs/dkb-framegen.md). Нужен тот же апскейлер и перезапуск после первого выбора.",
    [UI_MENU_FRAME_GEN_BUILTIN] = "Встроенный", [UI_MENU_FRAME_GEN_FSR3] = "AMD FSR 3.1", [UI_MENU_FRAME_GEN_FSR4] = "AMD FSR 4 (ML)",
    [UI_MENU_FRAME_GEN_DLSS] = "NVIDIA DLSS",
    [UI_MENU_FRAME_GEN_BY_NEEDS] = "нужен DLSS, FSR 3.1 или FSR 4 и 3D ниже выходного разрешения",
    [UI_MENU_MIRROR_BUDGET] = "Предел памяти зеркал",
    [UI_MENU_MIRROR_BUDGET_DESC] = "Ограничивает видеопамять, которую занимают все копии памяти игры (режим памяти GPU «Зеркало»), чтобы на небольшой видеокарте осталось место для текстур. "
                                   "«Автоматически» — четверть памяти видеокарты, но не больше 3 ГиБ, и восьмая часть на карте с 4,5 ГиБ и меньше. "
                                   "Память, которой отказано в копии, GPU читает из системной памяти. Попробуйте, если на карте с 8 ГБ и меньше игра со временем замедляется.",
    [UI_MENU_MIRROR_BUDGET_NONE] = "Без предела", [UI_MENU_FMT_MIB] = "%s МиБ",
    [UI_MENU_LOD_BIAS] = "Детализация текстур при апскейлинге (экспериментально)",
    [UI_MENU_LOD_BIAS_AMD] = "По правилу AMD",
    [UI_MENU_LOD_BIAS_DESC] = "С FSR 3.1, FSR 4 или DLSS и разрешении 3D-сцены не «Полное» текстуры выбираются для маленького изображения и остаются мягкими после апскейлинга.\n\n"
                              "Выкл.: детализация текстур игры. Автоматически: текстуры выбираются для увеличенного размера, поверхности и текст на них чётче; "
                              "мелкие узоры могут мерцать сильнее. По правилу AMD: на ступень чётче, чем «Автоматически», как рекомендует документация AMD FSR; "
                              "мелкие узоры могут мерцать ещё сильнее. С собственным апскейлером игры не действует.\n\nПрименяется после перезапуска.",
    [UI_MENU_GPU] = "Видеокарта", [UI_MENU_GPU_DESC] = "Устройство Vulkan, которое рисует игру.",
    [UI_MENU_GPU_AUTO] = "Автоматически",
    [UI_MENU_PERF_OVERLAY] = "Индикатор производительности",
    [UI_MENU_PERF_OVERLAY_DESC] = "Частота кадров в правом верхнем углу. «Счётчик» показывает её крупным числом без фона. «Полный» добавляет время кадров с графиком, "
                                  "загрузку ЦП, GPU и памяти, температуры и ожидания потока отрисовки. F10 переключает "
                                  "режимы. «Разбивка» делит каждый кадр на графике на части: работа самой игры, подготовка "
                                  "кадра для GPU, ожидания по причинам и ограничение кадров.",
    [UI_MENU_PERF_OFF] = "Выкл.", [UI_MENU_PERF_FPS] = "FPS", [UI_MENU_PERF_FULL] = "Полный", [UI_MENU_PERF_BREAKDOWN] = "Разбивка",
    [UI_MENU_PERF_COUNTER] = "Счётчик",
    [UI_PERF_LINE_FPS] = "%.0f к/с",
    [UI_PERF_LINE_FPS_FG] = "%.0f к/с (%.0f) FG",
    [UI_PERF_FPS_LABEL] = "к/с",
    [UI_MENU_RESOLUTION_GROUP] = "Разрешение",
    [UI_MENU_DISPLAY_OUTPUT] = "Вывод изображения",
    [UI_MENU_RENDER_OPTIONS] = "Настройки рендеринга",
    [UI_MENU_OUTPUT_RES] = "Разрешение рендеринга",
    [UI_MENU_ULTRAWIDE] = "Ультраширокий экран",
    [UI_MENU_ENABLE_ULTRAWIDE] = "Включить ультраширокий режим",
    [UI_MENU_ULTRAWIDE_DESC] = "Расширяет обзор в игре на экранах 21:9 и 32:9.",
    [UI_MENU_WIDE_RES] = "Разрешение отрисовки",
    [UI_MENU_WIDE_RES_DESC] = "Разрешение игры до масштабирования под окно или экран. Более высокое улучшает "
                             "детализацию, но требует больше ресурсов GPU и видеопамяти. "
                             "Ультраширокий режим добавляет варианты 21:9 и 32:9.",
    [UI_MENU_HUD_POSITION] = "Положение интерфейса",
    [UI_MENU_HUD_POSITION_DESC] = "Расположить угловые индикаторы у краёв экрана или в центральной области 16:9. "
                                 "Меню и прицел остаются в центре.",
    [UI_MENU_HUD_EDGES] = "У краёв экрана", [UI_MENU_HUD_CENTERED] = "По центру (16:9)",
    [UI_MENU_WIDE_DISABLED] = "Сначала включите ультраширокий экран",
    [UI_MENU_OUTPUT_RES_DESC] = "Размер, в котором игра рисует картинку и интерфейс. Выше 1920 × 1080 игре нужно больше "
                                "видеопамяти и времени GPU. Более широкий размер (21:9) расширяет обзор камеры и "
                                "переносит интерфейс в углы экрана, более высокий (16:10, Steam Deck) переносит его к "
                                "верхнему и нижнему краям.",
    [UI_MENU_RENDER_SCALE] = "Масштаб 3D-отрисовки",
    [UI_MENU_RENDER_SCALE_DESC] = "Размер 3D-сцены относительно разрешения игры; FSR игры доводит её до этого размера. "
                                  "Выше 100 % сглаживает лесенки на краях (суперсэмплинг) ценой большой нагрузки на GPU.",
    [UI_MENU_RENDER_SCALE_GAME] = "Как в игре (83 %)",
    [UI_MENU_SCENE_RES] = "Разрешение 3D-сцены",
    [UI_MENU_SCENE_RES_DESC] = "Авто: игра сама меняет размер 3D-сцены по нагрузке, обычно до двух третей разрешения рендеринга "
                               "по каждой стороне, и затем растягивает её. Полное: 3D-сцена рисуется в полном разрешении "
                               "рендеринга, картинка чётче, но нагрузка на GPU выше; апскейлер и DLSS не работают. Действует после перезапуска.",
    [UI_MENU_SCENE_RES_AUTO] = "Авто (игра)", [UI_MENU_SCENE_RES_FULL] = "Полное",
    [UI_MENU_UPSCALER] = "Метод апскейла",
    [UI_MENU_UPSCALER_DESC] = "Чем увеличивается 3D-сцена игры. «Апскейлер игры» оставляет встроенный апскейлер игры. NVIDIA DLSS "
                              "(сборка для Windows или Linux, видеокарта RTX, модель рядом с игрой: nvngx_dlss.dll или libnvidia-ngx-dlss.so.<версия> в Linux), AMD FSR 3.1, AMD FSR 4 и Intel XeSS (libxess.dll рядом с dkb.exe) заменяют его; DLSS "
                              "применяется при следующем запуске. Как готовая картинка потом подгоняется под окно, определяет "
                              "фильтр масштабирования под окно.",
    [UI_MENU_DLSS_NOT_IN_BUILD] = "DLSS требует сборку для Windows или Linux",
    [UI_MENU_PRESET] = "Набор настроек производительности",
    [UI_MENU_PRESET_DESC] = "Задаёт разрешение рендеринга, апскейлер, сжатие текстур и генерацию кадров для "
                            "класса ПК. «Рекомендуемый» выбирает уровень по видеопамяти, ОЗУ и числу процессоров. "
                            "Параметры, заданные вручную, важнее набора. Действует после перезапуска.",
    [UI_MENU_PRESET_CUSTOM] = "Свои настройки", [UI_MENU_PRESET_RECOMMENDED] = "Рекомендуемый",
    [UI_MENU_PRESET_MINIMUM] = "1 Минимальный", [UI_MENU_PRESET_LOW] = "2 Низкий", [UI_MENU_PRESET_MEDIUM] = "3 Средний",
    [UI_MENU_PRESET_HIGH] = "4 Высокий", [UI_MENU_PRESET_ULTRA] = "5 Ультра",
    [UI_MENU_PRESET_DECK_ACTIVE] = "Активен профиль портативного устройства",
    [UI_MENU_PRESET_DECK_DESC] = "Профиль портативного устройства (device_profile) задаёт свои значения по умолчанию. Отдельные параметры можно менять вручную. "
                                 "Чтобы выбирать наборы настроек, задайте для device_profile значение desktop и перезапустите игру.",
    [UI_MENU_DLSS_MODE] = "Режим качества апскейлера",
    [UI_MENU_DLSS_MODE_DESC] = "Во сколько раз DLSS, FSR 3.1 или FSR 4 увеличивают 3D-сцену: DLAA рисует её в размере "
                               "вывода, «Ультра-производительность» втрое меньше. Работает, пока разрешение 3D-сцены «Авто». "
                               "Действует после перезапуска.",
    [UI_MENU_DLSS_MODE_DLAA] = "DLAA (нативно)", [UI_MENU_DLSS_MODE_QUALITY] = "Качество",
    [UI_MENU_DLSS_MODE_BALANCED] = "Баланс", [UI_MENU_DLSS_MODE_PERFORMANCE] = "Производительность",
    [UI_MENU_DLSS_MODE_ULTRA_PERF] = "Ультра-производительность",
    [UI_MENU_DLSS_PRESET] = "Модель DLSS",
    [UI_MENU_DLSS_PRESET_DESC] = "Какая модель DLSS выполняет апскейл. «Автоматически» берёт трансформерную модель K, а в режиме «Ультра-производительность» — L. J и K — трансформерные модели DLSS 4, L и M — DLSS 4.5; M чётче, но занимает примерно втрое больше времени GPU, чем K. Применяется при следующем апскейле.",
    [UI_MENU_DLSS_PRE_TONEMAP] = "DLSS до тонемаппинга",
    [UI_MENU_DLSS_PRE_TONEMAP_DESC] = "Масштабирует чистое 3D-освещение до свечения (bloom) и цветокоррекции, а затем выполняет эти эффекты в полном разрешении вывода. "
                                      "Уменьшает мерцание бликов и ореолы вокруг контрастных краёв в SDR и HDR ценой небольшой дополнительной нагрузки на GPU и видеопамять.",
    [UI_MENU_DLSS_PRE_TONEMAP_DOF] = "Размытие фона (DoF)",
    [UI_MENU_DLSS_PRE_TONEMAP_DOF_DESC] = "При включённом DLSS до тонемаппинга выбирает, когда применяется обычное размытие фона. "
                                          "«До DLSS» сохраняет порядок игры и мягче отделяет передний план; «После DLSS» сначала делает 3D-сцену чётче, а фон размывает уже в полном разрешении.",
    [UI_MENU_DLSS_PRE_TONEMAP_DOF_PRE] = "До DLSS",
    [UI_MENU_DLSS_PRE_TONEMAP_DOF_POST] = "После DLSS",
    [UI_MENU_UPSCALER_GAME] = "Апскейлер игры", [UI_MENU_UPSCALER_DLSS] = "NVIDIA DLSS",
    [UI_MENU_UPSCALER_FSR3] = "AMD FSR 3.1", [UI_MENU_UPSCALER_FSR4] = "AMD FSR 4", [UI_MENU_UPSCALER_XESS] = "Intel XeSS",
    [UI_MENU_FILTER] = "Фильтр масштабирования под окно",
    [UI_MENU_FILTER_DESC] = "Как готовая картинка масштабируется под окно, с любым методом апскейла. AMD FSR 1, по умолчанию, "
                            "увеличивает картинку адаптивным к краям апскейлером AMD, когда окно больше картинки, как и раньше. "
                            "Линейный фильтр самый простой и мягкий; Catmull-Rom и Lanczos сохраняют края чётче, Lanczos сильнее всего. "
                            "Эти три фильтра также повышают резкость при любом размере окна и масштабируют собственную HDR-картинку игры. "
                            "Окно меньше картинки фильтруется по пикселям, которые покрывает каждый пиксель окна.",
    [UI_MENU_FILTER_LINEAR] = "Линейный", [UI_MENU_FILTER_CATMULL_ROM] = "Catmull-Rom", [UI_MENU_FILTER_LANCZOS] = "Lanczos",
    [UI_MENU_FILTER_FSR1] = "AMD FSR 1",
    [UI_MENU_FILTER_SHARPNESS_ONLY] = "окно = вывод: влияет только на резкость",
    [UI_MENU_ASPECT] = "Масштабирование вывода",
    [UI_MENU_ASPECT_DESC] = "По умолчанию пропорции игры сохраняются, при необходимости появляются чёрные полосы.\n"
                            "В режиме «Растянуть» изображение заполняет всё окно или экран. Оно растягивается, только "
                            "если пропорции изображения и окна или экрана различаются.",
    [UI_MENU_ASPECT_FIT] = "По умолчанию", [UI_MENU_ASPECT_STRETCH] = "Растянуть",
    [UI_MENU_FOV] = "Поле зрения",
    [UI_MENU_FOV_DESC] = "Меняет угол обзора камеры в процентах от исходного. При 100 % используется исходный угол.",
    [UI_MENU_SHARPNESS] = "Резкость",
    [UI_MENU_SHARPNESS_DESC] = "Повышает резкость готовой картинки при масштабировании под окно: с AMD FSR 1, когда он увеличивает "
                               "картинку, а с линейным фильтром, Catmull-Rom или Lanczos при любом размере окна, в том числе равном "
                               "разрешению вывода. 0 выключает его. При слишком большом значении вокруг краёв появляются ореолы.",
    [UI_MENU_SHARPNESS_NO_EFFECT] = "здесь не действует с этим фильтром масштабирования: выберите другой",
    [UI_MENU_NO_UPSCALING] = "Нужно меньшее разрешение игры",
    [UI_MENU_SMAA] = "Сглаживание",
    [UI_MENU_SMAA_DESC] = "Сглаживает лесенки на готовой картинке после масштабирования под окно и до отрисовки этого "
                          "меню. Интерфейс игры тоже сглаживается. Чем выше качество, тем больше нагрузка на GPU; FXAA самое быстрое и мягкое.",
    [UI_MENU_SMAA_LOW] = "Низкое", [UI_MENU_SMAA_MEDIUM] = "Среднее", [UI_MENU_SMAA_HIGH] = "Высокое", [UI_MENU_SMAA_FXAA] = "FXAA (быстрее всего)",
    [UI_MENU_AO] = "Фоновое затенение",
    [UI_MENU_AO_DESC] = "Мягкие контактные тени в углах, под предметами и в бороздах по глубине сцены. Среднее считается в половинном разрешении; высокое нагружает GPU сильнее.",
    [UI_MENU_DRAW_DISTANCE] = "Дальность декораций",
    [UI_MENU_DRAW_DISTANCE_DESC] = "Как далеко рисуются трава, сорняки, цветы и мелкие камни. Меньше — легче для CPU и GPU (на половине дальности примерно на 40 процентов меньше вызовов отрисовки), декорации появляются ближе; больше — видны дальше.\n\nПрименяется после перезапуска.",
    [UI_MENU_SHADOW_HIGH] = "Тени высокого разрешения",
    [UI_MENU_SHADOW_HIGH_DESC] = "Рисует тени от солнца в карту теней вдвое шире и выше (в четыре раза детальнее): чётче края теней и меньше мерцания, ценой небольшого времени GPU и примерно 50 МБ видеопамяти.\n\nПрименяется после перезапуска.",
    [UI_MENU_SHADOW_FAR] = "Дальние тени",
    [UI_MENU_SHADOW_FAR_DESC] = "Удваивает расстояние, которое покрывает карта теней от солнца, с 350 до 700 метров. Та же карта теней покрывает вдвое большее расстояние, поэтому тени дальше 40 метров становятся мягче: включайте вместе с тенями высокого разрешения.\n\nПрименяется после перезапуска.",
    [UI_MENU_HUD_MINIMAL] = "Минимальный HUD",
    [UI_MENU_HUD_MINIMAL_DESC] = "Скрывает счётчики (золото, фишки, предметы, воздушные шары возврата и бутылки жизни) и оставляет сердца, цель и подсказки: меньше элементов на экране и меньше риск выгорания OLED и плазменных экранов.\n\nПрименяется после перезапуска.",
    [UI_MENU_HUD_COUNTERS] = "Счётчики HUD",
    [UI_MENU_HUD_COUNTERS_DESC] = "В режиме «Динамический» счётчики (золото, фишки, предметы, воздушные шары возврата, бутылки жизни и адреналина, бочки пушки) исчезают и возвращаются на 4 секунды, когда меняется их число. «Скрыто» держит их выключенными.\n\nПрименяется сразу.",
    [UI_MENU_HUD_OBJECTIVE] = "Цель в HUD",
    [UI_MENU_HUD_OBJECTIVE_DESC] = "В режиме «Динамический» строка цели исчезает и возвращается на 8 секунд, когда меняется её текст. «Скрыто» держит её выключенной.\n\nПрименяется сразу.",
    [UI_MENU_HUD_HEARTS] = "Сердца в HUD",
    [UI_MENU_HUD_HEARTS_DESC] = "В режиме «Динамический» сердца исчезают и возвращаются на 4 секунды после урона и пока здоровья мало. «Скрыто» держит их выключенными.\n\nПрименяется сразу.",
    [UI_MENU_HUD_SHOWN] = "Всегда",
    [UI_MENU_HUD_DYNAMIC] = "Динамический",
    [UI_MENU_HUD_HIDDEN] = "Скрыто",
    [UI_MENU_CRT] = "Фильтр ЭЛТ",
    [UI_MENU_CRT_DESC] = "Придаёт готовой картинке вместе с интерфейсом игры вид экрана с кинескопом. Это меню и оверлей остаются "
                         "чистыми. Меняется сразу.\n\n"
                         "Выкл.: без дополнительных проходов и памяти. Lottes aperture grille: crt-lottes Тимоти Лоттса, плоская "
                         "апертурная решётка. Lottes consumer TV: тот же шейдер, выпуклый, с теневой маской. Hyllian Fast: "
                         "crt-hyllian-fast от Hyllian, строки развёртки и пурпурно-зелёная маска. zfast CRT: zfast Грега Хогана, мягкие "
                         "строки и монохромная маска.\n\n"
                         "Это фильтры для SDR: с собственным HDR игры они не применяются, выбор сохраняется.",
    [UI_MENU_CRT_LOTTES_GRILLE] = "Lottes aperture grille", [UI_MENU_CRT_LOTTES_TV] = "Lottes consumer TV",
    [UI_MENU_CRT_HYLLIAN] = "Hyllian Fast", [UI_MENU_CRT_ZFAST] = "zfast CRT",
    [UI_MENU_CRT_NATIVE_HDR] = "не применяется с собственным HDR игры",
    [UI_MENU_CRT_LINES] = "Строки ЭЛТ",
    [UI_MENU_CRT_LINES_DESC] = "Число строк виртуального экрана с кинескопом, а не разрешение рендера. Не больше половины высоты "
                               "окна; ширина следует форме картинки. Если высота окна не кратна числу строк, возможен муар.",
    [UI_MENU_CRT_LINES_240] = "240", [UI_MENU_CRT_LINES_480] = "480", [UI_MENU_CRT_LINES_720] = "720",
    [UI_MENU_COLOR] = "Цвет",
    [UI_MENU_COLOR_PRESET] = "Цветовой профиль",
    [UI_MENU_COLOR_PRESET_DESC] = "Задаёт четыре значения ниже. «Яркий»: больше контраста и насыщенности, тени немного "
                                  "светлее (для OLED-экранов). «Чёткость»: немного больше контраста, насыщенности и "
                                  "яркости. Изменение любого значения делает профиль «Своим». Интерфейс игры меняется "
                                  "вместе с картинкой, это меню — нет.",
    [UI_MENU_COLOR_DEFAULT] = "Как в игре", [UI_MENU_COLOR_VIVID] = "Яркий (OLED)", [UI_MENU_COLOR_CLARITY] = "Чёткость",
    [UI_MENU_COLOR_CUSTOM] = "Свой",
    [UI_MENU_COLOR_BRIGHTNESS] = "Яркость", [UI_MENU_COLOR_BRIGHTNESS_DESC] = "Прибавляется к каждому цвету; 0 — без изменений.",
    [UI_MENU_COLOR_CONTRAST] = "Контраст",
    [UI_MENU_COLOR_CONTRAST_DESC] = "Отдаляет цвета от среднего серого (выше 100 %) или приближает к нему; 100 % — без "
                                    "изменений.",
    [UI_MENU_COLOR_SATURATION] = "Насыщенность",
    [UI_MENU_COLOR_SATURATION_DESC] = "Сила цвета относительно серого; 100 % — без изменений.",
    [UI_MENU_COLOR_GAMMA] = "Гамма",
    [UI_MENU_COLOR_GAMMA_DESC] = "Ниже 1 осветляет тёмные и средние тона, выше 1 затемняет их; 1 — без изменений.",
    [UI_MENU_HDR_GROUP] = "HDR (экспериментально)",
    [UI_MENU_HDR] = "Вывод HDR",
    [UI_MENU_HDR_DESC] = "Делает светлые участки SDR-изображения ярче на HDR-дисплее.\n\n"
                         "Сначала включите HDR в настройках экрана системы.",
    [UI_MENU_HDR_NATIVE] = "Собственный HDR игры",
    [UI_MENU_HDR_NATIVE_DESC] = "Включает собственный HDR игры в версии 3.2.0. Яркость бликов ограничена пиковой яркостью и 1400 нит. "
                                "В этом режиме отключены FSR 1, SMAA и цветокоррекция.",
    [UI_MENU_HDR_PEAK] = "Пиковая яркость",
    [UI_MENU_HDR_PEAK_DESC] = "Пик вашего дисплея в нитах; самые яркие блики останавливаются на нём.",
    [UI_MENU_HDR_GAME] = "Яркость игры",
    [UI_MENU_HDR_GAME_DESC] = "Ниты белого цвета картинки (paper white). 203 — эталон HDR; в светлой комнате "
                              "поднимите.",
    [UI_MENU_HDR_UI] = "Яркость меню",
    [UI_MENU_HDR_UI_DESC] = "Ниты белого цвета этого меню. Интерфейс игры — часть картинки и следует яркости игры.",

    [UI_MENU_FRAME_RATE_GROUP] = "Частота кадров",
    [UI_MENU_FPS_LIMIT] = "Ограничение частоты кадров",
    [UI_MENU_DKB_FPS_LIMIT_DESC] = "Ограничивает частоту кадров игры. Вариант «Частота экрана» использует текущую частоту экрана.",
    [UI_MENU_FPS_LIMIT_DESC] = "Наибольшее число кадров в секунду. Выше 60 — экспериментальный режим, нужна «Скорость "
                               "игры по часам». «Без ограничения» — экспериментально.",
    [UI_MENU_FPS_30] = "30 FPS", [UI_MENU_FPS_40] = "40 FPS", [UI_MENU_FPS_45] = "45 FPS",
    [UI_MENU_FPS_60] = "60 FPS", [UI_MENU_FPS_90] = "90 FPS", [UI_MENU_FPS_120] = "120 FPS", [UI_MENU_FPS_144] = "144 FPS",
    [UI_MENU_FPS_DISPLAY] = "Частота экрана", [UI_MENU_FPS_DISPLAY_HZ] = "Частота экрана (%.0f Гц)",
    [UI_MENU_FPS_MATCH] = "Кратно частоте экрана", [UI_MENU_FPS_MATCH_HZ] = "Кратно частоте экрана (%.0f FPS)",
    [UI_MENU_FPS_UNLIMITED] = "Без ограничения",
    [UI_MENU_FPS_NEEDS_REALTIME] = "Разрешите высокий FPS и перезапустите игру",
    [UI_MENU_REALTIME] = "Скорость игры по часам",
    [UI_MENU_REALTIME_DESC] = "Игра идёт по реальному времени, медленный кадр её не замедляет.",
    [UI_MENU_DKB_REALTIME] = "Разрешить высокий FPS",
    [UI_MENU_DKB_REALTIME_DESC] = "Позволяет выбрать лимит кадров, в том числе выше 60 FPS. "
                                "Игровое время подстраивается под частоту кадров. Режим экспериментальный.",
    [UI_MENU_ANTILAG] = "AMD Anti-Lag 2 (экспериментально)",
    [UI_MENU_ANTILAG_DESC] = "Видеокарты AMD: каждый кадр начинается как можно позже, задержка ввода меньше. "
                             "Показывается только там, где это поддерживает драйвер.",
    [UI_MENU_REFLEX] = "NVIDIA Reflex",
    [UI_MENU_REFLEX_DESC] = "Видеокарты NVIDIA: каждый кадр начинается как можно позже, задержка ввода меньше. Не работает "
                            "с генерацией кадров. Показывается только там, где это поддерживает драйвер.",
    [UI_MENU_REFLEX_ON] = "Вкл.", [UI_MENU_REFLEX_BOOST] = "Вкл. + Boost",
    [UI_MENU_REFLEX2] = "NVIDIA Reflex 2 (Frame Warp)",
    [UI_MENU_REFLEX2_DESC] = "Видеокарты NVIDIA (nvngx_latewarp.dll): перепроецирует кадр перед выводом с учётом "
                             "нового поворота мыши. Несовместимо с Reflex 1 и генерацией кадров.",
    [UI_MENU_CLOTH_REALTIME] = "Ткань по часам",
    [UI_MENU_CLOTH_REALTIME_DESC] = "Ткань и волосы тоже идут по реальному времени.",
    [UI_MENU_HIGHFPS_FIX] = "Исправления для высокого FPS",
    [UI_MENU_HIGHFPS_FIX_DESC] = "Исправляет физику, которая ломается при частоте выше 30 кадров в секунду, и объекты, которые выше 60 остаются полупрозрачными или невидимыми.",
    [UI_MENU_GAME_LANG] = "Язык игры", [UI_MENU_GAME_LANG_DESC] = "Язык текста и озвучки игры.",
    [UI_MENU_GAME_LANG_AUTO] = "Автоматически",
    [UI_MENU_OPERATION_MODE] = "Режим консоли",
    [UI_MENU_OPERATION_MODE_DESC] = "Игра считает, что консоль в док-станции или в портативном режиме.",
    [UI_MENU_MODE_DOCKED] = "В док-станции", [UI_MENU_MODE_HANDHELD] = "Портативный",
    [UI_MENU_ASSUME_FOCUS] = "Работать без фокуса",
    [UI_MENU_ASSUME_FOCUS_DESC] = "Включено (по умолчанию): игра идёт, пока вы в другом окне, а клавиатура не "
                                  "действует, пока окно не вернётся на передний план. Выключено: игра встаёт на паузу, "
                                  "когда окно теряет фокус, как на Switch при нажатии Home; прерванная так загрузка "
                                  "может остановиться насовсем.",

    [UI_MENU_VOLUME] = "Громкость", [UI_MENU_VOLUME_DESC] = "Общая громкость игры.", [UI_MENU_MUSIC_VOLUME] = "Громкость музыки", [UI_MENU_MUSIC_VOLUME_DESC] = "Только музыка, в пределах общей громкости. При 0 музыка выключена, а эффекты и голоса остаются.",
    [UI_MENU_AUDIO_CHANNELS] = "Вывод звука",
    [UI_MENU_AUDIO_CHANNELS_DESC] = "Стерео или объёмный звук 5.1. Автоматически выбирается 5.1, если у устройства "
                                    "вывода по умолчанию шесть каналов или больше.",
    [UI_MENU_CHANNELS_AUTO] = "Автоматически", [UI_MENU_CHANNELS_STEREO] = "Стерео", [UI_MENU_CHANNELS_51] = "Объёмный 5.1",

    [UI_MENU_CONTROLLER] = "Контроллер", [UI_MENU_MOUSE_KEYBOARD] = "Мышь и клавиатура",
    [UI_MENU_MOTION] = "Управление движением", [UI_MENU_MOTION_DESC] = "Прицеливание гироскопом контроллера.",
    [UI_MENU_GYRO_CALIBRATION] = "Калибровка смещения гироскопа",
    [UI_MENU_GYRO_CALIBRATION_DESC] = "Убирает покоящееся смещение контроллера, измеренное строкой калибровки ниже. "
                                      "Измеренные значения сохраняются и при выключенном состоянии.",
    [UI_MENU_GYRO_CALIBRATE] = "Калибровка гироскопа",
    [UI_MENU_GYRO_CALIBRATE_DESC] = "Измеряет смещение гироскопа в покое и убирает его. Положите контроллер или "
                                    "держите его неподвижно две секунды.",
    [UI_MENU_GYRO_CALIBRATE_WAIT] = "Калибровка...",
    [UI_MENU_GYRO_CALIBRATED] = "%s, откалиброван",
    [UI_MENU_GYRO_CALIBRATE_FAILED] = "Калибровка не удалась",
    [UI_MENU_GYRO_CALIBRATE_MOVED] = "Контроллер сдвинулся: держите его неподвижно и повторите",
    [UI_MENU_GYRO_AUTO_BIAS] = "Учёт дрейфа гироскопа в покое",
    [UI_MENU_GYRO_AUTO_BIAS_DESC] = "Измеряет остаточный дрейф гироскопа, пока контроллер лежит на столе, и вычитает "
                                    "его. Для прицела, который медленно уплывает даже после калибровки. В руке "
                                    "контроллер не измеряется. Экспериментально.",
    [UI_MENU_RUMBLE_STRENGTH] = "Сила вибрации",
    [UI_MENU_RUMBLE_STRENGTH_DESC] = "Насколько сильно вибрирует контроллер.",
    [UI_MENU_RUMBLE_CURVE] = "Кривая вибрации",
    [UI_MENU_RUMBLE_CURVE_DESC] = "Чем ниже значение, тем сильнее слабая вибрация.",
    [UI_MENU_RUMBLE_TRIGGERS] = "Вибрация триггеров (Xbox)",
    [UI_MENU_RUMBLE_TRIGGERS_DESC] = "Вибрация и в триггерах контроллера Xbox.",
    [UI_MENU_RENHDRUM] = "Детальная вибрация (RenHDrum)",
    [UI_MENU_RENHDRUM_DESC] = "Передаёт HD-вибрацию игры через RenHDrum на контроллеры DualSense, Switch Pro и Xbox. «Авто» использует библиотеку RenHDrum, если она лежит рядом с игрой (установщик её скачивает); «Выкл» никогда её не загружает, например если сторонний Switch Pro работает неправильно. Применяется после перезапуска.",
    [UI_MENU_RENHDRUM_SPEAKER] = "Громкость динамика контроллера (DualSense)",
    [UI_MENU_RENHDRUM_SPEAKER_DESC] = "Громкость встроенного динамика контроллера DualSense для детальной вибрации RenHDrum. Значение 0 % отключает звук динамика, сохраняя тактильную вибрацию и адаптивные триггеры.",
    [UI_MENU_SWITCH2] = "Контроллеры Switch 2 (Bluetooth)",
    [UI_MENU_SWITCH2_DESC] = "Joy-Con 2 и Pro Controller 2 по Bluetooth, с HD-вибрацией. Чтобы подключить, удерживайте кнопку Sync при запущенной игре; потом любая кнопка подключает его снова. По USB они работают и без этой настройки. Применяется после перезапуска.",
    [UI_MENU_PAD_LIBUSB] = "Контроллеры Switch 2 (USB / libusb)",
    [UI_MENU_PAD_LIBUSB_DESC] = "Управляет бэкендом libusb в SDL, который запускает контроллеры Switch 2 и адаптер GameCube по USB без Steam. «Авто» включает его в Windows только если такой контроллер уже подключён при запуске, чтобы избежать зависаний с некоторыми XInput-геймпадами; «Вкл» держит его включённым для горячего подключения; «Выкл» не загружает libusb. Применяется после перезапуска.",
    [UI_MENU_PAD_DEVICE_AUTO_FMT] = "Авто: %s",
    [UI_MENU_PAD_LAYOUT] = "Раскладка кнопок",
    [UI_MENU_PAD_LAYOUT_DESC] = "Выберите расположение кнопок. Автоматический режим выбирает раскладку Switch, "
                                "если на правой кнопке написано A, а в остальных случаях меняет местами A/B и X/Y.\n\n"
                                "В раскладке Switch кнопка A справа, а X сверху. При перестановке A/B и X/Y кнопка A "
                                "снизу, а X слева. Буквы в подсказках остаются прежними.\n\n"
                                "«Switch + перестановка букв» сохраняет расположение кнопок Switch и после перезапуска "
                                "меняет местами буквы A/B и X/Y в подсказках. Символы PlayStation учитывают раскладку при запуске.",
    [UI_MENU_PAD_LAYOUT_AUTO] = "Автоматически", [UI_MENU_PAD_LAYOUT_NINTENDO] = "Раскладка Switch",
    [UI_MENU_PAD_LAYOUT_XBOX] = "Поменять A/B и X/Y", [UI_MENU_PAD_LAYOUT_XBOX_PROMPTS] = "Switch + перестановка букв",
    [UI_MENU_PAD_LAYOUT_IN_USE] = "сейчас: %s",
    [UI_MENU_PAD_LAYOUT_PROMPTS_MISSING] = "нет файлов подсказок: запустите установку снова",
    [UI_MENU_PAD_LAYOUT_PROMPTS_RESTART] = "Подсказки сменятся после перезапуска",
    [UI_MENU_DKB_PAD_LAYOUT_RESTART_DETAIL] = "Перезапустите игру, чтобы значки кнопок на экране соответствовали выбранной раскладке.",
    [UI_MENU_PAD_PROMPTS] = "Стиль значков кнопок",
    [UI_MENU_DKB_PAD_LAYOUT_DESC] = "В раскладке Switch кнопка A справа, а X сверху. "
                                    "При перестановке A/B и X/Y кнопка A снизу, а X слева. Управление меняется сразу, "
                                    "а подсказки обновляются после перезапуска.",
    [UI_MENU_PAD_PROMPTS_DESC] = "Выберите значки кнопок в игре. Nintendo и Xbox используют свои буквы, а PlayStation — "
                                "символы. Автоматический режим обнаруживает контроллеры PlayStation при запуске. "
                                "Любой выбранный стиль применяется после перезапуска.",
    [UI_MENU_PAD_PROMPTS_NINTENDO] = "Nintendo", [UI_MENU_PAD_PROMPTS_XBOX] = "Xbox",
    [UI_MENU_PAD_PROMPTS_PLAYSTATION] = "PlayStation",
    [UI_MENU_PAD_PROMPTS_KEYBOARD] = "Клавиатура",
    [UI_MENU_PAD_PROMPTS_KEYBOARD_SETUP] = "Для подсказок клавиатуры нужно снова запустить установку (или tools/dkb_ps_prompts.py --keyboard)",
    [UI_MENU_STICK_DEADZONE] = "Мёртвая зона стиков",
    [UI_MENU_STICK_DEADZONE_DESC] = "Насколько нужно отклонить стик геймпада, чтобы игра это заметила. Увеличьте, если персонаж или камера двигаются сами.",
    [UI_MENU_TRIGGER_THRESHOLD] = "Порог триггеров",
    [UI_MENU_TRIGGER_THRESHOLD_DESC] = "Насколько нужно нажать ZL и ZR, чтобы нажатие засчиталось. Чем ниже, тем раньше срабатывают.",
    [UI_MENU_COOP] = "Совместная игра",
    [UI_MENU_COOP_DESC] = "Вкл.: второй подключённый геймпад может управлять игроком 2.\n\n"
        "Выкл.: новый геймпад может перехватить управление игроком 1. Переподключите уже подключённый геймпад "
        "или выберите его в меню «Устройство управления».",
    [UI_MENU_PAD2_DEVICE] = "Геймпад игрока 2",
    [UI_MENU_PAD2_DEVICE_DESC] = "В режиме «Авто» используется доступный геймпад. При ручном выборе этот геймпад "
        "резервируется для игрока 2, если у игрока 1 есть другой. Если оба игрока выбрали один геймпад, "
        "приоритет у игрока 1.",
    [UI_MENU_PAD2_NEEDS_COOP] = "Требуется совместная игра",
    [UI_MENU_PAD_BACKGROUND] = "Геймпад в фоне",
    [UI_MENU_PAD_BACKGROUND_DESC] = "Включено: геймпад управляет игрой, даже когда впереди другое окно.\n\n"
                                   "Выключено: игра не реагирует на геймпад, пока её окно не окажется впереди, как и с клавиатурой. "
                                   "Кнопки, зажатые при возврате к окну, срабатывают после того, как их отпустят.",
    [UI_MENU_MOUSE_CAMERA] = "Прямое управление камерой мышью",
    [UI_MENU_MOUSE_CAMERA_DESC] = "Движение мыши напрямую поворачивает камеру слежения. "
                                 "В других режимах камеры мышь имитирует правый стик.",
    [UI_MENU_MOUSE_SENS] = "Чувствительность мыши",
    [UI_MENU_MOUSE_SENS_DESC] = "Как быстро мышь поворачивает камеру.",

    [UI_BINDS_HELP_KEYS] = "Щёлкните назначение или нажмите Enter, затем нажмите клавишу или кнопку мыши. Delete или Backspace очищает ячейку. "
                           "Занятая клавиша переходит к новому действию.",
    [UI_BINDS_HELP_PAD] = "Нажмите A на назначении, затем нажмите кнопку контроллера. X очищает ячейку. Занятые кнопки "
                          "меняются местами. Левый стик отвечает за движение, правый — за камеру.",
    [UI_BINDS_COL_KEY1] = "Основное", [UI_BINDS_COL_KEY2] = "Дополнительное",
    [UI_BINDS_GROUP_BUTTONS] = "Кнопки", [UI_BINDS_GROUP_MOVE] = "Движение", [UI_BINDS_GROUP_CAMERA] = "Камера",
    [UI_BINDS_PRESS_KEY] = "Нажмите клавишу или кнопку мыши для «%s»",
    [UI_BINDS_PRESS_PAD] = "Нажмите кнопку контроллера для «%s»",
    [UI_BINDS_CANCEL_HINT] = "Esc отменяет, или подождите %d с",
    [UI_BINDS_TAKEN] = "%s: убрано с «%s»", [UI_BINDS_SWAPPED] = "«%s» и «%s» поменялись местами",
    [UI_BINDS_SET] = "Привязки для", [UI_BINDS_SET_PLAY] = "Игра", [UI_BINDS_SET_MAP] = "Карта",
    [UI_BINDS_SET_DESC] = "«Игра» — обычный набор. «Карта» — второй набор, который действует только на экране 3D-карты.",
    [UI_BINDS_HELP_MAP] = "Действуют только при открытой карте. Строка «Как в игре» сохраняет обычную привязку; "
                          "Delete или Backspace возвращает строку к ней. Клавиша, назначенная строке карты, снимается с остальных строк там.",
    [UI_BINDS_SAME] = "Как в игре",
    [UI_BINDS_RESET] = "Сбросить все привязки",
    [UI_BINDS_RESET_DESC] = "Вернуть клавиши и кнопки контроллера по умолчанию. Снова действует раскладка кнопок выше: "
                            "переназначенные кнопки контроллера остаются на своих местах до "
                            "этого сброса.",
    [UI_BIND_A] = "A", [UI_BIND_B] = "B", [UI_BIND_X] = "X", [UI_BIND_Y] = "Y",
    [UI_BIND_LCLICK] = "Нажатие левого стика", [UI_BIND_RCLICK] = "Нажатие правого стика", [UI_BIND_L] = "L",
    [UI_BIND_R] = "R", [UI_BIND_ZL] = "ZL", [UI_BIND_ZR] = "ZR", [UI_BIND_PLUS] = "Плюс", [UI_BIND_MINUS] = "Минус",
    [UI_BIND_LEFT] = "Крестовина влево", [UI_BIND_UP] = "Крестовина вверх", [UI_BIND_RIGHT] = "Крестовина вправо",
    [UI_BIND_DOWN] = "Крестовина вниз",
    [UI_BIND_LSTICK_LEFT] = "Влево", [UI_BIND_LSTICK_UP] = "Вперёд", [UI_BIND_LSTICK_RIGHT] = "Вправо",
    [UI_BIND_LSTICK_DOWN] = "Назад",
    [UI_BIND_RSTICK_LEFT] = "Камера влево", [UI_BIND_RSTICK_UP] = "Камера вверх",
    [UI_BIND_RSTICK_RIGHT] = "Камера вправо", [UI_BIND_RSTICK_DOWN] = "Камера вниз",
    [UI_BIND_DESC_A] = "Взаимодействие, подобрать, поговорить.", [UI_BIND_DESC_B] = "Бег, отмена, назад.",
    [UI_BIND_DESC_X] = "Прыжок.", [UI_BIND_DESC_Y] = "Атака.", [UI_BIND_DESC_LCLICK] = "Присесть.",
    [UI_BIND_DESC_RCLICK] = "Вид от первого лица.", [UI_BIND_DESC_L] = "Способности.",
    [UI_BIND_DESC_R] = "Бросок оружия.", [UI_BIND_DESC_ZL] = "Щит, захват цели.", [UI_BIND_DESC_ZR] = "Лук.",
    [UI_BIND_DESC_PLUS] = "Меню, инвентарь.", [UI_BIND_DESC_MINUS] = "Карта.",
    [UI_BIND_DESC_DPAD] = "Быстрый выбор.",
    [UI_BIND_DESC_MOVE] = "Двигает DK, как левый стик. Левый стик контроллера тоже всегда работает.",
    [UI_BIND_DESC_CAMERA] = "Поворачивает камеру, как правый стик. Мышь и правый стик контроллера тоже всегда "
                            "работают.",
    [UI_DKB_BIND_A] = "Прыжок. Подтверждение в меню.",
    [UI_DKB_BIND_B] = "Удар вниз. Возврат в меню.",
    [UI_DKB_BIND_X] = "Удар вверх.",
    [UI_DKB_BIND_Y] = "Удар вперёд или взмах куском породы в руках.",
    [UI_DKB_BIND_LCLICK] = "Действие, назначенное нажатию левого стика в настройках Bananza.",
    [UI_DKB_BIND_RCLICK] = "Действие, назначенное нажатию правого стика в настройках Bananza.",
    [UI_DKB_BIND_L] = "Удерживайте, чтобы свистом указать путь к цели.",
    [UI_DKB_BIND_R] = "Хлопок по земле собирает предметы поблизости и помогает найти скрытые объекты.",
    [UI_DKB_BIND_ZL] = "Кувырок вперёд или скольжение на куске породы в руках.",
    [UI_DKB_BIND_ZR] = "Взять кусок породы или бросить тот, что уже в руках.",
    [UI_DKB_BIND_PLUS] = "Открыть меню паузы.",
    [UI_DKB_BIND_MINUS] = "Открыть карту.",
    [UI_DKB_BIND_LEFT] = "Выбрать предыдущую открытую форму Bananza.",
    [UI_DKB_BIND_UP] = "Открыть меню навыков.",
    [UI_DKB_BIND_RIGHT] = "Выбрать следующую открытую форму Bananza.",
    [UI_DKB_BIND_DOWN] = "Открыть фоторежим, если он доступен.",
    [UI_DKB_BIND_MOVE] = "Двигать Донки Конга в этом направлении.",
    [UI_DKB_BIND_CAMERA] = "Повернуть камеру в этом направлении.",
    [UI_KEY_SPACE] = "Пробел", [UI_KEY_TAB] = "Tab", [UI_KEY_LSHIFT] = "Левый Shift", [UI_KEY_LCTRL] = "Левый Ctrl",
    [UI_KEY_UP] = "Стрелка вверх", [UI_KEY_DOWN] = "Стрелка вниз", [UI_KEY_LEFT] = "Стрелка влево",
    [UI_KEY_RIGHT] = "Стрелка вправо",
    [UI_KEY_MOUSE_L] = "ЛКМ", [UI_KEY_MOUSE_R] = "ПКМ", [UI_KEY_MOUSE_M] = "СКМ", [UI_KEY_MOUSE_X1] = "Мышь 4",
    [UI_KEY_MOUSE_X2] = "Мышь 5",
    [UI_KEY_ENTER] = "Enter", [UI_KEY_BACKSPACE] = "Backspace", [UI_KEY_RSHIFT] = "Правый Shift",
    [UI_KEY_RCTRL] = "Правый Ctrl", [UI_KEY_LALT] = "Alt", [UI_KEY_CAPSLOCK] = "Caps Lock", [UI_KEY_INSERT] = "Insert",
    [UI_KEY_DELETE] = "Delete", [UI_KEY_HOME] = "Home", [UI_KEY_END] = "End", [UI_KEY_PAGEUP] = "Page Up",
    [UI_KEY_PAGEDOWN] = "Page Down", [UI_KEY_NUM_FMT] = "Num %s",
    [UI_KEY_WHEEL_UP] = "Wheel Up", [UI_KEY_WHEEL_DOWN] = "Wheel Down",
    [UI_PAD_SOUTH] = "Нижняя кнопка", [UI_PAD_EAST] = "Правая кнопка", [UI_PAD_WEST] = "Левая кнопка",
    [UI_PAD_NORTH] = "Верхняя кнопка", [UI_PAD_LSTICK] = "Левый стик", [UI_PAD_RSTICK] = "Правый стик",
    [UI_PAD_L] = "Левый бампер", [UI_PAD_R] = "Правый бампер", [UI_PAD_START] = "Start", [UI_PAD_BACK] = "Back",
    [UI_PAD_DPAD_LEFT] = "Крестовина влево", [UI_PAD_DPAD_UP] = "Крестовина вверх",
    [UI_PAD_DPAD_RIGHT] = "Крестовина вправо", [UI_PAD_DPAD_DOWN] = "Крестовина вниз", [UI_PAD_ZL] = "Левый курок",
    [UI_PAD_ZR] = "Правый курок",
    [UI_PAD_LPADDLE1] = "Левая задняя кнопка", [UI_PAD_RPADDLE1] = "Правая задняя кнопка",
    [UI_PAD_LPADDLE2] = "Левая задняя кнопка 2", [UI_PAD_RPADDLE2] = "Правая задняя кнопка 2", [UI_PAD_TOUCHPAD] = "Сенсорная панель",
    [UI_PAD_CROSS] = "Крест", [UI_PAD_CIRCLE] = "Круг", [UI_PAD_SQUARE] = "Квадрат", [UI_PAD_TRIANGLE] = "Треугольник",

    [UI_MENU_MENU_LANG] = "Язык меню", [UI_MENU_MENU_LANG_DESC] = "Язык этого меню и индикатора. По умолчанию — язык системы: китайский, русский или английский.",
    [UI_MENU_MENU_LANG_AUTO] = "Как в системе",
    [UI_MENU_THEME] = "Тема меню", [UI_MENU_THEME_DK] = "Donkey Kong", [UI_MENU_THEME_CLASSIC] = "Классическая",
    [UI_MENU_THEME_DESC] = "Вид этого меню: Donkey Kong (кора и банановый жёлтый) или классический тёмно-зелёный с золотом.",
    [UI_MENU_HINT] = "Подсказка при запуске", [UI_MENU_HINT_TEXT] = "F1 или Минус + Плюс: настройки и выход из игры",
    [UI_MENU_STALE_BUILD] = "Игра собрана версией %s, а установщик — %s. Запустите установщик снова, чтобы обновить игру.",
    [UI_MENU_HINT_DESC] = "Несколько секунд после запуска игры показывает, как открыть меню настроек.",

    [UI_MENU_ADV_WARNING] = "Эти настройки нужны для тестов и поиска неполадок. Меняйте их, только если знаете зачем.",
    [UI_MENU_GROUP_SCHED] = "Планирование", [UI_MENU_GROUP_SHADERS] = "Шейдеры и конвейеры",
    [UI_MENU_GROUP_TEXMEM] = "Текстуры и память", [UI_MENU_GROUP_FIXES] = "Исправления графики",
    [UI_MENU_GROUP_VULKAN] = "Vulkan", [UI_MENU_GROUP_DIAG] = "Диагностика",
    [UI_MENU_ASYNC_PREEMPT] = "Вытеснение на виртуальных ядрах",
    [UI_MENU_ASYNC_PREEMPT_DESC] = "Позволяет потоку игры прервать другой поток на том же виртуальном ядре.",
    [UI_MENU_PREEMPT_OFF] = "Выкл.", [UI_MENU_PREEMPT_ON] = "Вкл.", [UI_MENU_PREEMPT_INHERIT] = "Только наследование",
    [UI_MENU_REPLAY_ASYNC] = "Подготовка кадра для GPU в отдельном потоке",
    [UI_MENU_REPLAY_ASYNC_DESC] = "Кадр для GPU готовится в отдельном потоке, а не в потоке игры. Добавляет до одного кадра задержки.",
    [UI_MENU_REPLAY_THREADS] = "Потоки записи больших проходов",
    [UI_MENU_REPLAY_THREADS_DESC] = "Отрисовки больших проходов записываются сразу в столько потоков. «Автоматически» — 6 потоков при 12 и более логических процессорах и 4 при 6–11 (из AMD только дискретные видеокарты на проприетарном драйвере или RADV, где это измерено); «Выкл.» — в одном потоке. Быстрее в насыщенных местах на процессорах с большим числом ядер.",
    [UI_MENU_TIMER_1MS] = "Таймер Windows 1 мс",
    [UI_MENU_TIMER_1MS_DESC] = "Повышает точность системного таймера до 1 мс для ровного темпа кадров.",
    [UI_MENU_PIPE_WAIT] = "Обработка ожидающих отрисовок",
    [UI_MENU_PIPE_WAIT_DESC] = "«По умолчанию» — текущее планирование с отдельным потоком для ожидающих отрисовок; «Старый способ» — прежнее планирование.",
    [UI_MENU_PIPE_WAIT_DEFAULT] = "По умолчанию", [UI_MENU_PIPE_WAIT_DRAW] = "Старый способ",
    [UI_MENU_PIPE_SKIP] = "Пропуск отрисовок при сборке конвейера",
    [UI_MENU_PIPE_SKIP_DESC] = "Какие отрисовки отбрасываются, а не ждут свой конвейер.",
    [UI_MENU_PIPE_SKIP_STRICT] = "Строго", [UI_MENU_PIPE_SKIP_ANY] = "Любые",
    [UI_MENU_PIPE_SKIP_FULLSCREEN] = "Полноэкранные проходы",
    [UI_MENU_LIB_PREBUILD] = "Предсборка библиотек стадий",
    [UI_MENU_LIB_PREBUILD_DESC] = "Заранее собирает библиотеки стадий шейдеров в фоне.",
    [UI_MENU_LIB_PREBUILD_THREADS] = "Потоки предсборки библиотек",
    [UI_MENU_LIB_PREBUILD_THREADS_DESC] = "Сколько потоков занято предсборкой; «Автоматически» — по числу ядер процессора.",
    [UI_MENU_PIPE_PREBUILD] = "Предсборка конвейеров",
    [UI_MENU_PIPE_PREBUILD_DESC] = "Заранее собирает известные конвейеры.",
    [UI_MENU_PREWARM_XLATE] = "Прогрев транслятора",
    [UI_MENU_PREWARM_XLATE_DESC] = "Потоки, которые при запуске переводят известные шейдеры; «Автоматически» — половина потоков процессора, не больше 16.",
    [UI_MENU_GPL] = "Библиотека графических конвейеров",
    [UI_MENU_GPL_DESC] = "Использует расширение Vulkan для библиотек конвейеров; выключите, если драйвер с ним сбоит.",
    [UI_MENU_ASTC] = "Распаковка текстур ASTC", [UI_MENU_ASTC_DESC] = "Где распаковываются сжатые текстуры ASTC.",
    [UI_MENU_ASTC_AUTO] = "Автоматически", [UI_MENU_ASTC_GPU] = "Шейдер GPU", [UI_MENU_ASTC_NATIVE] = "Аппаратно",
    [UI_MENU_ASTC_CPU] = "Процессор",
    [UI_MENU_MEMORY] = "Режим памяти GPU", [UI_MENU_MEMORY_DESC] = "Как память игры передаётся видеокарте.",
    [UI_MENU_MEMORY_AUTO] = "Автоматически", [UI_MENU_MEMORY_IMPORT] = "Импорт", [UI_MENU_MEMORY_MIRROR] = "Зеркало",
    [UI_MENU_MEMORY_VERIFY] = "Проверка",
    [UI_MENU_TEX_ALIAS] = "Наследование содержимого текстур", [UI_MENU_TEX_ALIAS_DESC] = "Новая текстура поверх памяти живой текстуры получает её содержимое, а не пустую.",
    [UI_MENU_TEX_VRAM_PRESSURE] = "Предел памяти текстур", [UI_MENU_TEX_VRAM_PRESSURE_DESC] = "Процент видеопамяти, выше которого освобождённые игрой текстуры удаляются (при повторном использовании загружаются снова). 0 — не удалять.",
    [UI_MENU_ASTC_BC] = "Сжатие ASTC в BC3", [UI_MENU_ASTC_BC_DESC] = "С декодером на GPU: декодированные текстуры ASTC пересжимаются в BC3 и занимают вчетверо меньше видеопамяти. Для видеокарт с 4 ГБ и меньше; текстуры чуть более блочные.",
    [UI_MENU_LOD_GUARD] = "Защита LOD", [UI_MENU_LOD_GUARD_DESC] = "Не даёт объектам мелькать не на своём месте, а дальнему плану — на кадр становиться плоским: ждёт, пока игра допишет данные уровней детализации, и только потом их читает GPU.",
    [UI_MENU_FIX_C0] = "Исправление константного буфера",
    [UI_MENU_FIX_C0_DESC] = "Заполняет зарезервированный драйвером банк констант c0 (размеры хранилищ, размер запуска, размер точки, базовый экземпляр) вместо чтения нулей.",
    [UI_MENU_FIX_ZERO] = "Обнулять новую память GPU",
    [UI_MENU_FIX_ZERO_DESC] = "Новые пулы памяти GPU заполняются нулями, как память Switch.",
    [UI_MENU_LIST_RESTART] = "Перезапуск примитивов в списках",
    [UI_MENU_LIST_RESTART_DESC] = "Применяет перезапуск примитивов игры и к спискам треугольников, как на Switch. Без него индексы перезапуска рисуются как вершины: длинные вытянутые треугольники, например на карте. Нужна видеокарта с primitiveTopologyListRestart.",
    [UI_MENU_BIND_SKIP] = "Пропуск повторных привязок",
    [UI_MENU_BIND_SKIP_DESC] = "Оптимизация: пропускает неизменившиеся привязки.",
    [UI_MENU_SHADER_MEMO] = "Память шейдеров", [UI_MENU_SHADER_MEMO_DESC] = "Оптимизация: запоминает поиск шейдеров.",
    [UI_MENU_PIPE_MEMO] = "Память конвейера", [UI_MENU_PIPE_MEMO_DESC] = "Оптимизация: повторяет конвейер прошлой отрисовки, если её состояние не изменилось.",
    [UI_MENU_TEX_MEMO] = "Память привязок текстур", [UI_MENU_TEX_MEMO_DESC] = "Оптимизация: запоминает дескрипторы текстур между отрисовками.",
    [UI_MENU_DESC_TEMPLATE] = "Шаблоны дескрипторов",
    [UI_MENU_DESC_TEMPLATE_DESC] = "Оптимизация: обновляет дескрипторы пачками.",
    [UI_MENU_PUSH_SKIP] = "Пропуск повторных push-констант",
    [UI_MENU_PUSH_SKIP_DESC] = "Оптимизация: пропускает неизменившиеся push-константы.",
    [UI_MENU_SPLIT_DRAWS] = "Ранняя отправка работы GPU",
    [UI_MENU_SPLIT_DRAWS_DESC] = "Отправляет работу GPU частями через каждые N отрисовок между проходами, чтобы GPU начинал раньше; 0 — выключено.",
    [UI_MENU_VK_VALIDATION] = "Слой проверки",
    [UI_MENU_VK_VALIDATION_DESC] = "Проверяет каждый вызов Vulkan и сильно замедляет игру.",
    [UI_MENU_VK_VALIDATION_MISSING] = "Слой проверки не установлен.",
    [UI_MENU_VK_DYN_VERTEX] = "Динамическое состояние вершин",
    [UI_MENU_VK_DYN_VERTEX_DESC] = "Принудительно включает или выключает динамический ввод вершин; по умолчанию зависит от GPU.",
    [UI_MENU_VK_DYN_A2C] = "Динамический alpha to coverage",
    [UI_MENU_VK_DYN_A2C_DESC] = "Принудительно включает или выключает динамический alpha to coverage. По умолчанию "
                                "выключен на драйвере AMD для RDNA 2 и старше, где с ним персонажи чёрные, и включён "
                                "на остальных.",
    [UI_MENU_VK_SUBGROUP_PIN] = "Фиксировать размер подгруппы",
    [UI_MENU_VK_SUBGROUP_PIN_DESC] = "Фиксирует размер подгруппы шейдера.",
    [UI_MENU_TRACE] = "Журнал производительности", [UI_MENU_TRACE_DESC] = "Пишет время кадров в файл.",
    [UI_MENU_FLIGHT] = "Запись последних кадров (для отчёта о фризе)",
    [UI_MENU_FLIGHT_DESC] = "Хранит короткую историю и сохраняет её, когда кадр подвисает.",
    [UI_MENU_FLIGHT_SPIKE_MS] = "Порог подвисания (мс)",
    [UI_MENU_FLIGHT_SPIKE_MS_DESC] = "Время кадра, которое считается подвисанием.",
    [UI_MENU_INPUT_RECORD] = "Запись ввода",
    [UI_MENU_INPUT_RECORD_DESC] = "Пишет ваш ввод в файл для отчёта об ошибке.",
    [UI_MENU_OPEN_LOG] = "Открыть папку журналов", [UI_MENU_OPEN_LOG_DESC] = "Показывает папку с файлами журнала.",
    [UI_MENU_COPY_INFO] = "Копировать сведения о системе",
    [UI_MENU_COPY_INFO_DESC] = "Копирует в буфер обмена видеокарту, драйвер, процессор, память и изменённые настройки.",
    [UI_MENU_SAVE_REPORT] = "Сохранить отчёт об ошибке",
    [UI_MENU_SAVE_REPORT_DESC] = "Пишет zip со сведениями о системе, журналами и настройками в папку reports рядом с dkb.exe и показывает её. Приложите его к задаче на GitHub.",
    [UI_MENU_SAVE_REPORT_DONE] = "Сохранено",
    [UI_MENU_COPY_INFO_DONE] = "Скопировано", [UI_MENU_ACTION_FAILED] = "не получилось",
    [UI_MENU_RESET] = "Сбросить все настройки", [UI_MENU_RESET_DESC] = "Действует на все вкладки.",
    [UI_MENU_RESET_CONFIRM] = "Сбросить все настройки к значениям по умолчанию?", [UI_MENU_RESET_YES] = "Сбросить",
    [UI_MENU_RESET_NO] = "Отмена",
    [UI_MENU_TAB_MODS] = "Моды",
    [UI_MENU_MODS_NOTE] = "Изменения вступят в силу при следующем запуске. Щёлкните мод или нажмите A, чтобы включить или выключить его; влево и вправо перемещают его в порядке, а при общем файле побеждает мод выше.",
    [UI_MENU_MODS_EMPTY] = "Модов пока нет. Положите каждый мод в отдельную папку внутри папки mods рядом с dkb.exe (кнопка «Открыть папку модов» ниже) и перезапустите игру. См. docs/mods.md.",
    [UI_MENU_MODS_OFF] = "Моды выключены (DKB_ROMFS_MODS=0).",
    [UI_MENU_MODS_OPEN] = "Открыть папку модов",
    [UI_MENU_MODS_OPEN_DESC] = "Показывает папку mods рядом с dkb.exe и создаёт её, если её нет.",
    [UI_MENU_MODS_LOOSE] = "Отдельные файлы",
    [UI_MENU_MODS_BY] = "автор: %s", [UI_MENU_MODS_FILES] = "файлов: %u",
    [UI_MENU_MODS_OVERRIDDEN] = "перекрыто модами выше: %u",
    [UI_MENU_MODS_PATCHES] = "патчи кода применяет установка",
    [UI_MENU_MODS_DETAIL] = "Заменяет: %u, добавляет: %u. Папка: %s (раскладка: %s).",
    [UI_MENU_TAB_DEBUG] = "Отладка",
    [UI_MENU_DBG_NOTE] = "Для проверки и отчётов об ошибках: вкладка видна, потому что в dkb.ini включён debug_menu (или DKB_DEBUG_MENU=1). Переключатели здесь могут замедлить игру или сделать её нестабильной.",
    [UI_MENU_DBG_GROUP_LIVE] = "Текущие значения",
    [UI_MENU_DBG_GROUP_SWITCHES] = "Переключатели отладки",
    [UI_MENU_DBG_GROUP_ACTIONS] = "Отчёт",
    [UI_MENU_DBG_FPS] = "Частота кадров",
    [UI_MENU_DBG_FRAME] = "Время кадра",
    [UI_MENU_DBG_REPLAY] = "Время воспроизведения команд",
    [UI_MENU_DBG_DRAWS] = "Отрисовок за кадр",
    [UI_MENU_DBG_PIPES_BUILT] = "Собрано конвейеров",
    [UI_MENU_DBG_PIPES_QUEUED] = "Конвейеров в очереди",
    [UI_MENU_DBG_PIPES_DESC] = "Графические конвейеры, собранные с первого открытия вкладки в этом сеансе (счётчики работают, пока показана эта вкладка или полная панель).",
    [UI_MENU_DBG_COUNTER_DESC] = "Только чтение; обновляется, пока вкладка открыта.",
    [UI_MENU_DBG_STALLS] = "Зависания",
    [UI_MENU_DBG_STALLS_DESC] = "Сколько раз сторожевой таймер не увидел ни одного кадра за время дампа зависания; каждый случай записан в журнал.",
    [UI_MENU_DBG_PROFILE] = "Профиль устройства",
    [UI_MENU_DBG_MODS] = "Включённые моды",
    [UI_MENU_DBG_BUILD] = "Версия игры",
    [UI_MENU_DBG_FIX_VS_FAULT] = "Пропуск световых квадов",
    [UI_MENU_DBG_FIX_VS_FAULT_ALL] = "Все GPU",
    [UI_MENU_DBG_FIX_VS_FAULT_DESC] = "Пропуск вершинной стадии, из-за которой видеокарты NVIDIA падают при спуске в Снежном мире (docs/dkb-testing.md). «Все GPU» включает его везде, чтобы сравнить потерю устройства на AMD.",
    [UI_MENU_DBG_STALL_DUMP] = "Время до дампа зависания",
    [UI_MENU_DBG_STALL_DUMP_DESC] = "Секунды без показанного кадра, после которых в журнал пишется дамп планировщика. 0 отключает.",

    [UI_MENU_OV_FPS] = "%.0f FPS", [UI_MENU_OV_FPS_FG] = "%.0f (%.0f) FG", [UI_MENU_OV_FRAME_MS] = "%.1f мс", [UI_MENU_OV_GAME_PCT] = "игра %.0f%%",
    [UI_MENU_OV_MAX_MS] = "макс. %.1f мс",
    [UI_MENU_OV_GPU] = "GPU", [UI_MENU_OV_CPU] = "ЦП", [UI_MENU_OV_RAM] = "ОЗУ", [UI_MENU_OV_VRAM] = "Видеопамять",
    [UI_MENU_OV_TEMP] = "Температура", [UI_MENU_OV_POWER] = "Мощность", [UI_MENU_OV_CLOCK] = "Частота",
    [UI_MENU_OV_NONE] = "-",
    [UI_MENU_OV_REPLAY] = "Подготовка кадра для GPU", [UI_MENU_OV_GPU_TIME] = "Занятость GPU за кадр",
    [UI_MENU_OV_PIPE_WAIT] = "Ожидания конвейеров",
    [UI_MENU_OV_SHADER_WAIT] = "Ожидания шейдеров", [UI_MENU_OV_TEX_UPLOADS] = "Загрузки текстур",
    [UI_MENU_OV_PART_GAME] = "Игра", [UI_MENU_OV_PART_TEX] = "Ожидания текстур", [UI_MENU_OV_PART_FENCE] = "Ожидания GPU",
    [UI_MENU_OV_PART_PRESENT] = "Ожидания вывода", [UI_MENU_OV_PART_PACE] = "Ограничение кадров",
    [UI_MENU_OV_FMT_PCT] = "%.0f%%", [UI_MENU_OV_FMT_TEMP] = "%.0f °C", [UI_MENU_OV_FMT_POWER] = "%.0f Вт",
    [UI_MENU_OV_FMT_MHZ] = "%.0f МГц", [UI_MENU_OV_FMT_GB] = "%.1f ГБ", [UI_MENU_OV_FMT_GB_OF] = "/ %.1f ГБ",
    [UI_MENU_OV_GAME_GB] = "игра %.1f ГБ", [UI_MENU_OV_FMT_MS] = "%.2f мс", [UI_MENU_OV_PER_FRAME] = "%.1f за кадр",
    [UI_MENU_OV_WINDOW] = "Окно", [UI_MENU_OV_OUTPUT] = "Изображение игры", [UI_MENU_OV_SCENE] = "3D-сцена",
    [UI_MENU_OV_SCALING] = "Масштабирование", [UI_MENU_OV_LIMIT] = "Лимит кадров", [UI_MENU_OV_PRESENT] = "Вывод кадров",
    [UI_MENU_OV_GAME_TIMING] = "Задаёт игра",
    [UI_MENU_OV_FMT_SIZE] = "%ux%u", [UI_MENU_OV_FMT_SCENE] = "%ux%u, %.0f%%",
    [UI_MENU_OV_FMT_UPSCALE] = "%ux%u -> %ux%u",
    [UI_MENU_OV_NO_UPSCALER] = "без апскейлера",
    [UI_MENU_OV_FMT_SHARP] = "%s, резкость %d%%", [UI_MENU_OV_SCALE_NONE] = "нет (1:1)",
    [UI_MENU_OV_SCALE_BILINEAR] = "билинейное",
    // Controllers, shortcuts and amiibo (added with the full catalogs of the game's other languages).
    [UI_MENU_PAD_DEVICE] = "Контроллер",
    [UI_MENU_PAD_DEVICE_DESC] = "Какой контроллер использовать. Изменения действуют сразу.\n\nКогда совместная игра выключена, новый подключённый "
                                "контроллер может стать контроллером игрока 1. Если активный контроллер отключится, его заменит другой "
                                "доступный.\n\nРучной выбор действует сразу. Для одиночной и совместной игры игрок 1 сохраняется отдельно. "
                                "«Авто» начинает с любого доступного контроллера.\n\nКлавиатура и мышь остаются доступны.",
    [UI_MENU_PAD_SHORTCUTS] = "Сочетания на контроллере",
    [UI_MENU_PAD_SHORTCUTS_DESC] = "Вкл.: Plus + Minus или Guide/Home открывает настройки, L3 + R3 переключает индикатор производительности.\n\n"
                                   "Выкл.: у контроллера нет сочетаний, все кнопки идут в игру (удобно на Steam Deck, чьи собственные "
                                   "сочетания используют эти кнопки). F1 на клавиатуре по-прежнему открывает настройки.",
    [UI_MENU_PAD_FULLSCREEN_HOLD] = "Полный экран удержанием",
    [UI_MENU_PAD_FULLSCREEN_HOLD_DESC] = "Выкл.: Plus + Minus открывает и закрывает настройки.\n\nВкл.: удерживайте Plus + Minus 0,5 секунды, "
                                         "чтобы переключить полноэкранный режим.\n\nGuide/Home и F1 на клавиатуре работают в обоих режимах.",
    [UI_MENU_SHORTCUT_SETTINGS_COMBO_DESC] = "Нажмите обе показанные кнопки Plus и Minus вместе, чтобы открыть или закрыть настройки.\n\n"
                                             "Сочетание следует текущим назначениям кнопок.\n\nНа клавиатуре: F1.",
    [UI_MENU_SHORTCUTS] = "Сочетания", [UI_MENU_SHORTCUT_READONLY] = "Сочетания (только просмотр)",
    [UI_MENU_SHORTCUT_SETTINGS] = "Открыть меню настроек",
    [UI_MENU_SHORTCUT_SETTINGS_DESC] = "Нажмите кнопку Guide или Home, чтобы открыть или закрыть настройки.\n\nНа клавиатуре: F1.\n\n"
                                       "Клиент или операционная система должны передавать эту кнопку игре.",
    [UI_MENU_SHORTCUT_FULLSCREEN] = "Полноэкранный режим",
    [UI_MENU_SHORTCUT_FULLSCREEN_DESC] = "Удерживайте обе показанные кнопки вместе 0,5 секунды, чтобы переключить полноэкранный режим.\n\n"
                                         "Отпустите обе, прежде чем повторить.\n\nНа клавиатуре: F11.",
    [UI_MENU_SHORTCUT_PERFORMANCE] = "Данные производительности",
    [UI_MENU_SHORTCUT_PERFORMANCE_DESC] = "Нажмите обе кнопки нажатия стиков вместе, чтобы переключать данные производительности: "
                                          "выкл., FPS, полные, затем разбивка.\n\nСочетание следует текущим назначениям нажатий стиков.\n\n"
                                          "На клавиатуре: F10.",
    [UI_MENU_PAD_CONNECTED] = "Подключён", [UI_MENU_PAD_WAITING] = "Подключите контроллер, чтобы продолжить",
    [UI_MENU_PAD_NONE] = "Контроллер не подключён", [UI_MENU_PAD_SAVED] = "Сохранённый контроллер",
    [UI_MENU_TAB_AMIIBO] = "Amiibo", [UI_MENU_AMIIBO_FOLDER] = "Папка amiibo",
    [UI_MENU_AMIIBO_FOLDER_DESC] = "Какую подпапку вашей папки amiibo показывает список ниже.",
    [UI_MENU_AMIIBO_TOP] = "Верхняя папка", [UI_MENU_AMIIBO] = "Amiibo на считывателе",
    [UI_MENU_AMIIBO_DESC] = "Amiibo, которую игра найдёт, когда попросит её отсканировать. Выберите её, затем используйте пункт amiibo "
                            "в игре или поговорите с персонажем, который её просит; она сканируется каждый раз, когда игра проверяет.\n\n"
                            "Нет: игре сообщается, что считывателя NFC нет.",
    [UI_MENU_AMIIBO_NONE] = "Нет",
    [UI_MENU_AMIIBO_EMPTY] = "Файлов amiibo пока нет. Откройте папку amiibo ниже и положите в неё свои дампы меток (.bin или .nfc от "
                             "Flipper), можно по подпапкам. Они появятся здесь через несколько секунд.",
    [UI_MENU_AMIIBO_OPEN] = "Файлы amiibo", [UI_MENU_AMIIBO_OPEN_DO] = "Открыть папку",
    [UI_MENU_AMIIBO_OPEN_DESC] = "Открывает папку, из которой читаются файлы amiibo, чтобы их добавить или убрать. Главный экран программы "
                                 "установки тоже может скопировать в неё файлы или целую папку.\n\namiibo_dir в dkb.ini задаёт другую папку.",
};

static const char *const text_zh_hans[UI_TEXT_COUNT] = {
    SWKBD("文字输入", "请输入名字", "马儿", "确定", "取消", "手柄：A 确定，B 取消"),
    [UI_MENU_SPLASH_STARTING] = "正在启动",
    [UI_MENU_SPLASH_SHADERS] = "正在准备着色器",
    [UI_MENU_SPLASH_PIPELINES] = "正在构建管线",
    [UI_MENU_SPLASH_GAME] = "正在启动游戏",
    [UI_MENU_SPLASH_COUNT_SHADERS] = "着色器 %s / %s",
    [UI_MENU_SPLASH_COUNT_PIPELINES] = "管线 %s / %s",
    [UI_MENU_SPLASH_LEFT_SECONDS] = "此步骤约剩 %d 秒",
    [UI_MENU_SPLASH_LEFT_MINUTES] = "此步骤约剩 %d 分钟",
    [UI_MENU_SPLASH_VERSION] = "v%s  ·  游戏 %s",
    [UI_MENU_SPLASH_TIP_FULLSCREEN] = "F11 在窗口和全屏之间切换。",
    [UI_MENU_SPLASH_TIP_SETTINGS] = "游戏中按 F1 或 Esc 打开设置，手柄的 Home 键也可以。",
    [UI_MENU_SPLASH_TIP_OVERLAY] = "游戏中按 F10 显示性能浮层。",
    [UI_MENU_SPLASH_TIP_GRAPHICS] = "超分和 HDR 在设置的“图形”标签页里。",
    [UI_MENU_SPLASH_TIP_FRAME_RATE] = "帧率上限和帧生成在设置的“显示”标签页里。",
    [UI_MENU_SPLASH_TIP_REMAP] = "按键和键位可以在设置的“控制”标签页里重新映射。",
    [UI_MENU_SPLASH_TIP_KEPT] = "现在准备的内容会保留，下次启动更快。",
    [UI_MENU_SPLASH_TIP_TABS] = "在设置中，Q 和 E 切换标签页。",
    [UI_MENU_PAD_DEVICE] = "手柄设备", [UI_MENU_PAD_DEVICE_AUTO_FMT] = "自动：%s",
    [UI_MENU_PAD_DEVICE_DESC] = "选择使用哪个手柄。更改立即生效。\n\n新连接的手柄会自动接管。当前手柄断开时，另一个可用的手柄会接管。\n\n手动选择立即生效，并在下次启动时沿用。自动会从第一个可用的手柄开始，之后连接的手柄仍可接管。"
        "\n\n键盘和鼠标始终可用。",
    [UI_MENU_PAD_SHORTCUTS] = "手柄快捷键",
    [UI_MENU_PAD_SHORTCUTS_DESC] = "开：Plus + Minus 或 Guide/Home 打开设置，L3 + R3 切换性能浮层。\n\n关：手柄没有快捷键，所有按键都交给游戏（适用于 Steam Deck，它自带的快捷键会用到这些键）"
        "。键盘 F1 仍可打开设置。",
    [UI_MENU_PAD_FULLSCREEN_HOLD] = "全屏长按快捷键",
    [UI_MENU_PAD_FULLSCREEN_HOLD_DESC] = "关：Plus + Minus 打开或关闭设置。\n\n开：长按 Plus + Minus 0.5 秒改为切换全屏。\n\n两种模式下 Guide/Home 与键盘 F1 都可用。",
    [UI_MENU_SHORTCUT_SETTINGS_COMBO_DESC] = "同时按下当前绑定的 Plus 和 Minus 打开或关闭设置。\n\n此快捷键跟随当前的按键绑定。\n\n键盘等效键：F1。",
    [UI_MENU_SHORTCUTS] = "快捷键",
    [UI_MENU_SHORTCUT_READONLY] = "只读快捷键",
    [UI_MENU_SHORTCUT_SETTINGS] = "打开设置菜单",
    [UI_MENU_SHORTCUT_SETTINGS_DESC] = "按 Guide 或 Home 键打开或关闭设置。\n\n键盘等效键：F1。\n\n客户端或操作系统需要把这个键传给游戏。",
    [UI_MENU_SHORTCUT_FULLSCREEN] = "切换全屏",
    [UI_MENU_SHORTCUT_FULLSCREEN_DESC] = "同时按住当前显示的两个键 0.5 秒切换全屏。\n\n松开后才能再次触发。\n\n键盘等效键：F11。",
    [UI_MENU_SHORTCUT_PERFORMANCE] = "切换性能数据",
    [UI_MENU_SHORTCUT_PERFORMANCE_DESC] = "同时按下两个摇杆按下键，循环切换性能数据：关、FPS、完整、分解。\n\n此快捷键跟随当前的摇杆按下绑定。\n\n键盘等效键：F10。",
    [UI_MENU_PAD_CONNECTED] = "已连接",
    [UI_MENU_PAD_WAITING] = "连接手柄以继续",
    [UI_MENU_PAD_NONE] = "未连接手柄",
    [UI_MENU_PAD_SAVED] = "已保存的手柄",
    [UI_MENU_TITLE] = "设置",
    [UI_MENU_TAB_DISPLAY] = "显示",
    [UI_MENU_TAB_GRAPHICS] = "图形",
    [UI_MENU_TAB_GAME] = "游戏",
    [UI_MENU_TAB_SOUND] = "声音",
    [UI_MENU_TAB_CONTROLS] = "控制",
    [UI_MENU_TAB_MENU] = "菜单",
    [UI_MENU_TAB_ADVANCED] = "高级",
    [UI_MENU_CONTINUE] = "继续",
    [UI_MENU_QUIT] = "退出游戏",
    [UI_MENU_ON] = "开",
    [UI_MENU_OFF] = "关",
    [UI_MENU_AUTO] = "自动",
    [UI_MENU_IS_DEFAULT] = "默认",
    [UI_MENU_AFTER_RESTART] = "需要重启",
    [UI_MENU_SET_BY_ENV] = "已由环境变量锁定",
    [UI_MENU_SAVE_FAILED] = "无法保存设置",
    [UI_MENU_VERSION] = "DKB Recomp %s，游戏 %s",
    [UI_MENU_FULLSCREEN] = "全屏",
    [UI_MENU_FULLSCREEN_DESC] = "让游戏铺满屏幕；F11 切换。",
    [UI_MENU_WINDOW_MODE] = "窗口模式",
    [UI_MENU_WINDOW_MODE_DESC] = "F11 在窗口模式和你上次使用的全屏模式之间切换。",
    [UI_MENU_WINDOW_MODE_WINDOWED] = "窗口",
    [UI_MENU_WINDOW_MODE_BORDERLESS] = "无边框",
    [UI_MENU_WINDOW_MODE_FULLSCREEN] = "全屏",
    [UI_MENU_WINDOW_SIZE] = "窗口尺寸",
    [UI_MENU_WINDOW_SIZE_DESC] = "设置窗口模式下桌面窗口的大小。",
    [UI_MENU_WINDOW_SIZE_CUSTOM] = "自定义",
    [UI_MENU_WINDOWED_ONLY] = "仅在窗口模式下可用",
    [UI_MENU_PRESENT] = "帧同步",
    [UI_MENU_PRESENT_DESC] = "垂直同步会等待显示器刷新。\n邮箱（Mailbox）模式在支持时每次刷新显示最新的已完成帧。\n立即模式在帧准备好后立刻送出，可能出现画面撕裂。",
    [UI_MENU_PRESENT_MAILBOX] = "邮箱（Mailbox）",
    [UI_MENU_PRESENT_VSYNC] = "垂直同步",
    [UI_MENU_PRESENT_IMMEDIATE] = "立即",
    [UI_MENU_PRESENT_IN_USE] = "实际使用：%s",
    [UI_MENU_FRAME_GEN] = "帧生成（实验性）",
    [UI_MENU_FRAME_GEN_DESC] = "在游戏每两帧之间插入生成的帧，让运动更顺滑，代价是一些输入延迟。快速运动和镜头切换可能出现伪影。\n\n关：只显示游戏自身的帧，不增加延迟。自动：每次显示器刷新一帧，延后一个游戏帧显示。2 倍到 "
        "8 倍：每个游戏帧生成对应数量的帧，但不超过显示器能显示的数量。\n\n需要把帧同步设为邮箱（Mailbox）或立即。出现卡顿后，以及游戏的下一帧已在等待时，生成的帧会被跳过。",
    [UI_MENU_FRAME_GEN_2X] = "2 倍",
    [UI_MENU_FRAME_GEN_3X] = "3 倍",
    [UI_MENU_FRAME_GEN_4X] = "4 倍",
    [UI_MENU_FRAME_GEN_5X] = "5 倍",
    [UI_MENU_FRAME_GEN_6X] = "6 倍",
    [UI_MENU_FRAME_GEN_7X] = "7 倍",
    [UI_MENU_FRAME_GEN_8X] = "8 倍",
    [UI_MENU_FRAME_GEN_VSYNC] = "垂直同步下不生效",
    [UI_MENU_FRAME_GEN_BY] = "帧生成方式",
    [UI_MENU_FRAME_GEN_BY_DESC] = "内置只用画面本身生成帧。AMD FSR 3.1 还会使用场景的深度、运动和光流，占用更多 GPU 时间，且只生成 2 倍的帧。\n\nAMD 的方式需要时域超分（DLSS、FSR 3.1 或 FSR "
        "4），并且 3D 以低于输出尺寸的分辨率绘制；它无法生成的帧改用内置方式。\n\n"
        "AMD FSR 4 (ML) 使用 AMD 的机器学习帧生成，需要用你自己的 AMD 库制作的数据包（docs/dkb-framegen.md）；"
        "同样需要时域超分，首次选择后需要重新启动。",
    [UI_MENU_FRAME_GEN_BUILTIN] = "内置",
    [UI_MENU_FRAME_GEN_FSR3] = "AMD FSR 3.1", [UI_MENU_FRAME_GEN_FSR4] = "AMD FSR 4 (ML)",
    [UI_MENU_FRAME_GEN_BY_NEEDS] = "需要 DLSS、FSR 3.1 或 FSR 4，且 3D 分辨率低于输出尺寸",
    [UI_MENU_MIRROR_BUDGET] = "镜像内存上限",
    [UI_MENU_MIRROR_BUDGET_DESC] = "限制游戏内存副本（GPU 内存模式：镜像）合计占用的显存，给小显存显卡留出纹理空间。自动允许显卡显存的四分之一，最多 3 GiB；4.5 GiB 及以下的显卡取八分之一。被拒绝复制的那部分内存改由 "
        "GPU 从系统内存读取。8 GB 及以下显卡在游玩一段时间后变慢时可以试试。",
    [UI_MENU_MIRROR_BUDGET_NONE] = "不限制",
    [UI_MENU_FMT_MIB] = "%s MiB",
    [UI_MENU_LOD_BIAS] = "超分时的纹理细节（实验性）",
    [UI_MENU_LOD_BIAS_AMD] = "AMD 规则",
    [UI_MENU_LOD_BIAS_DESC] = "使用 FSR 3.1、FSR 4 或 DLSS 且 3D 场景分辨率不是“完整”时，纹理按小画面选择，超分后仍然偏软。\n\n关：沿用游戏自身的纹理细节。自动：按超分后的尺寸选择纹理，表面和上面的文字更清晰，"
        "细密图案可能更易闪烁。AMD 规则：按 AMD FSR 文档的建议，比“自动”再清晰一档，细密图案的闪烁可能更明显。使用游戏自带超分时无效。\n\n重启后生效。",
    [UI_MENU_GPU] = "显卡",
    [UI_MENU_GPU_DESC] = "选择由哪块显卡运行游戏。除非需要指定某块显卡，否则请用自动。",
    [UI_MENU_GPU_AUTO] = "自动",
    [UI_MENU_PERF_OVERLAY] = "性能浮层",
    [UI_MENU_PERF_OVERLAY_DESC] = "在右上角显示 FPS。计数器以无背景的大号数字显示。完整还会显示帧时间图表和硬件统计。分解把图表中的每一帧拆成各部分：游戏自身的工作、GPU 帧准备、按等待对象分类的等待、以及帧率上限。按 F10 "
        "循环切换。",
    [UI_MENU_PERF_OFF] = "关",
    [UI_MENU_PERF_FPS] = "FPS",
    [UI_MENU_PERF_FULL] = "完整",
    [UI_MENU_PERF_BREAKDOWN] = "分解",
    [UI_MENU_PERF_COUNTER] = "计数器",
    [UI_PERF_LINE_FPS] = "%.0f fps",
    [UI_PERF_LINE_FPS_FG] = "%.0f fps (%.0f) FG",
    [UI_PERF_FPS_LABEL] = "FPS",
    [UI_MENU_RESOLUTION_GROUP] = "分辨率",
    [UI_MENU_DISPLAY_OUTPUT] = "显示输出",
    [UI_MENU_RENDER_OPTIONS] = "渲染选项",
    [UI_MENU_OUTPUT_RES] = "渲染分辨率",
    [UI_MENU_ULTRAWIDE] = "超宽屏",
    [UI_MENU_ENABLE_ULTRAWIDE] = "启用超宽屏",
    [UI_MENU_ULTRAWIDE_DESC] = "为 21:9 和 32:9 显示器加宽游戏视野。",
    [UI_MENU_WIDE_RES] = "渲染分辨率",
    [UI_MENU_WIDE_RES_DESC] = "设置游戏画面缩放到显示器之前的渲染分辨率。更高的分辨率更清晰，但占用更多 GPU 性能和显存。\n\n启用超宽屏后才有 21:9 和 32:9 的选项。",
    [UI_MENU_HUD_POSITION] = "HUD 位置",
    [UI_MENU_HUD_POSITION_DESC] = "把角落信息放到贴近屏幕边缘，或保持在居中的 16:9 区域内。菜单和瞄准标记仍然居中。",
    [UI_MENU_HUD_EDGES] = "屏幕边缘",
    [UI_MENU_HUD_CENTERED] = "居中（16:9）",
    [UI_MENU_WIDE_DISABLED] = "请先启用超宽屏",
    [UI_MENU_OUTPUT_RES_DESC] = "游戏绘制画面和界面的尺寸。高于 1920 x 1080 时，游戏需要更多显存和 GPU 时间。更宽的尺寸（21:9）会加宽镜头视野并把 HUD 移到屏幕四角；更高的尺寸（16:10，Steam "
        "Deck）会把它移到上下边缘。",
    [UI_MENU_RENDER_SCALE] = "3D 渲染缩放",
    [UI_MENU_RENDER_SCALE_DESC] = "3D 场景相对于游戏分辨率的尺寸；游戏自带的 FSR 会把它缩放到该尺寸。高于 100 % 可平滑锯齿（超采样），但 GPU 开销很大。",
    [UI_MENU_RENDER_SCALE_GAME] = "游戏（83 %）",
    [UI_MENU_SCENE_RES] = "3D 场景分辨率",
    [UI_MENU_SCENE_RES_DESC] = "自动让游戏按负载缩放 3D 场景，通常每边缩到渲染分辨率的三分之二，再超分。完整以整个渲染分辨率绘制 3D 场景：画面更清晰，GPU 开销更高，且不使用超分和 DLSS。下次启动生效。",
    [UI_MENU_SCENE_RES_AUTO] = "自动（游戏）",
    [UI_MENU_SCENE_RES_FULL] = "完整",
    [UI_MENU_UPSCALER] = "超分方式",
    [UI_MENU_UPSCALER_DESC] = "用什么把游戏的 3D 场景放大。游戏自带保留游戏自身的超分。NVIDIA DLSS（Windows 或 Linux 版、RTX 显卡、模型位于游戏旁：nvngx_dlss.dll，Linux 上为 libnvidia-ngx-dlss.so.<版本>）、AMD FSR "
        "3.1、AMD FSR 4 和 Intel XeSS（libxess.dll 位于 dkb.exe 旁）会取代它；DLSS 下次启动生效。成品画面如何适配窗口由“窗口缩放滤镜”决定。",
    [UI_MENU_UPSCALER_GAME] = "游戏自带",
    [UI_MENU_UPSCALER_DLSS] = "NVIDIA DLSS",
    [UI_MENU_UPSCALER_FSR3] = "AMD FSR 3.1",
    [UI_MENU_UPSCALER_FSR4] = "AMD FSR 4", [UI_MENU_UPSCALER_XESS] = "Intel XeSS",
    [UI_MENU_DLSS_NOT_IN_BUILD] = "DLSS 需要 Windows 或 Linux 版本",
    [UI_MENU_PRESET] = "性能预设",
    [UI_MENU_PRESET_DESC] = "为一类电脑设定渲染分辨率、超分、纹理压缩和帧生成。推荐会按显存、内存和处理器数量选择档位。手动设置的选项优先于预设。下次启动生效。",
    [UI_MENU_PRESET_CUSTOM] = "自定义",
    [UI_MENU_PRESET_RECOMMENDED] = "推荐",
    [UI_MENU_PRESET_MINIMUM] = "1 最低",
    [UI_MENU_PRESET_LOW] = "2 低",
    [UI_MENU_PRESET_MEDIUM] = "3 中",
    [UI_MENU_PRESET_HIGH] = "4 高",
    [UI_MENU_PRESET_ULTRA] = "5 极高",
    [UI_MENU_PRESET_DECK_ACTIVE] = "掌机配置已启用",
    [UI_MENU_PRESET_DECK_DESC] = "掌机配置（device_profile）有自己的默认值。可以单独调整各项设置。要使用性能预设，请把 device_profile 设为 desktop 并重启。",
    [UI_MENU_DLSS_MODE] = "超分质量模式",
    [UI_MENU_DLSS_MODE_DESC] = "DLSS、FSR 3.1 或 FSR 4 把 3D 场景放大的程度：DLAA 以输出尺寸绘制，超高性能只以三分之一绘制。仅在 3D 场景分辨率为自动时使用。下次启动生效。",
    [UI_MENU_DLSS_MODE_DLAA] = "DLAA（原生）",
    [UI_MENU_DLSS_MODE_QUALITY] = "质量",
    [UI_MENU_DLSS_MODE_BALANCED] = "均衡",
    [UI_MENU_DLSS_MODE_PERFORMANCE] = "性能",
    [UI_MENU_DLSS_MODE_ULTRA_PERF] = "超高性能",
    [UI_MENU_DLSS_PRESET] = "DLSS 模型",
    [UI_MENU_DLSS_PRESET_DESC] = "选择由哪个 DLSS 模型进行超分。“自动”使用 Transformer 模型 K，超高性能模式下使用 L。J 和 K 是 DLSS 4 的 Transformer 模型，L 和 M 是 DLSS 4.5 的；M 更锐利，但 GPU 耗时约为 K 的三倍。下次超分时生效。",
    [UI_MENU_DLSS_PRE_TONEMAP] = "色调映射前 DLSS",
    [UI_MENU_DLSS_PRE_TONEMAP_DESC] = "在泛光与色调映射之前直接超分原始 3D 光照画面，再以完整输出分辨率运行后续特效。可减少 SDR 与 HDR 下的高光闪烁、噪点与暗边拖影，代价是略微增加 GPU 与显存开销。",
    [UI_MENU_DLSS_PRE_TONEMAP_DOF] = "背景虚化（景深）",
    [UI_MENU_DLSS_PRE_TONEMAP_DOF_DESC] = "开启色调映射前 DLSS 时，决定日常背景虚化的执行时机。“在 DLSS 之前”保持游戏原有顺序、前景边缘更平滑；“在 DLSS 之后”先超分清晰 3D 画面，再于输出分辨率虚化背景。",
    [UI_MENU_DLSS_PRE_TONEMAP_DOF_PRE] = "在 DLSS 之前",
    [UI_MENU_DLSS_PRE_TONEMAP_DOF_POST] = "在 DLSS 之后",
    [UI_MENU_FILTER] = "窗口缩放滤镜",
    [UI_MENU_FILTER_DESC] = "成品画面如何缩放到窗口，与所选超分方式无关。默认的 AMD FSR 1 在窗口大于画面时用 AMD 的边缘自适应放大；线性最朴素也最柔和；Catmull-Rom 和 Lanczos 保留更多边缘，"
        "Lanczos 最强。这三种在任何窗口尺寸下都会按“锐度”锐化，并对游戏自带的 HDR 画面生效。窗口小于画面时，按每个窗口像素覆盖的像素做滤波。",
    [UI_MENU_FILTER_LINEAR] = "线性",
    [UI_MENU_FILTER_CATMULL_ROM] = "Catmull-Rom",
    [UI_MENU_FILTER_LANCZOS] = "Lanczos",
    [UI_MENU_FILTER_FSR1] = "AMD FSR 1",
    [UI_MENU_FILTER_SHARPNESS_ONLY] = "窗口 = 输出：只影响锐度",
    [UI_MENU_ASPECT] = "显示缩放",
    [UI_MENU_ASPECT_DESC] = "默认保持游戏画面比例，需要时加黑边。\n拉伸填满会占满整个窗口或屏幕；只有比例不同时画面才会变形。",
    [UI_MENU_ASPECT_FIT] = "默认",
    [UI_MENU_ASPECT_STRETCH] = "拉伸填满",
    [UI_MENU_FOV] = "视野",
    [UI_MENU_FOV_DESC] = "按原始角度的百分比调整镜头视野。100% 为游戏默认视野。",
    [UI_MENU_SHARPNESS] = "锐度",
    [UI_MENU_SHARPNESS_DESC] = "在成品画面缩放到窗口时进行锐化：使用 AMD FSR 1 且处于放大时生效，使用线性、Catmull-Rom 或 Lanczos 时任何窗口尺寸都生效，输出尺寸相同也算。0 表示关闭。过高会在边缘出现光晕。",
    [UI_MENU_SHARPNESS_NO_EFFECT] = "当前缩放滤镜下无效：请换一个",
    [UI_MENU_NO_UPSCALING] = "需要更小的游戏画面",
    [UI_MENU_SMAA] = "抗锯齿",
    [UI_MENU_SMAA_DESC] = "平滑游戏画面和 HUD 的锯齿。档位越高占用 GPU 时间越多；FXAA 最快，也最柔和。",
    [UI_MENU_SMAA_LOW] = "低",
    [UI_MENU_SMAA_MEDIUM] = "中",
    [UI_MENU_SMAA_HIGH] = "高",
    [UI_MENU_SMAA_FXAA] = "FXAA（最快）",
    [UI_MENU_AO] = "环境光遮蔽",
    [UI_MENU_AO_DESC] = "根据场景深度在角落、物体下方和凹槽中加上柔和的接触阴影。中以一半分辨率计算；高占用更多 GPU 时间。",
    [UI_MENU_DRAW_DISTANCE] = "装饰物距离",
    [UI_MENU_DRAW_DISTANCE_DESC] = "草、杂草、花和小石头绘制到多远。越低 CPU 和 GPU 负担越轻（一半距离时绘制调用约少四成），装饰物在更近处出现；越高则显示得更远。\n\n重启后生效。",
    [UI_MENU_SHADOW_HIGH] = "高分辨率阴影",
    [UI_MENU_SHADOW_HIGH_DESC] = "把太阳阴影画进宽高各两倍的阴影贴图（细节为四倍）：阴影边缘更清晰、闪烁更少，只多用一点 GPU 时间和约 50 MB 显存。\n\n重启后生效。",
    [UI_MENU_SHADOW_FAR] = "远处阴影",
    [UI_MENU_SHADOW_FAR_DESC] = "把太阳阴影贴图覆盖的距离加倍，从 350 米到 700 米。同一张阴影贴图要覆盖两倍的距离，所以 40 米以外的阴影会更柔和：建议同时开启高分辨率阴影。\n\n重启后生效。",
    [UI_MENU_HUD_MINIMAL] = "精简 HUD",
    [UI_MENU_HUD_MINIMAL_DESC] = "隐藏计数器（金币、筹码、道具、返回气球和生命瓶），保留爱心、目标和按键提示：画面更干净，也减少 OLED 和等离子屏幕烙印的风险。\n\n重启后生效。",
    [UI_MENU_HUD_COUNTERS] = "HUD 计数器",
    [UI_MENU_HUD_COUNTERS_DESC] = "“动态”会让计数器（金币、筹码、道具、返回气球、生命瓶和肾上腺素瓶、炮筒）淡出，数字变化时各自重新显示 4 秒。“隐藏”则一直不显示。\n\n立即生效。",
    [UI_MENU_HUD_OBJECTIVE] = "HUD 目标",
    [UI_MENU_HUD_OBJECTIVE_DESC] = "“动态”会让目标栏淡出，文字变化时重新显示 8 秒。“隐藏”则一直不显示。\n\n立即生效。",
    [UI_MENU_HUD_HEARTS] = "HUD 爱心",
    [UI_MENU_HUD_HEARTS_DESC] = "“动态”会让爱心淡出，受伤后以及生命值偏低期间重新显示（受伤后 4 秒）。“隐藏”则一直不显示。\n\n立即生效。",
    [UI_MENU_HUD_SHOWN] = "始终显示",
    [UI_MENU_HUD_DYNAMIC] = "动态",
    [UI_MENU_HUD_HIDDEN] = "隐藏",
    [UI_MENU_CRT] = "CRT 滤镜",
    [UI_MENU_CRT_DESC] = "让成品画面（包括游戏 HUD）呈现 CRT 屏幕的观感。本菜单和浮层保持干净。立即生效。\n\n关：不增加额外通道和内存。Lottes 栅格式：Timothy Lottes 的 crt-lottes，"
        "平面栅格荫罩（类似 PVM 的观感，不是标定模型）。Lottes 家用电视：同一着色器，带弧面、荫罩和光束光晕。Hyllian Fast：Hyllian 的 crt-hyllian-fast，"
        "扫描线加品红与绿色荫罩。zfast CRT：Greg Hogan 的 zfast，扫描线更柔和，单色栅格荫罩。\n\n这些是 SDR 滤镜：游戏自带 HDR 开启时会被跳过，选择仍会保留。",
    [UI_MENU_CRT_LOTTES_GRILLE] = "Lottes 栅格式",
    [UI_MENU_CRT_LOTTES_TV] = "Lottes 家用电视",
    [UI_MENU_CRT_HYLLIAN] = "Hyllian Fast",
    [UI_MENU_CRT_ZFAST] = "zfast CRT",
    [UI_MENU_CRT_NATIVE_HDR] = "游戏自带 HDR 下跳过",
    [UI_MENU_CRT_LINES] = "CRT 扫描线数",
    [UI_MENU_CRT_LINES_DESC] = "画面绘制其上的虚拟 CRT 屏幕行数，不是渲染分辨率。最多为窗口高度的一半；宽度按画面比例。窗口高度不是行数的整数倍时可能出现摩尔纹。",
    [UI_MENU_CRT_LINES_240] = "240",
    [UI_MENU_CRT_LINES_480] = "480",
    [UI_MENU_CRT_LINES_720] = "720",
    [UI_MENU_COLOR] = "色彩",
    [UI_MENU_COLOR_PRESET] = "色彩配置",
    [UI_MENU_COLOR_PRESET_DESC] = "游戏默认使用原始色彩。\n鲜艳（OLED）增强对比度和色彩。\n清晰让画面稍亮、更鲜明。\n\n调整任一滑块都会把配置切换为自定义。",
    [UI_MENU_COLOR_DEFAULT] = "游戏默认",
    [UI_MENU_COLOR_VIVID] = "鲜艳（OLED）",
    [UI_MENU_COLOR_CLARITY] = "清晰",
    [UI_MENU_COLOR_CUSTOM] = "自定义",
    [UI_MENU_COLOR_BRIGHTNESS] = "亮度",
    [UI_MENU_COLOR_BRIGHTNESS_DESC] = "让画面更亮或更暗。默认 0%。",
    [UI_MENU_COLOR_CONTRAST] = "对比度",
    [UI_MENU_COLOR_CONTRAST_DESC] = "数值越高，暗部越暗、亮部越亮。默认 100%。",
    [UI_MENU_COLOR_SATURATION] = "饱和度",
    [UI_MENU_COLOR_SATURATION_DESC] = "数值越高色彩越鲜艳。默认 100%。",
    [UI_MENU_COLOR_GAMMA] = "伽马",
    [UI_MENU_COLOR_GAMMA_DESC] = "低于 1.00 会提亮阴影和中间调，高于 1.00 会把它们压暗。",
    [UI_MENU_HDR_GROUP] = "HDR（实验性）",
    [UI_MENU_HDR] = "HDR 输出",
    [UI_MENU_HDR_DESC] = "在 HDR 显示器上提亮游戏 SDR 画面中的高光。\n\n请先在系统显示设置中启用 HDR。",
    [UI_MENU_HDR_NATIVE] = "游戏自带 HDR",
    [UI_MENU_HDR_NATIVE_DESC] = "在 3.2.0 更新中使用游戏自身的 HDR。高光随峰值亮度提升，最高 1400 尼特。此模式会禁用 FSR 1、SMAA 和色彩调整。",
    [UI_MENU_HDR_PEAK] = "峰值亮度",
    [UI_MENU_HDR_PEAK_DESC] = "按显示器的峰值亮度（尼特）设置最亮的高光。",
    [UI_MENU_HDR_GAME] = "游戏亮度",
    [UI_MENU_HDR_GAME_DESC] = "设置游戏和 HUD 中普通白色的亮度。画面显得太暗时调高。",
    [UI_MENU_HDR_UI] = "设置菜单亮度",
    [UI_MENU_HDR_UI_DESC] = "设置本设置菜单中白色的亮度。游戏 HUD 跟随“游戏亮度”。",
    [UI_MENU_FRAME_RATE_GROUP] = "帧率",
    [UI_MENU_FPS_LIMIT] = "帧率上限",
    [UI_MENU_DKB_FPS_LIMIT_DESC] = "限制游戏的帧率。跟随显示器刷新会使用显示器当前的刷新率。",
    [UI_MENU_FPS_LIMIT_DESC] = "游戏每秒最多绘制的帧数。高于 60 属实验性，需要开启“游戏速度跟随真实时间”。无限制属实验性。",
    [UI_MENU_FPS_30] = "30 FPS",
    [UI_MENU_FPS_40] = "40 FPS",
    [UI_MENU_FPS_45] = "45 FPS",
    [UI_MENU_FPS_60] = "60 FPS",
    [UI_MENU_FPS_90] = "90 FPS",
    [UI_MENU_FPS_120] = "120 FPS",
    [UI_MENU_FPS_144] = "144 FPS",
    [UI_MENU_FPS_DISPLAY] = "跟随显示器刷新",
    [UI_MENU_FPS_DISPLAY_HZ] = "跟随显示器刷新（%.0f Hz）",
    [UI_MENU_FPS_MATCH] = "匹配显示器（整除）",
    [UI_MENU_FPS_MATCH_HZ] = "匹配显示器（%.0f FPS）",
    [UI_MENU_FPS_UNLIMITED] = "无限制",
    [UI_MENU_FPS_NEEDS_REALTIME] = "请开启“允许更高帧率”并重启",
    [UI_MENU_REALTIME] = "游戏速度跟随真实时间",
    [UI_MENU_REALTIME_DESC] = "按真实时间推进游戏，慢帧不会让游戏变慢。",
    [UI_MENU_DKB_REALTIME] = "允许更高帧率",
    [UI_MENU_DKB_REALTIME_DESC] = "解锁“帧率上限”设置，包括高于 60 FPS 的帧率。游戏计时会随 FPS 变化自适应。此模式属实验性。",
    [UI_MENU_ANTILAG] = "AMD Anti-Lag 2（实验性）",
    [UI_MENU_ANTILAG_DESC] = "AMD 显卡：每帧尽可能晚开始，以降低输入延迟。仅在驱动支持时显示。",
    [UI_MENU_REFLEX] = "NVIDIA Reflex",
    [UI_MENU_REFLEX_DESC] = "NVIDIA 显卡：每帧尽可能晚开始，以降低输入延迟。不与帧生成同时使用。仅在驱动支持时显示。",
    [UI_MENU_REFLEX_ON] = "开", [UI_MENU_REFLEX_BOOST] = "开 + Boost",
    [UI_MENU_REFLEX2] = "NVIDIA Reflex 2 (Frame Warp)",
    [UI_MENU_REFLEX2_DESC] = "NVIDIA 显卡 (nvngx_latewarp.dll)：在显示前根据最新鼠标转向重投影画面。与 Reflex 1 互斥，"
                             "不与帧生成同时使用。",
    [UI_MENU_CLOTH_REALTIME] = "布料跟随真实时间",
    [UI_MENU_CLOTH_REALTIME_DESC] = "布料和头发也按真实时间推进。",
    [UI_MENU_HIGHFPS_FIX] = "高帧率修正",
    [UI_MENU_HIGHFPS_FIX_DESC] = "修正高于 30 帧时出错的物理，以及高于 60 帧时保持半透明或不可见的物体。",
    [UI_MENU_GAME_LANG] = "游戏语言",
    [UI_MENU_GAME_LANG_DESC] = "游戏文本和语音的语言。",
    [UI_MENU_GAME_LANG_AUTO] = "自动",
    [UI_MENU_OPERATION_MODE] = "主机模式",
    [UI_MENU_OPERATION_MODE_DESC] = "选择游戏使用哪种 Switch 模式。底座为电视配置，掌机为便携配置。",
    [UI_MENU_MODE_DOCKED] = "底座",
    [UI_MENU_MODE_HANDHELD] = "掌机",
    [UI_MENU_ASSUME_FOCUS] = "后台继续运行",
    [UI_MENU_ASSUME_FOCUS_DESC] = "使用其他窗口时让游戏继续运行。关闭后切走即暂停。\n\n在加载过程中暂停可能导致加载无法完成。",
    [UI_MENU_VOLUME] = "音量",
    [UI_MENU_VOLUME_DESC] = "调整游戏总音量。设为 0% 即静音。", [UI_MENU_MUSIC_VOLUME] = "音乐音量", [UI_MENU_MUSIC_VOLUME_DESC] = "只调整音乐，在总音量之下。设为 0 时关闭音乐，音效和语音保留。",
    [UI_MENU_AUDIO_CHANNELS] = "音频输出",
    [UI_MENU_AUDIO_CHANNELS_DESC] = "选择立体声或 5.1 环绕声。默认音频设备支持至少六个声道时，自动会使用 5.1。",
    [UI_MENU_CHANNELS_AUTO] = "自动",
    [UI_MENU_CHANNELS_STEREO] = "立体声",
    [UI_MENU_CHANNELS_51] = "5.1 环绕声",
    [UI_MENU_CONTROLLER] = "手柄",
    [UI_MENU_MOUSE_KEYBOARD] = "鼠标和键盘",
    [UI_MENU_MOTION] = "体感控制",
    [UI_MENU_MOTION_DESC] = "用手柄的陀螺仪瞄准。",
    [UI_MENU_GYRO_CALIBRATION] = "陀螺仪偏置校准",
    [UI_MENU_GYRO_CALIBRATION_DESC] = "减去下面校准行测得的手柄静止偏移。关闭时测量值仍然保留。",
    [UI_MENU_GYRO_CALIBRATE] = "校准陀螺仪",
    [UI_MENU_GYRO_CALIBRATE_DESC] = "测量并消除陀螺仪的静止偏移。请放下手柄或保持静止两秒。",
    [UI_MENU_GYRO_CALIBRATE_WAIT] = "校准中...",
    [UI_MENU_GYRO_CALIBRATED] = "%s，已校准",
    [UI_MENU_GYRO_CALIBRATE_FAILED] = "校准失败",
    [UI_MENU_GYRO_CALIBRATE_MOVED] = "手柄移动了：请保持静止后重试",
    [UI_MENU_GYRO_AUTO_BIAS] = "静止时学习陀螺仪漂移",
    [UI_MENU_GYRO_AUTO_BIAS_DESC] = "手柄平放在桌上不动时测量陀螺仪的剩余漂移并将其减去。适用于校准后准星仍缓慢漂移的情况。"
                                    "手持时不会测量。实验性功能。",
    [UI_MENU_RUMBLE_STRENGTH] = "振动强度",
    [UI_MENU_RUMBLE_STRENGTH_DESC] = "手柄振动的强度。",
    [UI_MENU_RUMBLE_CURVE] = "振动曲线",
    [UI_MENU_RUMBLE_CURVE_DESC] = "数值越低，细微的振动越容易感觉到。",
    [UI_MENU_RUMBLE_TRIGGERS] = "扳机振动（Xbox）",
    [UI_MENU_RUMBLE_TRIGGERS_DESC] = "在支持的 Xbox 手柄上启用扳机振动。",
    [UI_MENU_RENHDRUM] = "精细触觉（RenHDrum）",
    [UI_MENU_RENHDRUM_DESC] = "通过 RenHDrum 在 DualSense、Switch Pro 和 Xbox 手柄上播放游戏的 HD 振动。“自动”会在 RenHDrum 库位于游戏目录中时使用它（安装程序会下载）；“关”则从不加载，例如第三方 Switch Pro 手柄出现异常时。下次启动生效。",
    [UI_MENU_RENHDRUM_SPEAKER] = "手柄扬声器音量（DualSense）",
    [UI_MENU_RENHDRUM_SPEAKER_DESC] = "RenHDrum 精细触觉使用的 DualSense 手柄扬声器音量。设为 0% 可静音手柄扬声器，同时保留触觉振动和自适应扳机。",
    [UI_MENU_SWITCH2] = "Switch 2 手柄（蓝牙）",
    [UI_MENU_SWITCH2_DESC] = "通过蓝牙连接 Joy-Con 2 和 Pro Controller 2，支持 HD 振动。配对时请在游戏运行时按住手柄的 Sync 键；之后按任意键即可重新连接。通过 USB 连接时无需此设置。"
        "下次启动生效。",
    [UI_MENU_PAD_LIBUSB] = "Switch 2 手柄（USB / libusb）",
    [UI_MENU_PAD_LIBUSB_DESC] = "控制 SDL 的 libusb 后端，用于在无 Steam 时通过 USB 唤醒 Switch 2 手柄和 Nintendo GameCube 适配器。“自动”在 Windows 上仅当启动时已连接此类手柄才启用，避免部分 XInput 手柄卡死；“开”始终启用以支持热插拔；“关”从不加载 libusb。下次启动生效。",
    [UI_MENU_PAD_LAYOUT] = "按键布局",
    [UI_MENU_PAD_LAYOUT_DESC] = "自动会为 Nintendo 风格手柄选 Nintendo，其余选 Xbox。\nNintendo 用右侧按键作 A。\nXbox 用下方按键作 A。\nXbox 提示沿用 Nintendo 位置、Xbox "
        "标签。\n\n你重新映射过的按键仍显示游戏原始的提示。",
    [UI_MENU_PAD_LAYOUT_AUTO] = "自动",
    [UI_MENU_PAD_LAYOUT_NINTENDO] = "Nintendo（A 在右）",
    [UI_MENU_PAD_LAYOUT_XBOX] = "Xbox（A 在下）",
    [UI_MENU_PAD_LAYOUT_XBOX_PROMPTS] = "Xbox 提示（A 在右）",
    [UI_MENU_PAD_LAYOUT_IN_USE] = "实际使用：%s",
    [UI_MENU_PAD_LAYOUT_PROMPTS_MISSING] = "缺少提示文件：请重新运行安装程序",
    [UI_MENU_PAD_LAYOUT_PROMPTS_RESTART] = "重启后提示才会改变",
    [UI_MENU_STICK_DEADZONE] = "摇杆死区",
    [UI_MENU_STICK_DEADZONE_DESC] = "设置摇杆需要移动多远才开始响应。角色或镜头自行偏移时调高。",
    [UI_MENU_TRIGGER_THRESHOLD] = "扳机阈值",
    [UI_MENU_TRIGGER_THRESHOLD_DESC] = "ZL 和 ZR 需要按下多深才算按下。数值越低，响应越早。",
    [UI_MENU_PAD_BACKGROUND] = "后台接收手柄输入",
    [UI_MENU_PAD_BACKGROUND_DESC] = "开：其他窗口在前台时手柄仍可操作。\n\n关：窗口不在前台时游戏忽略手柄，与键盘一致。窗口恢复时按住的按键在松开后才算一次。",
    [UI_MENU_MOUSE_CAMERA] = "鼠标直接控制镜头",
    [UI_MENU_MOUSE_CAMERA_DESC] = "鼠标移动直接转动跟随镜头。其他镜头模式把鼠标移动当作摇杆输入。",
    [UI_MENU_MOUSE_SENS] = "鼠标灵敏度",
    [UI_MENU_MOUSE_SENS_DESC] = "设置移动鼠标时镜头转动的幅度。",
    [UI_BINDS_HELP_KEYS] = "点击一个绑定或按 Enter，然后按下按键或鼠标键。Delete 或 Backspace 清除。已被使用的键会移到新的动作上。",
    [UI_BINDS_HELP_PAD] = "在绑定上按 A，然后按下手柄按键。X 清除。已被使用的键会互换。左摇杆移动，右摇杆控制镜头。",
    [UI_BINDS_COL_KEY1] = "主键",
    [UI_BINDS_COL_KEY2] = "副键",
    [UI_BINDS_GROUP_BUTTONS] = "按键",
    [UI_BINDS_GROUP_MOVE] = "移动",
    [UI_BINDS_GROUP_CAMERA] = "镜头",
    [UI_BINDS_PRESS_KEY] = "为 %s 按下按键或鼠标键",
    [UI_BINDS_PRESS_PAD] = "为 %s 按下手柄按键",
    [UI_BINDS_CANCEL_HINT] = "Esc 取消，或等待 %d 秒",
    [UI_BINDS_TAKEN] = "%s 已从 %s 移走",
    [UI_BINDS_SWAPPED] = "%s 已与 %s 交换",
    [UI_BINDS_SET] = "绑定对象", [UI_BINDS_SET_PLAY] = "游戏", [UI_BINDS_SET_MAP] = "地图",
    [UI_BINDS_SET_DESC] = "“游戏”是常规绑定。“地图”是第二套绑定，只在 3D 地图界面打开时生效。",
    [UI_BINDS_HELP_MAP] = "仅在地图打开时生效。显示“与游戏相同”的行沿用游戏中的绑定；按 Delete 或 Backspace 可让该行恢复。分配给地图行的按键会从该界面的其他行中移走。",
    [UI_BINDS_SAME] = "与游戏相同",
    [UI_BINDS_RESET] = "重置所有绑定",
    [UI_BINDS_RESET_DESC] = "恢复默认的键盘和手柄按键。上方的按键布局重新生效：重新映射过的手柄按键会保留到这次重置为止。",
    [UI_BIND_A] = "A",
    [UI_BIND_B] = "B",
    [UI_BIND_X] = "X",
    [UI_BIND_Y] = "Y",
    [UI_BIND_LCLICK] = "左摇杆按下",
    [UI_BIND_RCLICK] = "右摇杆按下",
    [UI_BIND_L] = "L",
    [UI_BIND_R] = "R",
    [UI_BIND_ZL] = "ZL",
    [UI_BIND_ZR] = "ZR",
    [UI_BIND_PLUS] = "Plus",
    [UI_BIND_MINUS] = "Minus",
    [UI_BIND_LEFT] = "十字键左",
    [UI_BIND_UP] = "十字键上",
    [UI_BIND_RIGHT] = "十字键右",
    [UI_BIND_DOWN] = "十字键下",
    [UI_BIND_LSTICK_LEFT] = "向左移动",
    [UI_BIND_LSTICK_UP] = "向前移动",
    [UI_BIND_LSTICK_RIGHT] = "向右移动",
    [UI_BIND_LSTICK_DOWN] = "向后移动",
    [UI_BIND_RSTICK_LEFT] = "镜头左转",
    [UI_BIND_RSTICK_UP] = "镜头上转",
    [UI_BIND_RSTICK_RIGHT] = "镜头右转",
    [UI_BIND_RSTICK_DOWN] = "镜头下转",
    [UI_BIND_DESC_A] = "互动、拾取、对话。",
    [UI_BIND_DESC_B] = "奔跑、取消、返回。",
    [UI_BIND_DESC_X] = "跳跃。",
    [UI_BIND_DESC_Y] = "攻击。",
    [UI_BIND_DESC_LCLICK] = "下蹲。",
    [UI_BIND_DESC_RCLICK] = "第一人称视角。",
    [UI_BIND_DESC_L] = "能力。",
    [UI_BIND_DESC_R] = "投掷武器。",
    [UI_BIND_DESC_ZL] = "盾牌、锁定。",
    [UI_BIND_DESC_ZR] = "弓箭。",
    [UI_BIND_DESC_PLUS] = "菜单、道具袋。",
    [UI_BIND_DESC_MINUS] = "地图。",
    [UI_BIND_DESC_DPAD] = "快捷选择。",
    [UI_BIND_DESC_MOVE] = "像左摇杆一样移动 DK。手柄左摇杆始终可用。",
    [UI_BIND_DESC_CAMERA] = "像右摇杆一样转动镜头。鼠标和手柄右摇杆始终可用。",
    [UI_DKB_BIND_A] = "跳跃。在菜单中确认选择。",
    [UI_DKB_BIND_B] = "向下出拳。在菜单中返回。",
    [UI_DKB_BIND_X] = "向上出拳。",
    [UI_DKB_BIND_Y] = "向前出拳，或挥动手中的地形块。",
    [UI_DKB_BIND_LCLICK] = "执行《蕉力全开》控制设置中分配给左摇杆按下的动作。",
    [UI_DKB_BIND_RCLICK] = "执行《蕉力全开》控制设置中分配给右摇杆按下的动作。",
    [UI_DKB_BIND_L] = "按住吹口哨，显示通往目标的路线。",
    [UI_DKB_BIND_R] = "使用拍手收集附近的物品，并让隐藏物体显形。",
    [UI_DKB_BIND_ZL] = "向前翻滚；抱着地形块时改为草皮冲浪。",
    [UI_DKB_BIND_ZR] = "抓起一块地形，或把抱着的地形块扔出去。",
    [UI_DKB_BIND_PLUS] = "打开暂停菜单。",
    [UI_DKB_BIND_MINUS] = "打开地图。",
    [UI_DKB_BIND_LEFT] = "切换到上一个已解锁的蕉力全开形态。",
    [UI_DKB_BIND_UP] = "打开技能菜单。",
    [UI_DKB_BIND_RIGHT] = "切换到下一个已解锁的蕉力全开形态。",
    [UI_DKB_BIND_DOWN] = "可用时打开拍照模式。",
    [UI_DKB_BIND_MOVE] = "让咚奇刚朝这个方向移动。",
    [UI_DKB_BIND_CAMERA] = "让镜头朝这个方向转动。",
    [UI_KEY_SPACE] = "空格",
    [UI_KEY_TAB] = "Tab",
    [UI_KEY_LSHIFT] = "左 Shift",
    [UI_KEY_LCTRL] = "左 Ctrl",
    [UI_KEY_UP] = "上方向键",
    [UI_KEY_DOWN] = "下方向键",
    [UI_KEY_LEFT] = "左方向键",
    [UI_KEY_RIGHT] = "右方向键",
    [UI_KEY_MOUSE_L] = "鼠标左键",
    [UI_KEY_MOUSE_R] = "鼠标右键",
    [UI_KEY_MOUSE_M] = "鼠标中键",
    [UI_KEY_MOUSE_X1] = "鼠标 4",
    [UI_KEY_MOUSE_X2] = "鼠标 5",
    [UI_KEY_ENTER] = "Enter",
    [UI_KEY_BACKSPACE] = "退格",
    [UI_KEY_RSHIFT] = "右 Shift",
    [UI_KEY_RCTRL] = "右 Ctrl",
    [UI_KEY_LALT] = "Alt",
    [UI_KEY_CAPSLOCK] = "大写锁定",
    [UI_KEY_INSERT] = "Insert",
    [UI_KEY_DELETE] = "Delete",
    [UI_KEY_HOME] = "Home",
    [UI_KEY_END] = "End",
    [UI_KEY_PAGEUP] = "Page Up",
    [UI_KEY_PAGEDOWN] = "Page Down",
    [UI_KEY_NUM_FMT] = "数字键 %s",
    [UI_KEY_WHEEL_UP] = "滚轮向上", [UI_KEY_WHEEL_DOWN] = "滚轮向下",
    [UI_PAD_SOUTH] = "下方按键",
    [UI_PAD_EAST] = "右侧按键",
    [UI_PAD_WEST] = "左侧按键",
    [UI_PAD_NORTH] = "上方按键",
    [UI_PAD_LSTICK] = "左摇杆",
    [UI_PAD_RSTICK] = "右摇杆",
    [UI_PAD_L] = "左肩键",
    [UI_PAD_R] = "右肩键",
    [UI_PAD_START] = "Start",
    [UI_PAD_BACK] = "Back",
    [UI_PAD_DPAD_LEFT] = "十字键左",
    [UI_PAD_DPAD_UP] = "十字键上",
    [UI_PAD_DPAD_RIGHT] = "十字键右",
    [UI_PAD_DPAD_DOWN] = "十字键下",
    [UI_PAD_ZL] = "左扳机",
    [UI_PAD_ZR] = "右扳机",
    [UI_PAD_LPADDLE1] = "左背键",
    [UI_PAD_RPADDLE1] = "右背键",
    [UI_PAD_LPADDLE2] = "左背键 2",
    [UI_PAD_RPADDLE2] = "右背键 2",
    [UI_PAD_TOUCHPAD] = "触摸板",
    [UI_PAD_CROSS] = "×",
    [UI_PAD_CIRCLE] = "○",
    [UI_PAD_SQUARE] = "□",
    [UI_PAD_TRIANGLE] = "△",
    [UI_MENU_MENU_LANG] = "设置语言",
    [UI_MENU_MENU_LANG_DESC] = "设置设置菜单和性能浮层的语言。跟随系统时，系统语言为中文就用中文，为俄语就用俄语，其余用英语。",
    [UI_MENU_MENU_LANG_AUTO] = "跟随系统",
    [UI_MENU_THEME] = "菜单主题",
    [UI_MENU_THEME_DK] = "咚奇刚",
    [UI_MENU_THEME_CLASSIC] = "经典",
    [UI_MENU_THEME_DESC] = "选择咚奇刚主题，或经典绿金主题。",
    [UI_MENU_HINT] = "启动提示",
    [UI_MENU_HINT_TEXT] = "F1 或 减号 + 加号：设置与退出游戏",
    [UI_MENU_STALE_BUILD] = "此游戏由 %s 版本构建，而安装程序为 %s。请重新运行安装程序以更新游戏。",
    [UI_MENU_HINT_DESC] = "游戏启动后的几秒内显示如何打开设置菜单。",
    [UI_MENU_ADV_WARNING] = "这些设置用于测试和排查问题。只有明确知道原因时才修改。",
    [UI_MENU_GROUP_SCHED] = "调度",
    [UI_MENU_GROUP_SHADERS] = "着色器与管线",
    [UI_MENU_GROUP_TEXMEM] = "纹理与内存",
    [UI_MENU_GROUP_FIXES] = "渲染修正",
    [UI_MENU_GROUP_VULKAN] = "Vulkan",
    [UI_MENU_GROUP_DIAG] = "诊断",
    [UI_MENU_ASYNC_PREEMPT] = "虚拟核心抢占",
    [UI_MENU_ASYNC_PREEMPT_DESC] = "允许一个游戏线程打断同一虚拟核心上的另一个线程。",
    [UI_MENU_PREEMPT_OFF] = "关",
    [UI_MENU_PREEMPT_ON] = "开",
    [UI_MENU_PREEMPT_INHERIT] = "仅继承",
    [UI_MENU_REPLAY_ASYNC] = "GPU 帧准备独立线程",
    [UI_MENU_REPLAY_ASYNC_DESC] = "在单独的线程上为 GPU 准备帧，而不是在游戏线程上。最多增加一帧延迟。",
    [UI_MENU_REPLAY_THREADS] = "录制大型渲染通道的线程",
    [UI_MENU_REPLAY_THREADS_DESC] = "用这么多个线程同时录制大型渲染通道的绘制。自动在 12 个及以上的逻辑处理器上用 6 个线程，6 到 11 个时用 4 个（仅限 AMD 专有驱动或 RADV 上的独立显卡，这里做过实测）；关则用单线程录制。"
        "核心多的 CPU 在复杂场景中更快。",
    [UI_MENU_TIMER_1MS] = "Windows 1 ms 定时器",
    [UI_MENU_TIMER_1MS_DESC] = "把系统定时器精度提高到 1 ms，让帧节奏更平稳。",
    [UI_MENU_PIPE_WAIT] = "等待绘制的处理",
    [UI_MENU_PIPE_WAIT_DESC] = "默认保留当前调度，为等待中的绘制预留一个工作线程；旧（绘制）沿用之前的调度。",
    [UI_MENU_PIPE_WAIT_DEFAULT] = "默认",
    [UI_MENU_PIPE_WAIT_DRAW] = "旧（绘制）",
    [UI_MENU_PIPE_SKIP] = "建管线时跳过的绘制",
    [UI_MENU_PIPE_SKIP_DESC] = "哪些绘制会被丢弃，而不是等待它的管线。",
    [UI_MENU_PIPE_SKIP_STRICT] = "严格",
    [UI_MENU_PIPE_SKIP_ANY] = "任意",
    [UI_MENU_PIPE_SKIP_FULLSCREEN] = "全屏通道",
    [UI_MENU_LIB_PREBUILD] = "着色阶段库预构建",
    [UI_MENU_LIB_PREBUILD_DESC] = "在后台提前构建着色器阶段库。",
    [UI_MENU_LIB_PREBUILD_THREADS] = "阶段库预构建线程",
    [UI_MENU_LIB_PREBUILD_THREADS_DESC] = "预构建使用的线程数；自动会按 CPU 情况选择。",
    [UI_MENU_PIPE_PREBUILD] = "管线预构建",
    [UI_MENU_PIPE_PREBUILD_DESC] = "提前构建已知的管线。",
    [UI_MENU_PREWARM_XLATE] = "转译器预热",
    [UI_MENU_PREWARM_XLATE_DESC] = "启动时转译已知着色器的线程数；自动取 CPU 线程数的一半，最多 16。",
    [UI_MENU_GPL] = "图形管线库",
    [UI_MENU_GPL_DESC] = "使用 Vulkan 管线库扩展；驱动因此出问题时请关闭。",
    [UI_MENU_ASTC] = "ASTC 纹理解码",
    [UI_MENU_ASTC_DESC] = "压缩的 ASTC 纹理在哪里解码。",
    [UI_MENU_ASTC_AUTO] = "自动",
    [UI_MENU_ASTC_GPU] = "GPU 着色器",
    [UI_MENU_ASTC_NATIVE] = "原生",
    [UI_MENU_ASTC_CPU] = "CPU",
    [UI_MENU_MEMORY] = "GPU 内存模式",
    [UI_MENU_MEMORY_DESC] = "游戏内存如何与 GPU 共享。",
    [UI_MENU_MEMORY_AUTO] = "自动",
    [UI_MENU_MEMORY_IMPORT] = "导入",
    [UI_MENU_MEMORY_MIRROR] = "镜像",
    [UI_MENU_MEMORY_VERIFY] = "校验",
    [UI_MENU_TEX_ALIAS] = "纹理别名",
    [UI_MENU_TEX_ALIAS_DESC] = "在仍有使用的纹理内存上新建纹理时，以原内容而不是空白开始。",
    [UI_MENU_TEX_VRAM_PRESSURE] = "纹理内存上限",
    [UI_MENU_TEX_VRAM_PRESSURE_DESC] = "显存占用超过此百分比后，丢弃游戏已释放的纹理（再次使用时会从存储重新载入）。0 表示保留。",
    [UI_MENU_ASTC_BC] = "把 ASTC 压缩为 BC3",
    [UI_MENU_ASTC_BC_DESC] = "配合 GPU 解码使用：把解码后的 ASTC 纹理重新编码为 BC3，只占四分之一的显存。适合 4 GB 及以下的显卡；纹理看起来会略有块状。",
    [UI_MENU_LOD_GUARD] = "LOD 保护",
    [UI_MENU_LOD_GUARD_DESC] = "在 GPU 读取细节层级数据前等待游戏写完，避免物体在某帧闪现在错误位置，或远景变成一片平面。",
    [UI_MENU_FIX_C0] = "常量缓冲区修正",
    [UI_MENU_FIX_C0_DESC] = "填充驱动保留的常量 bank c0（存储大小、派发大小、点大小、基础实例），而不是读到零。",
    [UI_MENU_FIX_ZERO] = "新 GPU 内存清零",
    [UI_MENU_FIX_ZERO_DESC] = "新的 GPU 内存池以零填充开始，与 Switch 内存一致。",
    [UI_MENU_LIST_RESTART] = "列表图元重启",
    [UI_MENU_LIST_RESTART_DESC] = "对三角形列表绘制应用游戏的图元重启，与 Switch 一致。关闭时重启索引会被当作顶点绘制：出现被拉长的三角形，例如地图上。需要支持 primitiveTopologyListRestart "
        "的显卡。",
    [UI_MENU_BIND_SKIP] = "跳过重复绑定",
    [UI_MENU_BIND_SKIP_DESC] = "优化：跳过没有变化的绑定。",
    [UI_MENU_SHADER_MEMO] = "着色器备忘",
    [UI_MENU_SHADER_MEMO_DESC] = "优化：记住着色器查找结果。",
    [UI_MENU_PIPE_MEMO] = "管线备忘",
    [UI_MENU_PIPE_MEMO_DESC] = "优化：状态重复时复用上一次绘制的管线。",
    [UI_MENU_TEX_MEMO] = "纹理绑定备忘",
    [UI_MENU_TEX_MEMO_DESC] = "优化：在绘制之间记住纹理描述符。",
    [UI_MENU_DESC_TEMPLATE] = "描述符模板",
    [UI_MENU_DESC_TEMPLATE_DESC] = "优化：批量更新描述符。",
    [UI_MENU_PUSH_SKIP] = "跳过重复推送常量",
    [UI_MENU_PUSH_SKIP_DESC] = "优化：跳过没有变化的推送常量。",
    [UI_MENU_SPLIT_DRAWS] = "提前提交 GPU",
    [UI_MENU_SPLIT_DRAWS_DESC] = "每隔 N 次绘制分段提交 GPU 工作，让 GPU 更早开始；0 表示关闭。",
    [UI_MENU_VK_VALIDATION] = "校验层",
    [UI_MENU_VK_VALIDATION_DESC] = "检查每一次 Vulkan 调用，会大幅拖慢游戏。",
    [UI_MENU_VK_VALIDATION_MISSING] = "未安装校验层。",
    [UI_MENU_VK_DYN_VERTEX] = "动态顶点状态",
    [UI_MENU_VK_DYN_VERTEX_DESC] = "强制开启动态顶点输入；默认值取决于显卡。",
    [UI_MENU_VK_DYN_A2C] = "动态 alpha to coverage",
    [UI_MENU_VK_DYN_A2C_DESC] = "强制开启动态 alpha to coverage。默认：AMD 驱动上 RDNA 2 及更早的显卡关闭（开启会让角色变黑），其余平台开启。",
    [UI_MENU_VK_SUBGROUP_PIN] = "固定子组大小",
    [UI_MENU_VK_SUBGROUP_PIN_DESC] = "固定着色器子组大小。",
    [UI_MENU_TRACE] = "性能日志",
    [UI_MENU_TRACE_DESC] = "把帧耗时写入文件。",
    [UI_MENU_FLIGHT] = "飞行记录器",
    [UI_MENU_FLIGHT_DESC] = "保留一小段历史，出现卡死时保存下来。",
    [UI_MENU_FLIGHT_SPIKE_MS] = "卡死阈值（ms）",
    [UI_MENU_FLIGHT_SPIKE_MS_DESC] = "超过多少帧时间算作卡死。",
    [UI_MENU_INPUT_RECORD] = "输入录制",
    [UI_MENU_INPUT_RECORD_DESC] = "把你的输入写入文件，方便提交问题。",
    [UI_MENU_OPEN_LOG] = "打开日志文件夹",
    [UI_MENU_OPEN_LOG_DESC] = "显示存放日志文件的文件夹。",
    [UI_MENU_COPY_INFO] = "复制系统信息",
    [UI_MENU_COPY_INFO_DESC] = "把显卡、驱动、CPU、内存和改动过的设置复制到剪贴板。",
    [UI_MENU_SAVE_REPORT] = "保存错误报告",
    [UI_MENU_SAVE_REPORT_DESC] = "把系统信息、日志和设置打包成 zip，保存到 dkb.exe 旁的 reports 文件夹并打开它。请把它附在 GitHub issue 上。",
    [UI_MENU_SAVE_REPORT_DONE] = "已保存",
    [UI_MENU_COPY_INFO_DONE] = "已复制",
    [UI_MENU_ACTION_FAILED] = "未成功",
    [UI_MENU_RESET] = "重置所有设置为默认值",
    [UI_MENU_RESET_DESC] = "适用于所有标签页。",
    [UI_MENU_RESET_CONFIRM] = "要把所有设置恢复为默认值吗？",
    [UI_MENU_RESET_YES] = "重置",
    [UI_MENU_RESET_NO] = "取消",
    [UI_MENU_TAB_MODS] = "模组",
    [UI_MENU_MODS_NOTE] = "更改在下次启动时生效。点击模组或按 A 可开启或关闭；左右键调整顺序，两个模组含同一文件时靠前的生效。",
    [UI_MENU_MODS_EMPTY] = "还没有模组。把每个模组放进 dkb.exe 旁 mods 文件夹中各自的文件夹（见下方“打开模组文件夹”），然后重启游戏。详见 docs/mods.md。",
    [UI_MENU_MODS_OFF] = "模组已关闭（DKB_ROMFS_MODS=0）。",
    [UI_MENU_MODS_OPEN] = "打开模组文件夹",
    [UI_MENU_MODS_OPEN_DESC] = "显示 dkb.exe 旁的 mods 文件夹，不存在时会先创建。",
    [UI_MENU_MODS_LOOSE] = "零散文件",
    [UI_MENU_MODS_BY] = "作者：%s", [UI_MENU_MODS_FILES] = "%u 个文件",
    [UI_MENU_MODS_OVERRIDDEN] = "被更靠前的模组覆盖 %u 个",
    [UI_MENU_MODS_PATCHES] = "代码补丁需由安装程序应用",
    [UI_MENU_MODS_DETAIL] = "替换 %u 个，新增 %u 个。文件夹：%s（%s 布局）。",
    [UI_MENU_TAB_DEBUG] = "调试",
    [UI_MENU_DBG_NOTE] = "用于测试和错误报告：因为 dkb.ini 中开启了 debug_menu（或 DKB_DEBUG_MENU=1）才显示。这里的开关可能让游戏变慢或不稳定。",
    [UI_MENU_DBG_GROUP_LIVE] = "实时数据",
    [UI_MENU_DBG_GROUP_SWITCHES] = "调试开关",
    [UI_MENU_DBG_GROUP_ACTIONS] = "报告",
    [UI_MENU_DBG_FPS] = "帧率",
    [UI_MENU_DBG_FRAME] = "帧耗时",
    [UI_MENU_DBG_REPLAY] = "回放耗时",
    [UI_MENU_DBG_DRAWS] = "每帧绘制数",
    [UI_MENU_DBG_PIPES_BUILT] = "已构建管线",
    [UI_MENU_DBG_PIPES_QUEUED] = "排队中的管线",
    [UI_MENU_DBG_PIPES_DESC] = "本次运行中首次打开此标签页以来构建的图形管线（此标签页或完整浮窗显示时才计数）。",
    [UI_MENU_DBG_COUNTER_DESC] = "只读；此标签页打开时会刷新。",
    [UI_MENU_DBG_STALLS] = "卡死次数",
    [UI_MENU_DBG_STALLS_DESC] = "看门狗在卡死转储时间内没有等到任何帧的次数；每次都会在日志里留下转储。",
    [UI_MENU_DBG_PROFILE] = "设备配置",
    [UI_MENU_DBG_MODS] = "已启用的模组",
    [UI_MENU_DBG_BUILD] = "游戏版本",
    [UI_MENU_DBG_FIX_VS_FAULT] = "光照四边形跳过",
    [UI_MENU_DBG_FIX_VS_FAULT_ALL] = "所有 GPU",
    [UI_MENU_DBG_FIX_VS_FAULT_DESC] = "跳过会让 NVIDIA 显卡在雪之世界下降时出错的顶点阶段（docs/dkb-testing.md）。“所有 GPU”在所有显卡上运行，用于对比 AMD 的设备丢失。",
    [UI_MENU_DBG_STALL_DUMP] = "卡死转储时间",
    [UI_MENU_DBG_STALL_DUMP_DESC] = "多少秒没有呈现帧后，日志会写入调度器转储。0 为关闭。",
    [UI_MENU_OV_FPS] = "%.0f FPS",
    [UI_MENU_OV_FPS_FG] = "%.0f (%.0f) FG",
    [UI_MENU_OV_FRAME_MS] = "%.1f ms",
    [UI_MENU_OV_GAME_PCT] = "游戏 %.0f%%",
    [UI_MENU_OV_MAX_MS] = "最高 %.1f ms",
    [UI_MENU_OV_GPU] = "GPU",
    [UI_MENU_OV_CPU] = "CPU",
    [UI_MENU_OV_RAM] = "内存",
    [UI_MENU_OV_VRAM] = "显存",
    [UI_MENU_OV_TEMP] = "温度",
    [UI_MENU_OV_POWER] = "功耗",
    [UI_MENU_OV_CLOCK] = "频率",
    [UI_MENU_OV_NONE] = "-",
    [UI_MENU_OV_REPLAY] = "GPU 帧准备",
    [UI_MENU_OV_GPU_TIME] = "每帧 GPU 占用",
    [UI_MENU_OV_PIPE_WAIT] = "管线等待",
    [UI_MENU_OV_SHADER_WAIT] = "着色器等待",
    [UI_MENU_OV_TEX_UPLOADS] = "纹理上传",
    [UI_MENU_OV_PART_GAME] = "游戏",
    [UI_MENU_OV_PART_TEX] = "纹理等待",
    [UI_MENU_OV_PART_FENCE] = "GPU 等待",
    [UI_MENU_OV_PART_PRESENT] = "呈现等待",
    [UI_MENU_OV_PART_PACE] = "帧率上限",
    [UI_MENU_OV_FMT_PCT] = "%.0f%%",
    [UI_MENU_OV_FMT_TEMP] = "%.0f °C",
    [UI_MENU_OV_FMT_POWER] = "%.0f W",
    [UI_MENU_OV_FMT_MHZ] = "%.0f MHz",
    [UI_MENU_OV_FMT_GB] = "%.1f GB",
    [UI_MENU_OV_FMT_GB_OF] = "/ %.1f GB",
    [UI_MENU_OV_GAME_GB] = "游戏 %.1f GB",
    [UI_MENU_OV_FMT_MS] = "%.2f ms",
    [UI_MENU_OV_PER_FRAME] = "每帧 %.1f",
    [UI_MENU_OV_WINDOW] = "窗口",
    [UI_MENU_OV_OUTPUT] = "游戏画面",
    [UI_MENU_OV_SCENE] = "3D 场景",
    [UI_MENU_OV_SCALING] = "缩放",
    [UI_MENU_OV_LIMIT] = "帧率上限",
    [UI_MENU_OV_PRESENT] = "呈现",
    [UI_MENU_OV_GAME_TIMING] = "游戏计时",
    [UI_MENU_OV_FMT_SIZE] = "%ux%u",
    [UI_MENU_OV_FMT_SCENE] = "%ux%u，%.0f%%",
    [UI_MENU_OV_FMT_UPSCALE] = "%ux%u -> %ux%u",
    [UI_MENU_OV_NO_UPSCALER] = "无超分",
    [UI_MENU_OV_FMT_SHARP] = "%s，锐度 %d%%",
    [UI_MENU_OV_SCALE_NONE] = "无（1:1）",
    [UI_MENU_OV_SCALE_BILINEAR] = "双线性",
    [UI_MENU_TAB_AMIIBO] = "amiibo",
    [UI_MENU_AMIIBO] = "读卡器上的 amiibo",
    [UI_MENU_AMIIBO_DESC] = "游戏要求扫描 amiibo 时找到的那一个。选好后，使用游戏中的 amiibo 选项或与要求 amiibo 的角色对话；"
                            "游戏每次查找时都会扫描它。\n\n"
                            "无：告诉游戏没有 NFC 读卡器。",
    [UI_MENU_AMIIBO_EMPTY] = "还没有 amiibo 文件。打开下方的 amiibo 文件夹，把你自己的标签转储（.bin 或 Flipper .nfc）放进去，"
                             "可以放在子文件夹中。几秒内就会出现在这里。",
    [UI_MENU_AMIIBO_FOLDER] = "amiibo 文件夹",
    [UI_MENU_AMIIBO_FOLDER_DESC] = "下方列表显示 amiibo 文件夹中的哪个子文件夹。",
    [UI_MENU_AMIIBO_NONE] = "无",
    [UI_MENU_AMIIBO_OPEN] = "amiibo 文件",
    [UI_MENU_AMIIBO_OPEN_DESC] = "打开读取 amiibo 文件的文件夹，以便添加或删除文件。安装程序的主界面也可以把文件或整个文件夹复制进去。\n\n"
                                 "可在 dkb.ini 中用 amiibo_dir 指定其他文件夹。",
    [UI_MENU_AMIIBO_OPEN_DO] = "打开文件夹",
    [UI_MENU_AMIIBO_TOP] = "顶层文件夹",
    [UI_MENU_COOP] = "合作",
    [UI_MENU_COOP_DESC] = "开：第二个已连接的手柄可以作为玩家 2 游玩。\n\n"
                          "关：新连接的手柄可以接管玩家 1。重新连接已连接的手柄，或在“手柄设备”中选择它。",
    [UI_MENU_DKB_PAD_LAYOUT_DESC] = "Switch 布局：A 在右，X 在上。交换 A/B 和 X/Y：A 在下，X 在左。操作立即改变，屏幕提示在重新启动后更新。",
    [UI_MENU_DKB_PAD_LAYOUT_RESTART_DETAIL] = "重新启动游戏后，屏幕上的按键提示才会与所选布局一致。",
    [UI_MENU_PAD2_DEVICE] = "玩家 2 手柄",
    [UI_MENU_PAD2_DEVICE_DESC] = "自动：使用一个可用的手柄。手动指定时，只要还有别的手柄可作为玩家 1，就为玩家 2 保留该手柄。"
                                 "两个设置指定同一手柄时，玩家 1 优先。",
    [UI_MENU_PAD2_NEEDS_COOP] = "需要开启合作",
    [UI_MENU_PAD_PROMPTS] = "按键提示样式",
    [UI_MENU_PAD_PROMPTS_DESC] = "选择屏幕上的按键图标。Nintendo 和 Xbox 使用各自的字母，PlayStation 使用符号。"
                                 "自动会在启动时识别 PlayStation 手柄。所有提示样式都在重新启动后生效。",
    [UI_MENU_PAD_PROMPTS_NINTENDO] = "Nintendo",
    [UI_MENU_PAD_PROMPTS_PLAYSTATION] = "PlayStation",
    [UI_MENU_PAD_PROMPTS_XBOX] = "Xbox",
    [UI_MENU_PAD_PROMPTS_KEYBOARD] = "键盘",
    [UI_MENU_PAD_PROMPTS_KEYBOARD_SETUP] = "键盘提示需要重新运行安装程序（或 tools/dkb_ps_prompts.py --keyboard）",
    [UI_MENU_FRAME_GEN_DLSS] = "NVIDIA DLSS",
    [UI_MENU_SUPPORT] = "支持本项目：ko-fi.com/lucasblippng",
};

// Brazilian Portuguese: the menu catalog. It is a menu language only ("pt-BR" in DKB_MENU_LANG); the game's own
// Portuguese keyboard row stays "pt" (ui_text_lang maps the Switch code pt-BR to it).
static const char *const text_pt_br[UI_TEXT_COUNT] = {
    [UI_MENU_SPLASH_STARTING] = "INICIANDO", [UI_MENU_SPLASH_SHADERS] = "PREPARANDO SHADERS",
    [UI_MENU_SPLASH_PIPELINES] = "CRIANDO PIPELINES", [UI_MENU_SPLASH_GAME] = "INICIANDO O JOGO",
    [UI_MENU_SPLASH_COUNT_SHADERS] = "%s de %s shaders", [UI_MENU_SPLASH_COUNT_PIPELINES] = "%s de %s pipelines",
    [UI_MENU_SPLASH_LEFT_SECONDS] = "cerca de %d s restantes nesta etapa",
    [UI_MENU_SPLASH_LEFT_MINUTES] = "cerca de %d min restantes nesta etapa",
    [UI_MENU_SPLASH_VERSION] = "v%s  \xc2\xb7  jogo %s",
    [UI_MENU_SPLASH_TIP_FULLSCREEN] = "F11 alterna entre janela e tela cheia.",
    [UI_MENU_SPLASH_TIP_SETTINGS] = "No jogo, F1 ou Esc abre as configurações, assim como o botão Home do controle.",
    [UI_MENU_SPLASH_TIP_OVERLAY] = "No jogo, F10 mostra o painel de desempenho.",
    [UI_MENU_SPLASH_TIP_GRAPHICS] = "O upscaler e o HDR ficam na aba Gráficos das configurações.",
    [UI_MENU_SPLASH_TIP_FRAME_RATE] = "O limite de taxa de quadros e a geração de quadros ficam na aba Tela das configurações.",
    [UI_MENU_SPLASH_TIP_REMAP] = "Botões e teclas podem ser remapeados na aba Controles das configurações.",
    [UI_MENU_SPLASH_TIP_KEPT] = "O que é preparado agora fica guardado, então as próximas inicializações são mais rápidas.",
    [UI_MENU_SPLASH_TIP_TABS] = "Nas configurações, Q e E alternam entre as abas.",
    [UI_MENU_PAD_DEVICE] = "Dispositivo de controle", [UI_MENU_PAD_DEVICE_AUTO_FMT] = "Automático: %s",
    [UI_MENU_PAD_DEVICE_DESC] = "Escolha qual controle usar. As mudanças valem na hora.\n\n"
        "Com o Co-op desligado, controles recém-conectados podem assumir o Jogador 1. Se o controle ativo se desconectar, outro controle disponível assume.\n\n"
        "As escolhas manuais valem na hora. Single-player e co-op guardam atribuições separadas do Jogador 1. "
        "Automático começa com um controle disponível.\n\n"
        "Teclado e mouse continuam disponíveis.",
    [UI_MENU_COOP] = "Co-op",
    [UI_MENU_COOP_DESC] = "Ligado: um segundo controle conectado pode jogar como Jogador 2.\n\n"
        "Desligado: um controle recém-conectado pode assumir o Jogador 1. Reconecte um controle que já esteja conectado ou selecione-o em Dispositivo de controle.",
    [UI_MENU_PAD2_DEVICE] = "Controle do Jogador 2",
    [UI_MENU_PAD2_DEVICE_DESC] = "Automático usa um controle disponível. Uma atribuição manual reserva esse controle para o Jogador 2 "
        "quando outro controle pode jogar como Jogador 1. O Jogador 1 tem prioridade se as duas atribuições apontarem para o mesmo controle.",
    [UI_MENU_PAD2_NEEDS_COOP] = "Requer Co-op",
    [UI_MENU_PAD_SHORTCUTS] = "Atalhos do controle",
    [UI_MENU_PAD_SHORTCUTS_DESC] = "Ligado: Plus + Minus ou Guide/Home abre as configurações, L3 + R3 alterna o painel de desempenho.\n\nDesligado: o controle não tem atalhos e todos os botões vão para o jogo (útil no Steam Deck, cujos atalhos usam esses botões). F1 no teclado ainda abre as configurações.",
    [UI_MENU_PAD_FULLSCREEN_HOLD] = "Atalho de tela cheia por segurar",
    [UI_MENU_PAD_FULLSCREEN_HOLD_DESC] = "Desligado: Plus + Minus abre ou fecha as configurações.\n\nLigado: segure Plus + Minus por 0,5 segundo para alternar a tela cheia.\n\nGuide/Home e F1 no teclado continuam disponíveis nos dois modos.",
    [UI_MENU_SHORTCUT_SETTINGS_COMBO_DESC] = "Pressione juntos os botões Plus e Minus mostrados para abrir ou fechar as configurações.\n\nEste atalho segue os botões configurados.\n\nEquivalente no teclado: F1.",
    [UI_MENU_SHORTCUTS] = "Atalhos",
    [UI_MENU_SHORTCUT_READONLY] = "Atalhos somente leitura",
    [UI_MENU_SHORTCUT_SETTINGS] = "Abrir menu de configurações",
    [UI_MENU_SHORTCUT_SETTINGS_DESC] = "Pressione o botão Guide ou Home para abrir ou fechar as configurações.\n\nEquivalente no teclado: F1.\n\nO cliente ou o sistema operacional precisa repassar este botão ao jogo.",
    [UI_MENU_SHORTCUT_FULLSCREEN] = "Alternar tela cheia",
    [UI_MENU_SHORTCUT_FULLSCREEN_DESC] = "Segure juntos os dois botões mostrados por 0,5 segundo para alternar a tela cheia.\n\nSolte os dois antes de repetir.\n\nEquivalente no teclado: F11.",
    [UI_MENU_SHORTCUT_PERFORMANCE] = "Alternar dados de desempenho",
    [UI_MENU_SHORTCUT_PERFORMANCE_DESC] = "Pressione juntos os dois cliques de analógico para percorrer os dados de desempenho: Desligado, FPS, Completo e Detalhado.\n\nEste atalho segue os cliques de analógico configurados.\n\nEquivalente no teclado: F10.",
    [UI_MENU_PAD_CONNECTED] = "Conectado",
    [UI_MENU_PAD_WAITING] = "Conecte um controle para continuar",
    [UI_MENU_PAD_NONE] = "Nenhum controle conectado",
    [UI_MENU_PAD_SAVED] = "Controle salvo",
    SWKBD("Entrada de texto", "Digite um nome", "Cavalo", "OK", "Cancelar", "Controle: A = OK, B = Cancelar"),

    [UI_MENU_TITLE] = "Configurações",
    [UI_MENU_TAB_DISPLAY] = "Tela", [UI_MENU_TAB_GRAPHICS] = "Gráficos",
    [UI_MENU_TAB_GAME] = "Jogo", [UI_MENU_TAB_SOUND] = "Som",
    [UI_MENU_TAB_CONTROLS] = "Controles", [UI_MENU_TAB_MENU] = "Menu", [UI_MENU_TAB_ADVANCED] = "Avançado",
    [UI_MENU_TAB_AMIIBO] = "Amiibo",
    [UI_MENU_CONTINUE] = "Continuar", [UI_MENU_QUIT] = "Sair do jogo",
    [UI_MENU_ON] = "Ligado", [UI_MENU_OFF] = "Desligado", [UI_MENU_AUTO] = "Automático", [UI_MENU_IS_DEFAULT] = "Padrão",
    [UI_MENU_AFTER_RESTART] = "Requer reinício", [UI_MENU_SET_BY_ENV] = "Bloqueado por variável de ambiente",
    [UI_MENU_SAVE_FAILED] = "não foi possível salvar as configurações",
    [UI_MENU_VERSION] = "DKB Recomp %s, jogo %s",
    [UI_MENU_SUPPORT] = "Apoie o projeto: ko-fi.com/lucasblippng",

    [UI_MENU_FULLSCREEN] = "Tela cheia", [UI_MENU_FULLSCREEN_DESC] = "Preenche a tela com o jogo; F11 alterna.",
    [UI_MENU_WINDOW_MODE] = "Modo de janela",
    [UI_MENU_WINDOW_MODE_DESC] = "F11 alterna entre Em janela e o último modo de tela cheia que você usou.",
    [UI_MENU_WINDOW_MODE_WINDOWED] = "Em janela", [UI_MENU_WINDOW_MODE_BORDERLESS] = "Sem bordas",
    [UI_MENU_WINDOW_MODE_FULLSCREEN] = "Tela cheia",
    [UI_MENU_WINDOW_SIZE] = "Tamanho da janela", [UI_MENU_WINDOW_SIZE_DESC] = "Define o tamanho da janela da área de trabalho no modo Em janela.",
    [UI_MENU_WINDOW_SIZE_CUSTOM] = "Personalizado",
    [UI_MENU_WINDOWED_ONLY] = "Disponível apenas no modo Em janela",
    [UI_MENU_PRESENT] = "Sincronia de quadros", [UI_MENU_PRESENT_DESC] = "VSync espera a tela atualizar.\n"
                             "Mailbox mostra o último quadro pronto a cada atualização, quando houver suporte.\n"
                             "Imediato envia os quadros assim que ficam prontos e pode causar tearing.",
    [UI_MENU_PRESENT_MAILBOX] = "Mailbox", [UI_MENU_PRESENT_VSYNC] = "VSync", [UI_MENU_PRESENT_IMMEDIATE] = "Imediato",
    [UI_MENU_PRESENT_IN_USE] = "em uso: %s",
    [UI_MENU_FRAME_GEN] = "Geração de quadros (experimental)",
    [UI_MENU_FRAME_GEN_DESC] = "Mostra quadros gerados entre cada dois quadros do jogo para um movimento mais suave, ao custo de um pouco de atraso nos comandos. "
                               "Movimentos rápidos e cortes de câmera podem mostrar artefatos.\n\n"
                               "Desligado: só os quadros do próprio jogo, sem atraso extra. Automático: um quadro para cada atualização da tela, "
                               "mostrado um quadro do jogo depois. 2x a 8x: essa quantidade de quadros para cada um do jogo, sem passar do que a tela consegue mostrar.\n\n"
                               "Requer a Sincronia de quadros em Mailbox ou Imediato. "
                               "Os quadros gerados são omitidos após uma travada e quando o próximo quadro do jogo já está esperando.",
    [UI_MENU_FRAME_GEN_2X] = "2x", [UI_MENU_FRAME_GEN_3X] = "3x", [UI_MENU_FRAME_GEN_4X] = "4x", [UI_MENU_FRAME_GEN_5X] = "5x",
    [UI_MENU_FRAME_GEN_6X] = "6x", [UI_MENU_FRAME_GEN_7X] = "7x", [UI_MENU_FRAME_GEN_8X] = "8x",
    [UI_MENU_FRAME_GEN_VSYNC] = "inativo com VSync",
    [UI_MENU_FRAME_GEN_BY] = "Geração de quadros feita por",
    [UI_MENU_FRAME_GEN_BY_DESC] = "Integrado cria os quadros só a partir da imagem. O AMD FSR 3.1 também usa a profundidade e o movimento da cena "
                                  "e um fluxo óptico, o que exige mais tempo da GPU. O NVIDIA DLSS usa as mesmas entradas com o DLSS Frame Generation, "
                                  "em uma RTX 40 ou mais nova (o NGX decide; só no Windows). "
                                  "Os dois criam apenas os quadros 2x.\n\n"
                                  "Os dois exigem um upscaler temporal (DLSS, FSR 3.1 ou FSR 4) com o 3D desenhado abaixo do tamanho de saída; "
                                  "um quadro que eles não conseguem criar recebe o integrado.\n\n"
                                  "O AMD FSR 4 (ML) cria-os com a geração de quadros por aprendizado de máquina da AMD, a partir de "
                                  "um pacote feito da sua própria cópia da biblioteca da AMD (docs/dkb-framegen.md). Exige o mesmo "
                                  "upscaler e reiniciar depois de escolhido pela primeira vez.",
    [UI_MENU_FRAME_GEN_BUILTIN] = "Integrado", [UI_MENU_FRAME_GEN_FSR3] = "AMD FSR 3.1", [UI_MENU_FRAME_GEN_FSR4] = "AMD FSR 4 (ML)",
    [UI_MENU_FRAME_GEN_DLSS] = "NVIDIA DLSS",
    [UI_MENU_FRAME_GEN_BY_NEEDS] = "requer DLSS, FSR 3.1 ou FSR 4 com o 3D abaixo do tamanho de saída",
    [UI_MENU_MIRROR_BUDGET] = "Limite de memória espelho",
    [UI_MENU_MIRROR_BUDGET_DESC] = "Um teto para a memória de vídeo que as cópias da memória do jogo (modo de memória da GPU: Mirror) ocupam juntas, para sobrar espaço para texturas em uma placa pequena. "
                                   "Automático permite um quarto da placa, no máximo 3 GiB, e um oitavo em uma placa de 4,5 GiB ou menos. "
                                   "A memória que teve a cópia recusada é lida pela GPU a partir da memória do sistema. Experimente quando o jogo ficar lento depois de um tempo em uma placa com 8 GB ou menos.",
    [UI_MENU_MIRROR_BUDGET_NONE] = "Sem limite", [UI_MENU_FMT_MIB] = "%s MiB",
    [UI_MENU_LOD_BIAS] = "Detalhe das texturas com upscaling (experimental)",
    [UI_MENU_LOD_BIAS_AMD] = "Regra da AMD",
    [UI_MENU_LOD_BIAS_DESC] = "Com FSR 3.1, FSR 4 ou DLSS e a resolução da cena 3D diferente de Completa, as texturas são escolhidas para a imagem pequena e ficam borradas depois do upscaling.\n\n"
                              "Desligado: o detalhe de textura do próprio jogo. Automático: as texturas são escolhidas para o tamanho ampliado, então superfícies e textos sobre elas ficam mais nítidos; "
                              "padrões finos podem tremer mais. Regra da AMD: um passo mais nítido que o Automático, como recomenda a documentação do FSR da AMD; "
                              "padrões finos podem tremer ainda mais. Não tem efeito com o upscaler do próprio jogo.\n\nVale após reiniciar.",
    [UI_MENU_GPU] = "Placa de vídeo", [UI_MENU_GPU_DESC] = "Escolha qual placa de vídeo executa o jogo. Use Automático, a menos que precise selecionar uma placa específica.",
    [UI_MENU_GPU_AUTO] = "Automático",
    [UI_MENU_PERF_OVERLAY] = "Painel de desempenho",
    [UI_MENU_PERF_OVERLAY_DESC] = "Mostra o FPS no canto superior direito. Contador mostra um número grande, sem fundo. Completo também mostra um gráfico do tempo de quadro e estatísticas do hardware. "
                                  "Detalhado divide cada quadro do gráfico em suas partes: o trabalho do próprio jogo, a preparação do quadro para a GPU, "
                                  "as esperas por motivo e o limite de taxa de quadros. Pressione F10 para percorrer os modos.",
    [UI_MENU_PERF_OFF] = "Desligado", [UI_MENU_PERF_FPS] = "FPS", [UI_MENU_PERF_FULL] = "Completo", [UI_MENU_PERF_BREAKDOWN] = "Detalhado",
    [UI_MENU_PERF_COUNTER] = "Contador",
    // printf format of the overlay line in FPS mode: the frame rate
    [UI_PERF_LINE_FPS] = "%.0f fps",
    [UI_PERF_LINE_FPS_FG] = "%.0f fps (%.0f) FG",
    // the small label beside the number in Counter mode
    [UI_PERF_FPS_LABEL] = "FPS",
    [UI_MENU_RESOLUTION_GROUP] = "Resolução",
    [UI_MENU_DISPLAY_OUTPUT] = "Saída de vídeo",
    [UI_MENU_RENDER_OPTIONS] = "Opções de renderização",
    [UI_MENU_OUTPUT_RES] = "Resolução de renderização",
    [UI_MENU_ULTRAWIDE] = "Ultrawide",
    [UI_MENU_ENABLE_ULTRAWIDE] = "Ativar ultrawide",
    [UI_MENU_ULTRAWIDE_DESC] = "Alarga a visão do jogo para telas 21:9 e 32:9.",
    [UI_MENU_WIDE_RES] = "Resolução de renderização",
    [UI_MENU_WIDE_RES_DESC] = "Define a resolução da imagem do jogo antes de ela ser ajustada à sua tela. "
                             "Resoluções maiores podem ficar mais nítidas e usam mais GPU e memória de vídeo.\n\n"
                             "Ative o Ultrawide para ver as opções 21:9 e 32:9.",
    [UI_MENU_HUD_POSITION] = "Posição da HUD",
    [UI_MENU_HUD_POSITION_DESC] = "Coloca os indicadores de canto perto das bordas da tela ou os mantém dentro de uma "
                                 "área 16:9 centralizada. Menus e marcadores de mira continuam centralizados.",
    [UI_MENU_HUD_EDGES] = "Bordas da tela", [UI_MENU_HUD_CENTERED] = "Centralizada (16:9)",
    [UI_MENU_WIDE_DISABLED] = "Ative o Ultrawide primeiro",
    [UI_MENU_OUTPUT_RES_DESC] = "O tamanho em que o jogo desenha a imagem e a interface. Acima de 1920 x 1080 o jogo precisa de "
                                "mais memória de vídeo e tempo de GPU. Um tamanho mais largo (21:9) alarga a visão da câmera e leva "
                                "a HUD para os cantos da tela; um mais alto (16:10, Steam Deck) a leva para as bordas "
                                "superior e inferior.",
    [UI_MENU_RENDER_SCALE] = "Escala de renderização 3D",
    [UI_MENU_RENDER_SCALE_DESC] = "Tamanho da cena 3D em relação à resolução do jogo; o FSR do jogo a ajusta para "
                                  "esse tamanho. Acima de 100 % suaviza serrilhados (supersampling) com um alto custo de GPU.",
    [UI_MENU_RENDER_SCALE_GAME] = "Jogo (83 %)",
    [UI_MENU_SCENE_RES] = "Resolução da cena 3D",
    [UI_MENU_SCENE_RES_DESC] = "Auto deixa o jogo ajustar a cena 3D conforme a carga, em geral a dois terços da resolução de renderização "
                               "em cada lado, e depois ampliá-la. Completa desenha a cena 3D na resolução de renderização inteira: uma "
                               "imagem mais nítida com custo maior de GPU, e o upscaler e o DLSS não são usados. Vale na próxima inicialização.",
    [UI_MENU_SCENE_RES_AUTO] = "Auto (jogo)", [UI_MENU_SCENE_RES_FULL] = "Completa",
    [UI_MENU_UPSCALER] = "Método de upscaling",
    [UI_MENU_UPSCALER_DESC] = "O que amplia a cena 3D do jogo. Do próprio jogo mantém o upscaler do jogo. NVIDIA DLSS (versão para Windows ou Linux, GPU RTX, "
                              "modelo ao lado do jogo: nvngx_dlss.dll, ou libnvidia-ngx-dlss.so.<versão> no Linux), AMD FSR 3.1, AMD FSR 4 e Intel XeSS (libxess.dll ao lado do dkb.exe) o substituem; o DLSS vale na próxima inicialização. "
                              "Como a imagem pronta é ajustada à janela depois fica a cargo do Filtro de escala da janela.",
    [UI_MENU_UPSCALER_GAME] = "Do próprio jogo", [UI_MENU_UPSCALER_DLSS] = "NVIDIA DLSS",
    [UI_MENU_UPSCALER_FSR3] = "AMD FSR 3.1", [UI_MENU_UPSCALER_FSR4] = "AMD FSR 4", [UI_MENU_UPSCALER_XESS] = "Intel XeSS",
    [UI_MENU_DLSS_NOT_IN_BUILD] = "O DLSS requer a versão para Windows ou Linux",
    [UI_MENU_PRESET] = "Predefinição de desempenho",
    [UI_MENU_PRESET_DESC] = "Define a resolução de renderização, o upscaler, a compressão de texturas e a geração de quadros "
                            "para uma classe de PC. Recomendada escolhe o nível pela memória da GPU, pela RAM e pelo número de processadores. "
                            "As opções que você ajusta à mão sobrepõem a predefinição. Vale na próxima inicialização.",
    [UI_MENU_PRESET_CUSTOM] = "Personalizada", [UI_MENU_PRESET_RECOMMENDED] = "Recomendada", [UI_MENU_PRESET_MINIMUM] = "1 Mínimo",
    [UI_MENU_PRESET_LOW] = "2 Baixo", [UI_MENU_PRESET_MEDIUM] = "3 Médio", [UI_MENU_PRESET_HIGH] = "4 Alto",
    [UI_MENU_PRESET_ULTRA] = "5 Ultra",
    [UI_MENU_PRESET_DECK_ACTIVE] = "Perfil de portátil ativo",
    [UI_MENU_PRESET_DECK_DESC] = "O perfil de portátil (device_profile) traz seus próprios padrões. Você pode ajustar opções individuais. "
                                 "Para usar as predefinições de desempenho, defina device_profile como desktop e reinicie.",
    [UI_MENU_DLSS_MODE] = "Modo de qualidade do upscaler",
    [UI_MENU_DLSS_MODE_DESC] = "Quanto a cena 3D é ampliada por DLSS, FSR 3.1 ou FSR 4: DLAA a desenha no tamanho de saída, "
                               "Ultra Desempenho em um terço dele. Usado enquanto a resolução da cena 3D está em Auto. Vale na próxima inicialização.",
    [UI_MENU_DLSS_MODE_DLAA] = "DLAA (nativo)", [UI_MENU_DLSS_MODE_QUALITY] = "Qualidade",
    [UI_MENU_DLSS_MODE_BALANCED] = "Equilibrado", [UI_MENU_DLSS_MODE_PERFORMANCE] = "Desempenho",
    [UI_MENU_DLSS_MODE_ULTRA_PERF] = "Ultra Desempenho",
    [UI_MENU_DLSS_PRESET] = "Modelo do DLSS",
    [UI_MENU_DLSS_PRESET_DESC] = "Qual modelo do DLSS faz a ampliação. Automático usa o modelo transformer K, e o L em Ultra Desempenho. J e K são os modelos transformer do DLSS 4, L e M os do DLSS 4.5; o M é mais nítido, mas custa cerca de três vezes o tempo de GPU do K. Vale a partir da próxima ampliação.",
    [UI_MENU_DLSS_PRE_TONEMAP] = "DLSS antes do mapeamento de tons",
    [UI_MENU_DLSS_PRE_TONEMAP_DESC] = "Amplia a iluminação 3D bruta antes do bloom, do brilho e da correção de cor, e depois aplica esses efeitos "
        "na resolução cheia da tela. Reduz o cintilar de reflexos, faíscas e halos escuros em SDR e HDR, com um pouco mais de uso de GPU e VRAM.",
    [UI_MENU_DLSS_PRE_TONEMAP_DOF] = "Desfoque de fundo (DoF)",
    [UI_MENU_DLSS_PRE_TONEMAP_DOF_DESC] = "Com o DLSS antes do mapeamento de tons ligado, escolhe quando o desfoque de fundo do jogo é aplicado. "
        "Antes do DLSS mantém a ordem do jogo, com bordas mais suaves no primeiro plano; Depois do DLSS deixa o mundo 3D mais nítido primeiro "
        "e desfoca o fundo na resolução cheia.",
    [UI_MENU_DLSS_PRE_TONEMAP_DOF_PRE] = "Antes do DLSS",
    [UI_MENU_DLSS_PRE_TONEMAP_DOF_POST] = "Depois do DLSS",
    [UI_MENU_FILTER] = "Filtro de escala da janela",
    [UI_MENU_FILTER_DESC] = "Como a imagem pronta é ajustada à janela, com qualquer Método de upscaling. AMD FSR 1, o padrão, "
                            "amplia com o upscaler adaptativo a bordas da AMD quando a janela é maior que a imagem, como antes. "
                            "Linear é o mais simples e suave; Catmull-Rom e Lanczos mantêm as bordas mais nítidas, Lanczos ainda mais. "
                            "Esses três também aumentam a nitidez com Nitidez em qualquer tamanho de janela e ajustam a imagem HDR do próprio jogo. "
                            "Uma janela menor que a imagem é filtrada sobre os pixels que cada pixel da janela cobre.",
    [UI_MENU_FILTER_LINEAR] = "Linear", [UI_MENU_FILTER_CATMULL_ROM] = "Catmull-Rom", [UI_MENU_FILTER_LANCZOS] = "Lanczos",
    [UI_MENU_FILTER_FSR1] = "AMD FSR 1",
    [UI_MENU_FILTER_SHARPNESS_ONLY] = "janela = saída: só importa para a Nitidez",
    [UI_MENU_ASPECT] = "Escala da tela",
    [UI_MENU_ASPECT_DESC] = "Padrão mantém a proporção do jogo e adiciona barras pretas se preciso.\n"
                            "Esticar para preencher usa a janela ou a tela inteira. A imagem só estica se as proporções forem diferentes.",
    [UI_MENU_ASPECT_FIT] = "Padrão", [UI_MENU_ASPECT_STRETCH] = "Esticar para preencher",
    [UI_MENU_FOV] = "Campo de visão",
    [UI_MENU_FOV_DESC] = "Ajusta a visão da câmera como porcentagem do ângulo original. 100% usa a visão padrão do jogo.",
    [UI_MENU_SHARPNESS] = "Nitidez",
    [UI_MENU_SHARPNESS_DESC] = "Aumenta a nitidez da imagem pronta ao ajustá-la à janela: com AMD FSR 1 onde ele amplia, e "
                               "com Linear, Catmull-Rom ou Lanczos em qualquer tamanho de janela, inclusive o da saída. 0 desliga. "
                               "Demais mostra halos ao redor das bordas.",
    [UI_MENU_SHARPNESS_NO_EFFECT] = "sem efeito com este filtro de escala aqui: escolha outro",
    [UI_MENU_NO_UPSCALING] = "Requer uma imagem de jogo menor",
    [UI_MENU_SMAA] = "Antisserrilhado",
    [UI_MENU_SMAA_DESC] = "Suaviza serrilhados na imagem do jogo e na HUD. Opções mais altas usam mais tempo de GPU; FXAA é a mais rápida e a mais suave.",
    [UI_MENU_SMAA_LOW] = "Baixo", [UI_MENU_SMAA_MEDIUM] = "Médio", [UI_MENU_SMAA_HIGH] = "Alto", [UI_MENU_SMAA_FXAA] = "FXAA (mais rápido)",
    [UI_MENU_AO] = "Oclusão de ambiente",
    [UI_MENU_AO_DESC] = "Sombras de contato suaves em cantos, sob objetos e em sulcos, a partir da profundidade da cena. Médio calcula em meia resolução; Alto usa mais tempo de GPU.",
    [UI_MENU_DRAW_DISTANCE] = "Distância das decorações",
    [UI_MENU_DRAW_DISTANCE_DESC] = "Até onde grama, ervas, flores e pedrinhas são desenhadas. Menor alivia a CPU e a GPU (na metade da distância, cerca de 40 por cento menos chamadas de desenho), com as decorações surgindo mais perto; maior mostra mais longe.\n\nVale após reiniciar.",
    [UI_MENU_SHADOW_HIGH] = "Sombras em alta resolução",
    [UI_MENU_SHADOW_HIGH_DESC] = "Desenha as sombras do sol num mapa de sombra com o dobro de largura e altura (quatro vezes o detalhe): bordas de sombra mais nítidas e menos cintilação, por um pouco de tempo de GPU e cerca de 50 MB a mais de memória de vídeo.\n\nVale após reiniciar.",
    [UI_MENU_SHADOW_FAR] = "Sombras distantes",
    [UI_MENU_SHADOW_FAR_DESC] = "Dobra a distância que o mapa de sombra do sol cobre, de 350 para 700 metros. O mesmo mapa de sombra passa a cobrir o dobro da distância, então as sombras além de 40 metros ficam mais suaves: use junto com as sombras em alta resolução.\n\nVale depois de reiniciar.",
    [UI_MENU_HUD_MINIMAL] = "HUD mínimo",
    [UI_MENU_HUD_MINIMAL_DESC] = "Esconde os contadores (ouro, fichas, itens, balões de retorno e garrafas de vida) e mantém os corações, o objetivo e os avisos de botão: menos coisa na tela e menos risco de marcar telas OLED e de plasma.\n\nVale depois de reiniciar.",
    [UI_MENU_HUD_COUNTERS] = "Contadores do HUD",
    [UI_MENU_HUD_COUNTERS_DESC] = "Dinâmico esmaece os contadores (ouro, fichas, itens, balões de retorno, garrafas de vida e de adrenalina, barris do canhão) e traz cada um de volta por 4 segundos quando o número muda. Oculto os mantém desligados.\n\nVale na hora.",
    [UI_MENU_HUD_OBJECTIVE] = "Objetivo do HUD",
    [UI_MENU_HUD_OBJECTIVE_DESC] = "Dinâmico esmaece a linha do objetivo e a traz de volta por 8 segundos quando o texto muda. Oculto a mantém desligada.\n\nVale na hora.",
    [UI_MENU_HUD_HEARTS] = "Corações do HUD",
    [UI_MENU_HUD_HEARTS_DESC] = "Dinâmico esmaece os corações e os traz de volta por 4 segundos depois de um dano e enquanto a vida estiver baixa. Oculto os mantém desligados.\n\nVale na hora.",
    [UI_MENU_HUD_SHOWN] = "Sempre",
    [UI_MENU_HUD_DYNAMIC] = "Dinâmico",
    [UI_MENU_HUD_HIDDEN] = "Oculto",
    [UI_MENU_CRT] = "Filtro CRT",
    [UI_MENU_CRT_DESC] = "Dá à imagem pronta, inclusive à HUD do jogo, o visual de uma tela CRT. Este menu e o painel continuam limpos. "
                         "Muda na hora.\n\n"
                         "Desligado: sem passes extras e sem memória extra. Grade de abertura Lottes: o crt-lottes de Timothy Lottes, uma grade de abertura "
                         "plana (visual parecido com PVM, não um modelo calibrado). TV comum Lottes: o mesmo shader, curvo, com máscara de sombra e brilho "
                         "do feixe. Hyllian Fast: o crt-hyllian-fast de Hyllian, linhas de varredura e uma máscara magenta e verde. zfast CRT: o "
                         "zfast de Greg Hogan, linhas de varredura mais suaves e uma máscara de abertura monocromática.\n\n"
                         "São filtros SDR: com o HDR do próprio jogo eles são ignorados, e a escolha é mantida.",
    [UI_MENU_CRT_LOTTES_GRILLE] = "Grade de abertura Lottes", [UI_MENU_CRT_LOTTES_TV] = "TV comum Lottes",
    [UI_MENU_CRT_HYLLIAN] = "Hyllian Fast", [UI_MENU_CRT_ZFAST] = "zfast CRT",
    [UI_MENU_CRT_NATIVE_HDR] = "ignorado com o HDR do próprio jogo",
    [UI_MENU_CRT_LINES] = "Linhas do CRT",
    [UI_MENU_CRT_LINES_DESC] = "As linhas da tela CRT virtual em que a imagem é desenhada, não a resolução de renderização. No máximo metade "
                               "da altura da janela; a largura segue a proporção da imagem. Uma altura de janela que não é "
                               "múltiplo exato das linhas pode mostrar moiré.",
    [UI_MENU_CRT_LINES_240] = "240", [UI_MENU_CRT_LINES_480] = "480", [UI_MENU_CRT_LINES_720] = "720",
    [UI_MENU_COLOR] = "Cor",
    [UI_MENU_COLOR_PRESET] = "Perfil de cor",
    [UI_MENU_COLOR_PRESET_DESC] = "Padrão do jogo usa as cores originais.\nVívido (OLED) aumenta o contraste e a cor.\n"
                                  "Clareza deixa a imagem um pouco mais clara e vívida.\n\n"
                                  "Ajustar qualquer controle deslizante muda o perfil para Personalizado.",
    [UI_MENU_COLOR_DEFAULT] = "Padrão do jogo", [UI_MENU_COLOR_VIVID] = "Vívido (OLED)", [UI_MENU_COLOR_CLARITY] = "Clareza",
    [UI_MENU_COLOR_CUSTOM] = "Personalizado",
    [UI_MENU_COLOR_BRIGHTNESS] = "Brilho", [UI_MENU_COLOR_BRIGHTNESS_DESC] = "Deixa a imagem mais clara ou mais escura. O padrão é 0%.",
    [UI_MENU_COLOR_CONTRAST] = "Contraste",
    [UI_MENU_COLOR_CONTRAST_DESC] = "Valores maiores deixam as áreas escuras mais escuras e as claras mais claras. O padrão é 100%.",
    [UI_MENU_COLOR_SATURATION] = "Saturação",
    [UI_MENU_COLOR_SATURATION_DESC] = "Valores maiores deixam as cores mais vívidas. O padrão é 100%.",
    [UI_MENU_COLOR_GAMMA] = "Gama",
    [UI_MENU_COLOR_GAMMA_DESC] = "Abaixo de 1,00 clareia sombras e tons médios. Acima de 1,00 os escurece.",
    [UI_MENU_HDR_GROUP] = "HDR (experimental)",
    [UI_MENU_HDR] = "Saída HDR",
    [UI_MENU_HDR_DESC] = "Realça as luzes da imagem SDR do jogo em uma tela HDR.\n\n"
                         "Ative o HDR antes nas configurações de vídeo do sistema.",
    [UI_MENU_HDR_NATIVE] = "HDR do próprio jogo",
    [UI_MENU_HDR_NATIVE_DESC] = "Usa o HDR do próprio jogo na atualização 3.2.0. As luzes seguem o Brilho de pico até 1400 nits. "
                                "Este modo desativa FSR 1, SMAA e os ajustes de cor.",
    [UI_MENU_HDR_PEAK] = "Brilho de pico",
    [UI_MENU_HDR_PEAK_DESC] = "Ajusta as luzes mais fortes ao brilho de pico da sua tela, em nits.",
    [UI_MENU_HDR_GAME] = "Brilho do jogo",
    [UI_MENU_HDR_GAME_DESC] = "Define o brilho dos brancos comuns no jogo e na HUD. Aumente se a imagem parecer escura demais.",
    [UI_MENU_HDR_UI] = "Brilho do menu de configurações",
    [UI_MENU_HDR_UI_DESC] = "Define o brilho dos brancos neste menu de configurações. A HUD do jogo segue o Brilho do jogo.",

    [UI_MENU_FRAME_RATE_GROUP] = "Taxa de quadros",
    [UI_MENU_FPS_LIMIT] = "Limite de taxa de quadros",
    [UI_MENU_DKB_FPS_LIMIT_DESC] = "Limita a taxa de quadros do jogo. Taxa do monitor usa a taxa de atualização atual da sua tela.",
    [UI_MENU_FPS_LIMIT_DESC] = "O máximo de quadros por segundo que o jogo desenha. Acima de 60 é experimental e requer que a Velocidade do jogo "
                               "siga o relógio. Ilimitado é experimental.",
    [UI_MENU_FPS_30] = "30 FPS", [UI_MENU_FPS_40] = "40 FPS", [UI_MENU_FPS_45] = "45 FPS",
    [UI_MENU_FPS_60] = "60 FPS", [UI_MENU_FPS_90] = "90 FPS", [UI_MENU_FPS_120] = "120 FPS", [UI_MENU_FPS_144] = "144 FPS",
    // the monitor's refresh rate; printf format with the rate in Hz when it is known
    [UI_MENU_FPS_DISPLAY] = "Taxa do monitor", [UI_MENU_FPS_DISPLAY_HZ] = "Taxa do monitor (%.0f Hz)",
    [UI_MENU_FPS_MATCH] = "Igualar ao monitor", [UI_MENU_FPS_MATCH_HZ] = "Igualar ao monitor (%.0f FPS)",
    [UI_MENU_FPS_UNLIMITED] = "Ilimitado",
    [UI_MENU_FPS_NEEDS_REALTIME] = "Ative \"Permitir taxas de quadros maiores\" e reinicie",
    [UI_MENU_REALTIME] = "Velocidade do jogo segue o relógio",
    [UI_MENU_REALTIME_DESC] = "Avança o jogo pelo tempo real, então um quadro lento não deixa o jogo mais lento.",
    [UI_MENU_DKB_REALTIME] = "Permitir taxas de quadros maiores",
    [UI_MENU_DKB_REALTIME_DESC] = "Libera a opção Limite de taxa de quadros, inclusive taxas acima de 60 FPS. "
                                "O tempo do jogo se adapta conforme o FPS muda. Este modo é experimental.",
    [UI_MENU_ANTILAG] = "AMD Anti-Lag 2 (experimental)",
    [UI_MENU_ANTILAG_DESC] = "GPUs AMD: cada quadro começa o mais tarde possível, para menos atraso nos comandos. Aparece só onde o "
                             "driver oferece suporte.",
    [UI_MENU_REFLEX] = "NVIDIA Reflex",
    [UI_MENU_REFLEX_DESC] = "GPUs NVIDIA: cada quadro começa o mais tarde possível, para menos atraso nos comandos. Não é usado "
                            "com geração de quadros. Aparece só onde o driver oferece suporte.",
    [UI_MENU_REFLEX_ON] = "Ligado", [UI_MENU_REFLEX_BOOST] = "Ligado + Boost",
    [UI_MENU_REFLEX2] = "NVIDIA Reflex 2 (Frame Warp)",
    [UI_MENU_REFLEX2_DESC] = "GPUs NVIDIA (nvngx_latewarp.dll): reprojeta cada quadro antes da exibição com o giro mais "
                             "recente do mouse. Mutuamente exclusivo com Reflex 1; não é usado com geração de quadros.",
    [UI_MENU_CLOTH_REALTIME] = "Tecidos pelo relógio",
    [UI_MENU_CLOTH_REALTIME_DESC] = "Avança tecidos e cabelos também pelo tempo real.",
    [UI_MENU_HIGHFPS_FIX] = "Correções de taxa de quadros alta",
    [UI_MENU_HIGHFPS_FIX_DESC] = "Corrige a física que se comporta mal acima de 30 quadros por segundo e objetos que ficam transparentes ou invisíveis acima de 60.",
    [UI_MENU_GAME_LANG] = "Idioma do jogo", [UI_MENU_GAME_LANG_DESC] = "Idioma dos textos e das vozes do jogo.",
    [UI_MENU_GAME_LANG_AUTO] = "Automático",
    [UI_MENU_OPERATION_MODE] = "Modo do console",
    [UI_MENU_OPERATION_MODE_DESC] = "Escolha qual modo do Switch o jogo usa. Dock é o perfil de TV. Portátil usa o perfil portátil.",
    [UI_MENU_MODE_DOCKED] = "Dock", [UI_MENU_MODE_HANDHELD] = "Portátil",
    [UI_MENU_ASSUME_FOCUS] = "Continuar em segundo plano",
    [UI_MENU_ASSUME_FOCUS_DESC] = "Mantém o jogo rodando enquanto você usa outra janela. Desligue para pausar ao trocar de janela.\n\n"
                                  "Pausar durante um carregamento pode impedir que ele termine.",

    [UI_MENU_AMIIBO_FOLDER] = "Pasta de amiibo",
    [UI_MENU_AMIIBO_FOLDER_DESC] = "Qual subpasta da sua pasta de amiibo a lista abaixo mostra.",
    [UI_MENU_AMIIBO_TOP] = "Pasta principal",
    [UI_MENU_AMIIBO] = "Amiibo no leitor",
    [UI_MENU_AMIIBO_DESC] = "O amiibo que o jogo encontra quando pede para você escanear um. Escolha-o e use a opção de amiibo "
                            "do jogo ou fale com um personagem que peça um; ele é escaneado cada vez que o jogo procura.\n\n"
                            "Nenhum: o jogo é informado de que não há leitor NFC.",
    [UI_MENU_AMIIBO_NONE] = "Nenhum",
    [UI_MENU_AMIIBO_EMPTY] = "Ainda não há arquivos de amiibo. Abra a pasta de amiibo abaixo e coloque nela seus próprios dumps de tags "
                             "(.bin ou .nfc do Flipper), em subpastas se quiser. Eles aparecem aqui em poucos segundos.",
    [UI_MENU_AMIIBO_OPEN] = "Arquivos de amiibo",
    [UI_MENU_AMIIBO_OPEN_DO] = "Abrir pasta",
    [UI_MENU_AMIIBO_OPEN_DESC] = "Abre a pasta de onde os arquivos de amiibo são lidos, para você adicioná-los ou removê-los. "
                                 "A tela inicial do programa de instalação também pode copiar arquivos ou uma pasta inteira para ela.\n\n"
                                 "amiibo_dir no dkb.ini indica outra pasta.",

    [UI_MENU_VOLUME] = "Volume", [UI_MENU_VOLUME_DESC] = "Ajusta o volume geral do jogo. Defina 0% para silenciar o jogo.", [UI_MENU_MUSIC_VOLUME] = "Volume da música", [UI_MENU_MUSIC_VOLUME_DESC] = "Só a música, abaixo do volume acima. Em 0 a música some e os efeitos e vozes continuam.",
    [UI_MENU_AUDIO_CHANNELS] = "Saída de áudio",
    [UI_MENU_AUDIO_CHANNELS_DESC] = "Escolha Estéreo ou surround 5.1. Automático usa 5.1 quando seu dispositivo de áudio padrão tem pelo menos seis canais.",
    [UI_MENU_CHANNELS_AUTO] = "Automático", [UI_MENU_CHANNELS_STEREO] = "Estéreo", [UI_MENU_CHANNELS_51] = "Surround 5.1",

    [UI_MENU_CONTROLLER] = "Controle", [UI_MENU_MOUSE_KEYBOARD] = "Mouse e teclado",
    [UI_MENU_MOTION] = "Controles de movimento", [UI_MENU_MOTION_DESC] = "Mirar com o giroscópio do controle.",
    [UI_MENU_GYRO_CALIBRATION] = "Calibração do desvio do giroscópio",
    [UI_MENU_GYRO_CALIBRATION_DESC] = "Subtrai o desvio do controle em repouso, medido com a linha de calibração "
                                      "abaixo. Os valores medidos continuam salvos quando isto está desligado.",
    [UI_MENU_GYRO_CALIBRATE] = "Calibrar giroscópio",
    [UI_MENU_GYRO_CALIBRATE_DESC] = "Mede o desvio do giroscópio em repouso e o remove. Apoie o controle em uma superfície ou "
                                    "segure-o parado por dois segundos.",
    [UI_MENU_GYRO_CALIBRATE_WAIT] = "Calibrando...",
    [UI_MENU_GYRO_CALIBRATED] = "%s, calibrado",
    [UI_MENU_GYRO_CALIBRATE_FAILED] = "A calibração falhou",
    [UI_MENU_GYRO_CALIBRATE_MOVED] = "O controle se mexeu: segure-o parado e tente de novo",
    [UI_MENU_GYRO_AUTO_BIAS] = "Aprender o desvio do giroscópio em repouso",
    [UI_MENU_GYRO_AUTO_BIAS_DESC] = "Aprende o desvio que sobra no giroscópio sempre que o controle fica parado sobre uma "
                                    "mesa e o subtrai. Para uma mira que escorrega devagar mesmo depois da "
                                    "calibração. Um controle segurado na mão não é usado para aprender. Experimental.",
    [UI_MENU_RUMBLE_STRENGTH] = "Intensidade da vibração",
    [UI_MENU_RUMBLE_STRENGTH_DESC] = "Quão forte o controle vibra.",
    [UI_MENU_RUMBLE_CURVE] = "Curva da vibração",
    [UI_MENU_RUMBLE_CURVE_DESC] = "Valores menores deixam as vibrações sutis mais fáceis de sentir.",
    [UI_MENU_RUMBLE_TRIGGERS] = "Vibração nos gatilhos (Xbox)",
    [UI_MENU_RUMBLE_TRIGGERS_DESC] = "Ativa a vibração nos gatilhos de controles Xbox compatíveis.",
    [UI_MENU_RENHDRUM] = "Vibração detalhada (RenHDrum)",
    [UI_MENU_RENHDRUM_DESC] = "Reproduz a vibração HD do jogo pelo RenHDrum em controles DualSense, Switch Pro e Xbox. Automático usa a biblioteca do RenHDrum quando ela está ao lado do jogo (a instalação a baixa); Desligado nunca a carrega, por exemplo se um controle Switch Pro de terceiros se comportar mal. Vale na próxima inicialização.",
    [UI_MENU_RENHDRUM_SPEAKER] = "Volume do alto-falante do controle (DualSense)",
    [UI_MENU_RENHDRUM_SPEAKER_DESC] = "Volume do alto-falante do controle DualSense usado pela vibração detalhada do RenHDrum. Defina como 0% para silenciar o alto-falante do controle mantendo a vibração háptica e os gatilhos adaptativos.",
    [UI_MENU_SWITCH2] = "Controles do Switch 2 (Bluetooth)",
    [UI_MENU_SWITCH2_DESC] = "Joy-Con 2 e Pro Controller 2 por Bluetooth, com vibração HD. Para emparelhar um, segure o botão Sync com o jogo aberto; depois disso qualquer botão o reconecta. Por USB funcionam sem esta opção. Vale na próxima inicialização.",
    [UI_MENU_PAD_LIBUSB] = "Controles do Switch 2 (USB / libusb)",
    [UI_MENU_PAD_LIBUSB_DESC] = "Controla o backend libusb do SDL, que ativa controles do Switch 2 e adaptadores de GameCube da Nintendo por USB sem o Steam. Automático o ativa no Windows só quando um deles já está conectado ao iniciar, evitando travamentos com alguns controles XInput; Ligado o mantém ativo para conectar com o jogo aberto; Desligado nunca carrega o libusb. Vale na próxima inicialização.",
    [UI_MENU_PAD_LAYOUT] = "Layout dos botões",
    [UI_MENU_PAD_LAYOUT_DESC] = "Escolha o layout físico dos botões frontais. Automático usa o layout do Switch quando o botão "
                                "da direita é marcado como A e troca A/B e X/Y no caso contrário.\n\n"
                                "Layout do Switch põe o A à direita e o X em cima. Trocar A/B e X/Y põe o A embaixo "
                                "e o X à esquerda, mantendo as letras de sempre nas indicações.\n\n"
                                "Layout do Switch + letras trocadas mantém as posições dos botões do Switch e troca A/B e X/Y "
                                "nas indicações de letras após reiniciar. Os símbolos do PlayStation seguem o layout ao iniciar.",
    [UI_MENU_PAD_LAYOUT_AUTO] = "Automático", [UI_MENU_PAD_LAYOUT_NINTENDO] = "Layout do Switch",
    [UI_MENU_PAD_LAYOUT_XBOX] = "Trocar A/B e X/Y", [UI_MENU_PAD_LAYOUT_XBOX_PROMPTS] = "Layout do Switch + letras trocadas",
    [UI_MENU_PAD_LAYOUT_IN_USE] = "em uso: %s",
    [UI_MENU_PAD_LAYOUT_PROMPTS_MISSING] = "faltam os arquivos de indicações: execute a instalação de novo",
    [UI_MENU_PAD_LAYOUT_PROMPTS_RESTART] = "As indicações mudam após reiniciar",
    [UI_MENU_DKB_PAD_LAYOUT_RESTART_DETAIL] = "Reinicie o jogo para atualizar as indicações de botões na tela conforme o layout escolhido.",
    [UI_MENU_PAD_PROMPTS] = "Estilo das indicações de botões",
    [UI_MENU_DKB_PAD_LAYOUT_DESC] = "Layout do Switch põe o A à direita e o X em cima. "
                                    "Trocar A/B e X/Y põe o A embaixo e o X à esquerda. Os controles mudam "
                                    "na hora. As indicações na tela são atualizadas após reiniciar.",
    [UI_MENU_PAD_PROMPTS_DESC] = "Escolha os ícones de botões na tela. Nintendo e Xbox usam suas respectivas letras. "
                                "PlayStation usa símbolos. Automático detecta controles PlayStation ao iniciar. "
                                "Todos os estilos de indicações valem após reiniciar.",
    [UI_MENU_PAD_PROMPTS_NINTENDO] = "Nintendo", [UI_MENU_PAD_PROMPTS_XBOX] = "Xbox",
    [UI_MENU_PAD_PROMPTS_PLAYSTATION] = "PlayStation",
    [UI_MENU_PAD_PROMPTS_KEYBOARD] = "Teclado",
    [UI_MENU_PAD_PROMPTS_KEYBOARD_SETUP] = "As indicações de teclado exigem executar a instalação de novo (ou tools/dkb_ps_prompts.py --keyboard)",
    [UI_MENU_STICK_DEADZONE] = "Zona morta do analógico",
    [UI_MENU_STICK_DEADZONE_DESC] = "Define quanto um analógico precisa se mover para ser registrado. Aumente se o personagem ou a câmera andar sozinho.",
    [UI_MENU_TRIGGER_THRESHOLD] = "Limiar dos gatilhos",
    [UI_MENU_TRIGGER_THRESHOLD_DESC] = "Quanto ZL e ZR precisam ser pressionados para contar como pressionados. Valores menores reagem mais cedo.",
    [UI_MENU_PAD_BACKGROUND] = "Controle em segundo plano",
    [UI_MENU_PAD_BACKGROUND_DESC] = "Ligado: o controle continua funcionando enquanto outra janela está na frente.\n\n"
                                   "Desligado: o jogo ignora o controle até a janela voltar para a frente, como faz com o teclado. "
                                   "Botões segurados quando a janela volta só contam depois de soltos.",
    [UI_MENU_MOUSE_CAMERA] = "Câmera direta com o mouse",
    [UI_MENU_MOUSE_CAMERA_DESC] = "O movimento do mouse gira diretamente a câmera de seguimento. Os outros modos de câmera interpretam o movimento do mouse como entrada de analógico.",
    [UI_MENU_MOUSE_SENS] = "Sensibilidade do mouse",
    [UI_MENU_MOUSE_SENS_DESC] = "Define quanto a câmera gira quando você move o mouse.",

    [UI_BINDS_HELP_KEYS] = "Clique em uma atribuição ou pressione Enter e depois pressione uma tecla ou botão do mouse. Delete ou Backspace a limpa. "
                           "Uma tecla já em uso passa para a nova ação.",
    [UI_BINDS_HELP_PAD] = "Pressione A em uma atribuição e depois um botão do controle. X a limpa. Botões já em uso "
                          "são trocados. O analógico esquerdo move e o direito controla a câmera.",
    [UI_BINDS_COL_KEY1] = "Principal", [UI_BINDS_COL_KEY2] = "Secundária",
    [UI_BINDS_GROUP_BUTTONS] = "Botões", [UI_BINDS_GROUP_MOVE] = "Movimento", [UI_BINDS_GROUP_CAMERA] = "Câmera",
    [UI_BINDS_PRESS_KEY] = "Pressione uma tecla ou botão do mouse para %s",
    [UI_BINDS_PRESS_PAD] = "Pressione um botão do controle para %s",
    [UI_BINDS_CANCEL_HINT] = "Esc cancela, ou aguarde %d s",
    [UI_BINDS_TAKEN] = "%s foi tirado de %s", [UI_BINDS_SWAPPED] = "%s trocou com %s",
    [UI_BINDS_SET] = "Atribuições para", [UI_BINDS_SET_PLAY] = "Jogo", [UI_BINDS_SET_MAP] = "Mapa",
    [UI_BINDS_SET_DESC] = "Jogo é o conjunto normal. Mapa é um segundo conjunto, que vale só enquanto a tela do mapa 3D está aberta.",
    [UI_BINDS_HELP_MAP] = "Valem só com o mapa aberto. Uma linha \"Igual ao jogo\" mantém a atribuição do jogo; "
                          "Delete ou Backspace devolve a linha a ela. Uma tecla dada a uma linha do mapa sai das outras linhas ali.",
    [UI_BINDS_SAME] = "Igual ao jogo",
    [UI_BINDS_RESET] = "Redefinir todas as atribuições",
    [UI_BINDS_RESET_DESC] = "Volta às teclas e aos botões de controle padrão. O layout de botões acima vale de novo: botões de controle remapeados ficam onde você os pôs até esta redefinição.",
    [UI_BIND_A] = "A", [UI_BIND_B] = "B", [UI_BIND_X] = "X", [UI_BIND_Y] = "Y",
    [UI_BIND_LCLICK] = "Clique do analógico esquerdo", [UI_BIND_RCLICK] = "Clique do analógico direito", [UI_BIND_L] = "L",
    [UI_BIND_R] = "R", [UI_BIND_ZL] = "ZL", [UI_BIND_ZR] = "ZR", [UI_BIND_PLUS] = "Plus", [UI_BIND_MINUS] = "Minus",
    [UI_BIND_LEFT] = "Direcional para a esquerda", [UI_BIND_UP] = "Direcional para cima",
    [UI_BIND_RIGHT] = "Direcional para a direita", [UI_BIND_DOWN] = "Direcional para baixo",
    [UI_BIND_LSTICK_LEFT] = "Mover para a esquerda", [UI_BIND_LSTICK_UP] = "Mover para a frente",
    [UI_BIND_LSTICK_RIGHT] = "Mover para a direita", [UI_BIND_LSTICK_DOWN] = "Mover para trás",
    [UI_BIND_RSTICK_LEFT] = "Câmera para a esquerda", [UI_BIND_RSTICK_UP] = "Câmera para cima",
    [UI_BIND_RSTICK_RIGHT] = "Câmera para a direita", [UI_BIND_RSTICK_DOWN] = "Câmera para baixo",
    [UI_BIND_DESC_A] = "Interagir, pegar, falar.", [UI_BIND_DESC_B] = "Correr, cancelar, voltar.",
    [UI_BIND_DESC_X] = "Pular.", [UI_BIND_DESC_Y] = "Atacar.", [UI_BIND_DESC_LCLICK] = "Agachar.",
    [UI_BIND_DESC_RCLICK] = "Visão em primeira pessoa.", [UI_BIND_DESC_L] = "Habilidades.",
    [UI_BIND_DESC_R] = "Arremessar uma arma.", [UI_BIND_DESC_ZL] = "Escudo, fixar alvo.", [UI_BIND_DESC_ZR] = "Arco.",
    [UI_BIND_DESC_PLUS] = "Menu, inventário.", [UI_BIND_DESC_MINUS] = "Mapa.",
    [UI_BIND_DESC_DPAD] = "Seleção rápida.",
    [UI_BIND_DESC_MOVE] = "Move o DK como o analógico esquerdo. O analógico esquerdo do controle também sempre funciona.",
    [UI_BIND_DESC_CAMERA] = "Gira a câmera como o analógico direito. O mouse e o analógico direito do controle também "
                            "sempre funcionam.",
    [UI_DKB_BIND_A] = "Pular. Confirma seleções nos menus.",
    [UI_DKB_BIND_B] = "Socar para baixo. Volta nos menus.",
    [UI_DKB_BIND_X] = "Socar para cima.",
    [UI_DKB_BIND_Y] = "Socar para a frente ou balançar o bloco que você está segurando.",
    [UI_DKB_BIND_LCLICK] = "Usa a ação do clique do analógico esquerdo definida nos controles do Bananza.",
    [UI_DKB_BIND_RCLICK] = "Usa a ação do clique do analógico direito definida nos controles do Bananza.",
    [UI_DKB_BIND_L] = "Segure para assobiar e revelar o caminho até o seu objetivo.",
    [UI_DKB_BIND_R] = "Usa o Tapa para coletar itens por perto e revelar objetos escondidos.",
    [UI_DKB_BIND_ZL] = "Rolar para a frente ou surfar no terreno enquanto segura um bloco.",
    [UI_DKB_BIND_ZR] = "Agarrar um bloco de terreno ou arremessar o bloco que você está segurando.",
    [UI_DKB_BIND_PLUS] = "Abrir o menu de pausa.",
    [UI_DKB_BIND_MINUS] = "Abrir o mapa.",
    [UI_DKB_BIND_LEFT] = "Ir para a forma Bananza desbloqueada anterior.",
    [UI_DKB_BIND_UP] = "Abrir o menu de Habilidades.",
    [UI_DKB_BIND_RIGHT] = "Ir para a próxima forma Bananza desbloqueada.",
    [UI_DKB_BIND_DOWN] = "Abrir o Modo Foto quando disponível.",
    [UI_DKB_BIND_MOVE] = "Mover o Donkey Kong nesta direção.",
    [UI_DKB_BIND_CAMERA] = "Girar a câmera nesta direção.",
    [UI_KEY_SPACE] = "Espaço", [UI_KEY_TAB] = "Tab", [UI_KEY_LSHIFT] = "Shift esquerdo", [UI_KEY_LCTRL] = "Ctrl esquerdo",
    [UI_KEY_UP] = "Seta para cima", [UI_KEY_DOWN] = "Seta para baixo", [UI_KEY_LEFT] = "Seta para a esquerda",
    [UI_KEY_RIGHT] = "Seta para a direita",
    [UI_KEY_MOUSE_L] = "Mouse esquerdo", [UI_KEY_MOUSE_R] = "Mouse direito", [UI_KEY_MOUSE_M] = "Mouse do meio",
    [UI_KEY_MOUSE_X1] = "Mouse 4", [UI_KEY_MOUSE_X2] = "Mouse 5",
    [UI_KEY_ENTER] = "Enter", [UI_KEY_BACKSPACE] = "Backspace", [UI_KEY_RSHIFT] = "Shift direito",
    [UI_KEY_RCTRL] = "Ctrl direito", [UI_KEY_LALT] = "Alt", [UI_KEY_CAPSLOCK] = "Caps Lock", [UI_KEY_INSERT] = "Insert",
    [UI_KEY_DELETE] = "Delete", [UI_KEY_HOME] = "Home", [UI_KEY_END] = "End", [UI_KEY_PAGEUP] = "Page Up",
    [UI_KEY_PAGEDOWN] = "Page Down", [UI_KEY_NUM_FMT] = "Num %s",
    [UI_KEY_WHEEL_UP] = "Wheel Up", [UI_KEY_WHEEL_DOWN] = "Wheel Down",
    [UI_PAD_SOUTH] = "Botão inferior", [UI_PAD_EAST] = "Botão direito", [UI_PAD_WEST] = "Botão esquerdo",
    [UI_PAD_NORTH] = "Botão superior", [UI_PAD_LSTICK] = "Analógico esquerdo", [UI_PAD_RSTICK] = "Analógico direito",
    [UI_PAD_L] = "Bumper esquerdo", [UI_PAD_R] = "Bumper direito", [UI_PAD_START] = "Start", [UI_PAD_BACK] = "Voltar",
    [UI_PAD_DPAD_LEFT] = "Direcional para a esquerda", [UI_PAD_DPAD_UP] = "Direcional para cima",
    [UI_PAD_DPAD_RIGHT] = "Direcional para a direita", [UI_PAD_DPAD_DOWN] = "Direcional para baixo",
    [UI_PAD_ZL] = "Gatilho esquerdo", [UI_PAD_ZR] = "Gatilho direito",
    [UI_PAD_LPADDLE1] = "Botão traseiro esquerdo", [UI_PAD_RPADDLE1] = "Botão traseiro direito",
    [UI_PAD_LPADDLE2] = "Botão traseiro esquerdo 2", [UI_PAD_RPADDLE2] = "Botão traseiro direito 2", [UI_PAD_TOUCHPAD] = "Touchpad",
    [UI_PAD_CROSS] = "Cruz", [UI_PAD_CIRCLE] = "Círculo", [UI_PAD_SQUARE] = "Quadrado", [UI_PAD_TRIANGLE] = "Triângulo",

    [UI_MENU_MENU_LANG] = "Idioma das configurações", [UI_MENU_MENU_LANG_DESC] = "Define o idioma do menu de configurações e do painel de desempenho. Padrão do sistema segue "
                             "o idioma do seu sistema: chinês se for chinês, russo se for russo, português do Brasil se for português e inglês nos demais casos.",
    [UI_MENU_MENU_LANG_AUTO] = "Padrão do sistema",
    [UI_MENU_THEME] = "Tema do menu", [UI_MENU_THEME_DK] = "Donkey Kong", [UI_MENU_THEME_CLASSIC] = "Clássico",
    [UI_MENU_THEME_DESC] = "Escolha o tema do Donkey Kong ou o tema clássico verde e dourado.",
    [UI_MENU_HINT] = "Dica ao iniciar", [UI_MENU_HINT_TEXT] = "F1 ou Minus + Plus: configurações e Sair do jogo",
    [UI_MENU_STALE_BUILD] = "Este jogo foi compilado com %s; a instalação é %s. Execute a instalação de novo para atualizar o jogo.",
    [UI_MENU_HINT_DESC] = "Mostra por alguns segundos como abrir o menu de configurações quando o jogo inicia.",

    [UI_MENU_ADV_WARNING] = "Estas opções servem para testes e solução de problemas. Altere-as só se souber o motivo.",
    [UI_MENU_GROUP_SCHED] = "Agendamento", [UI_MENU_GROUP_SHADERS] = "Shaders e pipelines",
    [UI_MENU_GROUP_TEXMEM] = "Texturas e memória", [UI_MENU_GROUP_FIXES] = "Correções de renderização",
    [UI_MENU_GROUP_VULKAN] = "Vulkan", [UI_MENU_GROUP_DIAG] = "Diagnóstico",
    [UI_MENU_ASYNC_PREEMPT] = "Preempção de núcleo virtual",
    [UI_MENU_ASYNC_PREEMPT_DESC] = "Permite que uma thread do jogo interrompa outra no mesmo núcleo virtual.",
    [UI_MENU_PREEMPT_OFF] = "Desligado", [UI_MENU_PREEMPT_ON] = "Ligado", [UI_MENU_PREEMPT_INHERIT] = "Só herança",
    [UI_MENU_REPLAY_ASYNC] = "Preparação de quadros da GPU em thread própria",
    [UI_MENU_REPLAY_ASYNC_DESC] = "Prepara os quadros para a GPU em uma thread separada em vez da thread do jogo. Adiciona até um quadro de latência.",
    [UI_MENU_REPLAY_THREADS] = "Threads gravando passes de renderização grandes",
    [UI_MENU_REPLAY_THREADS_DESC] = "Grava os desenhos dos passes de renderização grandes nesta quantidade de threads ao mesmo tempo. Automático usa 6 threads com 12 ou mais processadores lógicos e 4 com 6 a 11 (na AMD só placas dedicadas, no driver proprietário ou no RADV, onde foi medido); Desligado as grava em uma thread. Mais rápido em áreas cheias em CPUs com muitos núcleos.",
    [UI_MENU_TIMER_1MS] = "Timer de 1 ms do Windows",
    [UI_MENU_TIMER_1MS_DESC] = "Aumenta a resolução do timer do sistema para 1 ms, para um ritmo de quadros mais estável.",
    [UI_MENU_PIPE_WAIT] = "Tratamento de desenhos em espera",
    [UI_MENU_PIPE_WAIT_DESC] = "Padrão mantém o agendamento atual com um worker reservado para desenhos em espera; Antigo (draw) usa o agendamento anterior.",
    [UI_MENU_PIPE_WAIT_DEFAULT] = "Padrão", [UI_MENU_PIPE_WAIT_DRAW] = "Antigo (draw)",
    [UI_MENU_PIPE_SKIP] = "Desenhos ignorados enquanto um pipeline é criado",
    [UI_MENU_PIPE_SKIP_DESC] = "Quais desenhos são descartados em vez de esperar pelo pipeline.",
    [UI_MENU_PIPE_SKIP_STRICT] = "Estrito", [UI_MENU_PIPE_SKIP_ANY] = "Qualquer",
    [UI_MENU_PIPE_SKIP_FULLSCREEN] = "Passes de tela cheia",
    [UI_MENU_LIB_PREBUILD] = "Pré-criação de bibliotecas de estágio",
    [UI_MENU_LIB_PREBUILD_DESC] = "Cria bibliotecas de estágios de shader antecipadamente, em segundo plano.",
    [UI_MENU_LIB_PREBUILD_THREADS] = "Threads da pré-criação de bibliotecas",
    [UI_MENU_LIB_PREBUILD_THREADS_DESC] = "Threads usadas na pré-criação; Automático escolhe um número a partir da sua CPU.",
    [UI_MENU_PIPE_PREBUILD] = "Pré-criação de pipelines",
    [UI_MENU_PIPE_PREBUILD_DESC] = "Cria antecipadamente os pipelines conhecidos.",
    [UI_MENU_PREWARM_XLATE] = "Pré-aquecimento do tradutor",
    [UI_MENU_PREWARM_XLATE_DESC] = "Threads que traduzem shaders conhecidos ao iniciar; Automático usa metade das threads da CPU, no máximo 16.",
    [UI_MENU_GPL] = "Biblioteca de pipelines gráficos",
    [UI_MENU_GPL_DESC] = "Usa a extensão de biblioteca de pipelines do Vulkan; desligue se o seu driver se comportar mal com ela.",
    [UI_MENU_ASTC] = "Decodificação de texturas ASTC", [UI_MENU_ASTC_DESC] = "Onde as texturas ASTC comprimidas são decodificadas.",
    [UI_MENU_ASTC_AUTO] = "Automático", [UI_MENU_ASTC_GPU] = "Shader da GPU", [UI_MENU_ASTC_NATIVE] = "Nativo",
    [UI_MENU_ASTC_CPU] = "CPU",
    [UI_MENU_MEMORY] = "Modo de memória da GPU", [UI_MENU_MEMORY_DESC] = "Como a memória do jogo é compartilhada com a GPU.",
    [UI_MENU_MEMORY_AUTO] = "Automático", [UI_MENU_MEMORY_IMPORT] = "Import", [UI_MENU_MEMORY_MIRROR] = "Mirror",
    [UI_MENU_MEMORY_VERIFY] = "Verify",
    [UI_MENU_TEX_ALIAS] = "Aliasing de texturas", [UI_MENU_TEX_ALIAS_DESC] = "Uma textura nova criada sobre a memória de uma textura ativa começa com o conteúdo dela em vez de vazia.",
    [UI_MENU_TEX_VRAM_PRESSURE] = "Limite de memória de texturas", [UI_MENU_TEX_VRAM_PRESSURE_DESC] = "Porcentagem da memória de vídeo acima da qual as texturas liberadas pelo jogo são descartadas (voltam do armazenamento quando usadas de novo). 0 as mantém.",
    [UI_MENU_ASTC_BC] = "Comprimir ASTC para BC3", [UI_MENU_ASTC_BC_DESC] = "Com o decodificador na GPU: recodifica as texturas ASTC decodificadas para BC3, um quarto da memória de vídeo. Para GPUs com 4 GB ou menos; as texturas ficam um pouco mais quadriculadas.",
    [UI_MENU_LOD_GUARD] = "Proteção de LOD", [UI_MENU_LOD_GUARD_DESC] = "Evita objetos piscando no lugar errado ou um fundo distante achatado por um quadro, esperando o jogo terminar de reescrever os dados de nível de detalhe antes de a GPU os ler.",
    [UI_MENU_FIX_C0] = "Correção do buffer de constantes",
    [UI_MENU_FIX_C0_DESC] = "Preenche o banco de constantes c0 reservado do driver (tamanhos de armazenamento, tamanho do dispatch, tamanho do ponto, instância base) em vez de ler zeros.",
    [UI_MENU_FIX_ZERO] = "Zerar a nova memória da GPU",
    [UI_MENU_FIX_ZERO_DESC] = "Novos pools de memória da GPU começam preenchidos com zeros, como a memória do Switch.",
    [UI_MENU_LIST_RESTART] = "Reinício de primitivas em listas",
    [UI_MENU_LIST_RESTART_DESC] = "Aplica o reinício de primitivas do jogo aos desenhos de listas de triângulos, como o Switch faz. Sem isso os índices de reinício são desenhados como vértices: triângulos longos e esticados, por exemplo no mapa. Requer uma GPU com primitiveTopologyListRestart.",
    [UI_MENU_BIND_SKIP] = "Pular binds repetidos",
    [UI_MENU_BIND_SKIP_DESC] = "Otimização: pula os binds que não mudaram.",
    [UI_MENU_SHADER_MEMO] = "Memo de shaders", [UI_MENU_SHADER_MEMO_DESC] = "Otimização: lembra as buscas de shaders.",
    [UI_MENU_PIPE_MEMO] = "Memo de pipelines", [UI_MENU_PIPE_MEMO_DESC] = "Otimização: reaproveita o pipeline do desenho anterior quando o estado se repete.",
    [UI_MENU_TEX_MEMO] = "Memo de binds de texturas", [UI_MENU_TEX_MEMO_DESC] = "Otimização: lembra os descritores de texturas entre desenhos.",
    [UI_MENU_DESC_TEMPLATE] = "Templates de descritores",
    [UI_MENU_DESC_TEMPLATE_DESC] = "Otimização: atualiza descritores em lote.",
    [UI_MENU_PUSH_SKIP] = "Pular push constants repetidas",
    [UI_MENU_PUSH_SKIP_DESC] = "Otimização: pula as push constants que não mudaram.",
    [UI_MENU_SPLIT_DRAWS] = "Envio antecipado para a GPU",
    [UI_MENU_SPLIT_DRAWS_DESC] = "Envia o trabalho da GPU em partes a cada N desenhos entre passes, para a GPU começar mais cedo; 0 desliga.",
    [UI_MENU_VK_VALIDATION] = "Camada de validação",
    [UI_MENU_VK_VALIDATION_DESC] = "Verifica cada chamada do Vulkan e deixa o jogo bem mais lento.",
    [UI_MENU_VK_VALIDATION_MISSING] = "A camada de validação não está instalada.",
    [UI_MENU_VK_DYN_VERTEX] = "Estado de vértices dinâmico",
    [UI_MENU_VK_DYN_VERTEX_DESC] = "Força a entrada de vértices dinâmica ligada ou desligada; o padrão depende da GPU.",
    [UI_MENU_VK_DYN_A2C] = "Alpha to coverage dinâmico",
    [UI_MENU_VK_DYN_A2C_DESC] = "Força o alpha to coverage dinâmico ligado ou desligado. Padrão: desligado no driver da AMD para RDNA 2 e "
                                "anteriores, que desenha os personagens pretos com ele, e ligado nos demais.",
    [UI_MENU_VK_SUBGROUP_PIN] = "Fixar tamanho do subgrupo", [UI_MENU_VK_SUBGROUP_PIN_DESC] = "Fixa o tamanho do subgrupo dos shaders.",
    [UI_MENU_TRACE] = "Registro de desempenho", [UI_MENU_TRACE_DESC] = "Grava os tempos dos quadros em um arquivo.",
    [UI_MENU_FLIGHT] = "Gravador de voo",
    [UI_MENU_FLIGHT_DESC] = "Guarda um histórico curto e o salva quando um quadro trava.",
    [UI_MENU_FLIGHT_SPIKE_MS] = "Limite de travada (ms)",
    [UI_MENU_FLIGHT_SPIKE_MS_DESC] = "Tempo de quadro que conta como travada.",
    [UI_MENU_INPUT_RECORD] = "Gravação de comandos",
    [UI_MENU_INPUT_RECORD_DESC] = "Grava seus comandos em um arquivo para relatórios de bugs.",
    [UI_MENU_OPEN_LOG] = "Abrir pasta de logs", [UI_MENU_OPEN_LOG_DESC] = "Mostra a pasta com os arquivos de log.",
    [UI_MENU_COPY_INFO] = "Copiar informações do sistema",
    [UI_MENU_COPY_INFO_DESC] = "Copia GPU, driver, CPU, RAM e as configurações alteradas para a área de transferência.",
    [UI_MENU_SAVE_REPORT] = "Salvar relatório de bug",
    [UI_MENU_SAVE_REPORT_DESC] = "Grava um zip com as informações do sistema, logs e configurações na pasta reports ao lado do dkb.exe e a mostra. Anexe-o a uma issue do GitHub.",
    [UI_MENU_SAVE_REPORT_DONE] = "Salvo",
    [UI_MENU_COPY_INFO_DONE] = "Copiado", [UI_MENU_ACTION_FAILED] = "não funcionou",
    [UI_MENU_RESET] = "Redefinir todas as configurações para o padrão", [UI_MENU_RESET_DESC] = "Vale para todas as abas.",
    [UI_MENU_RESET_CONFIRM] = "Redefinir todas as configurações para o padrão?", [UI_MENU_RESET_YES] = "Redefinir",
    [UI_MENU_RESET_NO] = "Cancelar",
    [UI_MENU_TAB_MODS] = "Mods",
    [UI_MENU_MODS_NOTE] = "As mudanças valem na próxima inicialização. Clique em um mod ou pressione A para ligá-lo ou desligá-lo; esquerda e direita o movem na ordem, e o primeiro mod vence quando dois usam o mesmo arquivo.",
    [UI_MENU_MODS_EMPTY] = "Ainda não há mods. Coloque cada mod em sua própria pasta dentro da pasta mods ao lado do dkb.exe (Abrir pasta de mods abaixo) e reinicie o jogo. Veja docs/mods.md.",
    [UI_MENU_MODS_OFF] = "Os mods estão desligados (DKB_ROMFS_MODS=0).",
    [UI_MENU_MODS_OPEN] = "Abrir pasta de mods",
    [UI_MENU_MODS_OPEN_DESC] = "Mostra a pasta de mods ao lado do dkb.exe e a cria se ela não existir.",
    [UI_MENU_MODS_LOOSE] = "Arquivos soltos",
    [UI_MENU_MODS_BY] = "por %s", [UI_MENU_MODS_FILES] = "%u arquivos",
    [UI_MENU_MODS_OVERRIDDEN] = "%u sobrescritos por mods superiores",
    [UI_MENU_MODS_PATCHES] = "patches de código exigem a instalação",
    [UI_MENU_MODS_DETAIL] = "%u substituem, %u adicionam. Pasta: %s (layout %s).",
    [UI_MENU_TAB_DEBUG] = "Debug",
    [UI_MENU_DBG_NOTE] = "Para testes e relatórios de bugs: aparece porque debug_menu está ligado no dkb.ini (ou DKB_DEBUG_MENU=1). Mudar uma opção aqui pode deixar o jogo mais lento ou instável.",
    [UI_MENU_DBG_GROUP_LIVE] = "Números ao vivo",
    [UI_MENU_DBG_GROUP_SWITCHES] = "Opções de debug",
    [UI_MENU_DBG_GROUP_ACTIONS] = "Relatório",
    [UI_MENU_DBG_FPS] = "Taxa de quadros",
    [UI_MENU_DBG_FRAME] = "Tempo de quadro",
    [UI_MENU_DBG_REPLAY] = "Tempo de replay",
    [UI_MENU_DBG_DRAWS] = "Desenhos por quadro",
    [UI_MENU_DBG_PIPES_BUILT] = "Pipelines criados",
    [UI_MENU_DBG_PIPES_QUEUED] = "Pipelines na fila",
    [UI_MENU_DBG_PIPES_DESC] = "Pipelines gráficos criados desde que a aba foi aberta pela primeira vez nesta sessão (os contadores rodam enquanto esta aba ou o painel completo está visível).",
    [UI_MENU_DBG_COUNTER_DESC] = "Somente leitura; atualizado enquanto esta aba está aberta.",
    [UI_MENU_DBG_STALLS] = "Travamentos",
    [UI_MENU_DBG_STALLS_DESC] = "Vezes em que o watchdog de travamento não encontrou quadro apresentado durante o Tempo de dump de travamento; cada uma tem um dump no log.",
    [UI_MENU_DBG_PROFILE] = "Perfil do dispositivo",
    [UI_MENU_DBG_MODS] = "Mods ativos",
    [UI_MENU_DBG_BUILD] = "Versão do jogo",
    [UI_MENU_DBG_FIX_VS_FAULT] = "Pular light-quad",
    [UI_MENU_DBG_FIX_VS_FAULT_ALL] = "Todas as GPUs",
    [UI_MENU_DBG_FIX_VS_FAULT_DESC] = "O salto do estágio de vértices que causa falha em GPUs NVIDIA na descida do Snow World (docs/dkb-testing.md). Todas as GPUs o executa em qualquer lugar, para comparar uma perda de dispositivo na AMD.",
    [UI_MENU_DBG_STALL_DUMP] = "Tempo de dump de travamento",
    [UI_MENU_DBG_STALL_DUMP_DESC] = "Segundos sem quadro apresentado antes de o log receber o dump do agendador. 0 desliga.",

    [UI_MENU_OV_FPS] = "%.0f FPS", [UI_MENU_OV_FPS_FG] = "%.0f (%.0f) FG", [UI_MENU_OV_FRAME_MS] = "%.1f ms", [UI_MENU_OV_GAME_PCT] = "jogo %.0f%%",
    [UI_MENU_OV_MAX_MS] = "máx. %.1f ms",
    [UI_MENU_OV_GPU] = "GPU", [UI_MENU_OV_CPU] = "CPU", [UI_MENU_OV_RAM] = "RAM", [UI_MENU_OV_VRAM] = "VRAM",
    [UI_MENU_OV_TEMP] = "Temperatura", [UI_MENU_OV_POWER] = "Consumo", [UI_MENU_OV_CLOCK] = "Clock",
    [UI_MENU_OV_NONE] = "-",
    [UI_MENU_OV_REPLAY] = "Preparação de quadros da GPU", [UI_MENU_OV_GPU_TIME] = "GPU ocupada por quadro",
    [UI_MENU_OV_PIPE_WAIT] = "Esperas de pipeline",
    [UI_MENU_OV_SHADER_WAIT] = "Esperas de shader", [UI_MENU_OV_TEX_UPLOADS] = "Envios de textura",
    [UI_MENU_OV_PART_GAME] = "Jogo", [UI_MENU_OV_PART_TEX] = "Esperas de textura", [UI_MENU_OV_PART_FENCE] = "Esperas da GPU",
    [UI_MENU_OV_PART_PRESENT] = "Esperas de apresentação", [UI_MENU_OV_PART_PACE] = "Limite de quadros",
    [UI_MENU_OV_FMT_PCT] = "%.0f%%", [UI_MENU_OV_FMT_TEMP] = "%.0f °C", [UI_MENU_OV_FMT_POWER] = "%.0f W",
    [UI_MENU_OV_FMT_MHZ] = "%.0f MHz", [UI_MENU_OV_FMT_GB] = "%.1f GB", [UI_MENU_OV_FMT_GB_OF] = "/ %.1f GB",
    [UI_MENU_OV_GAME_GB] = "jogo %.1f GB", [UI_MENU_OV_FMT_MS] = "%.2f ms", [UI_MENU_OV_PER_FRAME] = "%.1f por quadro",
    [UI_MENU_OV_WINDOW] = "Janela", [UI_MENU_OV_OUTPUT] = "Imagem do jogo", [UI_MENU_OV_SCENE] = "Cena 3D",
    [UI_MENU_OV_SCALING] = "Escala", [UI_MENU_OV_LIMIT] = "Limite de quadros", [UI_MENU_OV_PRESENT] = "Apresentação",
    [UI_MENU_OV_GAME_TIMING] = "Tempo do jogo",
    [UI_MENU_OV_FMT_SIZE] = "%ux%u", [UI_MENU_OV_FMT_SCENE] = "%ux%u, %.0f%%",
    [UI_MENU_OV_FMT_UPSCALE] = "%ux%u -> %ux%u",
    [UI_MENU_OV_NO_UPSCALER] = "sem upscaler",
    [UI_MENU_OV_FMT_SHARP] = "%s, nitidez %d%%", [UI_MENU_OV_SCALE_NONE] = "nenhuma (1:1)",
    [UI_MENU_OV_SCALE_BILINEAR] = "bilinear",
};

// Italian menu text by alewe (Discord), 15 December 2026.
static const char *const text_it[UI_TEXT_COUNT] = {
    [UI_MENU_SPLASH_STARTING] = "AVVIO IN CORSO", [UI_MENU_SPLASH_SHADERS] = "PREPARAZIONE SHADER",
    [UI_MENU_SPLASH_PIPELINES] = "CREAZIONE PIPELINE", [UI_MENU_SPLASH_GAME] = "AVVIO DEL GIOCO",
    [UI_MENU_SPLASH_COUNT_SHADERS] = "%s di %s shader", [UI_MENU_SPLASH_COUNT_PIPELINES] = "%s di %s pipeline",
    [UI_MENU_SPLASH_LEFT_SECONDS] = "circa %d s alla fine di questa fase",
    [UI_MENU_SPLASH_LEFT_MINUTES] = "circa %d min alla fine di questa fase",
    [UI_MENU_SPLASH_VERSION] = "v%s  \xc2\xb7  gioco %s",
    [UI_MENU_SPLASH_TIP_FULLSCREEN] = "F11 passa da finestra a schermo intero e viceversa.",
    [UI_MENU_SPLASH_TIP_SETTINGS] = "Nel gioco, F1 o Esc aprono le impostazioni, come il tasto Home del controller.",
    [UI_MENU_SPLASH_TIP_OVERLAY] = "Nel gioco, F10 mostra l'overlay delle prestazioni.",
    [UI_MENU_SPLASH_TIP_GRAPHICS] = "Upscaler e HDR si trovano nella scheda Grafica delle impostazioni.",
    [UI_MENU_SPLASH_TIP_FRAME_RATE] = "Limite di fps e frame generation sono nella scheda Schermo delle impostazioni.",
    [UI_MENU_SPLASH_TIP_REMAP] = "Tasti e pulsanti si possono riassegnare nella scheda Comandi delle impostazioni.",
    [UI_MENU_SPLASH_TIP_KEPT] = "Ciò che viene preparato ora resta salvato: i prossimi avvii saranno più rapidi.",
    [UI_MENU_SPLASH_TIP_TABS] = "Nelle impostazioni, Q ed E passano da una scheda all'altra.",
    [UI_MENU_PAD_DEVICE] = "Controller in uso", [UI_MENU_PAD_DEVICE_AUTO_FMT] = "Auto: %s",
    [UI_MENU_PAD_DEVICE_DESC] = "Scegli quale controller usare. Le modifiche hanno effetto subito.\n\n"
        "Con la co-op disattivata, un controller appena collegato può diventare il Giocatore 1. Se il controller attivo si scollega, ne subentra un altro disponibile.\n\n"
        "Le scelte manuali si applicano subito. Giocatore singolo e co-op salvano assegnazioni separate per il Giocatore 1. "
        "Auto parte con un controller disponibile.\n\n"
        "Tastiera e mouse restano disponibili.",
    [UI_MENU_COOP] = "Co-op",
    [UI_MENU_COOP_DESC] = "Sì: un secondo controller collegato può giocare come Giocatore 2.\n\n"
        "No: un controller appena collegato può diventare il Giocatore 1. Ricollega un controller già connesso, o selezionalo in Controller in uso.",
    [UI_MENU_PAD2_DEVICE] = "Controller del Giocatore 2",
    [UI_MENU_PAD2_DEVICE_DESC] = "Auto usa un controller disponibile. L'assegnazione manuale riserva quel controller al Giocatore 2 "
        "se un altro controller può fare da Giocatore 1. Se le due assegnazioni indicano lo stesso controller, ha la precedenza il Giocatore 1.",
    [UI_MENU_PAD2_NEEDS_COOP] = "Richiede la co-op",
    [UI_MENU_PAD_SHORTCUTS] = "Scorciatoie da controller",
    [UI_MENU_PAD_SHORTCUTS_DESC] = "Sì: Più + Meno o Guida/Home aprono le impostazioni, L3 + R3 cambia l'overlay delle prestazioni.\n\nNo: il controller non ha scorciatoie e ogni tasto va al gioco (utile su Steam Deck, le cui scorciatoie usano questi tasti). F1 sulla tastiera apre comunque le impostazioni.",
    [UI_MENU_PAD_FULLSCREEN_HOLD] = "Schermo intero tenendo premuto",
    [UI_MENU_PAD_FULLSCREEN_HOLD_DESC] = "No: Più + Meno apre o chiude le impostazioni.\n\nSì: tieni premuti Più + Meno per 0,5 secondi per passare a schermo intero.\n\nGuida/Home e F1 sulla tastiera restano disponibili in entrambi i casi.",
    [UI_MENU_SHORTCUT_SETTINGS_COMBO_DESC] = "Premi insieme i due tasti assegnati a Più e Meno per aprire o chiudere le impostazioni.\n\nLa scorciatoia segue le assegnazioni attuali.\n\nEquivalente da tastiera: F1.",
    [UI_MENU_SHORTCUTS] = "Scorciatoie",
    [UI_MENU_SHORTCUT_READONLY] = "Scorciatoie di sola lettura",
    [UI_MENU_SHORTCUT_SETTINGS] = "Apri le impostazioni",
    [UI_MENU_SHORTCUT_SETTINGS_DESC] = "Premi il tasto Guida o Home per aprire o chiudere le impostazioni.\n\nEquivalente da tastiera: F1.\n\nIl client o il sistema operativo deve passare questo tasto al gioco.",
    [UI_MENU_SHORTCUT_FULLSCREEN] = "Schermo intero sì/no",
    [UI_MENU_SHORTCUT_FULLSCREEN_DESC] = "Tieni premuti insieme i due tasti mostrati per 0,5 secondi per passare a schermo intero o uscirne.\n\nRilasciali entrambi prima di ripetere.\n\nEquivalente da tastiera: F11.",
    [UI_MENU_SHORTCUT_PERFORMANCE] = "Dati sulle prestazioni",
    [UI_MENU_SHORTCUT_PERFORMANCE_DESC] = "Premi insieme le due levette per scorrere i dati sulle prestazioni: No, FPS, Completo e Dettaglio.\n\nLa scorciatoia segue le assegnazioni attuali delle levette.\n\nEquivalente da tastiera: F10.",
    [UI_MENU_PAD_CONNECTED] = "Collegato",
    [UI_MENU_PAD_WAITING] = "Collega un controller per riprendere",
    [UI_MENU_PAD_NONE] = "Nessun controller collegato",
    [UI_MENU_PAD_SAVED] = "Controller salvato",
    SWKBD("Inserimento testo", "Inserisci un nome", "Cavallo", "OK", "Annulla", "Controller: A = OK, B = Annulla"),

    [UI_MENU_TITLE] = "Impostazioni",
    [UI_MENU_TAB_DISPLAY] = "Schermo", [UI_MENU_TAB_GRAPHICS] = "Grafica",
    [UI_MENU_TAB_GAME] = "Gioco", [UI_MENU_TAB_SOUND] = "Audio",
    [UI_MENU_TAB_CONTROLS] = "Comandi", [UI_MENU_TAB_MENU] = "Menu", [UI_MENU_TAB_ADVANCED] = "Avanzate",
    [UI_MENU_TAB_AMIIBO] = "Amiibo",
    [UI_MENU_CONTINUE] = "Continua", [UI_MENU_QUIT] = "Esci dal gioco",
    [UI_MENU_ON] = "Sì", [UI_MENU_OFF] = "No", [UI_MENU_AUTO] = "Automatico", [UI_MENU_IS_DEFAULT] = "Predefinito",
    [UI_MENU_AFTER_RESTART] = "Richiede il riavvio", [UI_MENU_SET_BY_ENV] = "Bloccato da variabile d'ambiente",
    [UI_MENU_SAVE_FAILED] = "impossibile salvare le impostazioni",
    [UI_MENU_VERSION] = "DKB Recomp %s, gioco %s",
    [UI_MENU_SUPPORT] = "Sostieni il progetto: ko-fi.com/lucasblippng",

    [UI_MENU_FULLSCREEN] = "Schermo intero", [UI_MENU_FULLSCREEN_DESC] = "Il gioco riempie lo schermo; si attiva o disattiva con F11.",
    [UI_MENU_WINDOW_MODE] = "Modalità finestra",
    [UI_MENU_WINDOW_MODE_DESC] = "F11 alterna tra la finestra e l'ultima modalità a schermo intero usata.",
    [UI_MENU_WINDOW_MODE_WINDOWED] = "In finestra", [UI_MENU_WINDOW_MODE_BORDERLESS] = "Senza bordi",
    [UI_MENU_WINDOW_MODE_FULLSCREEN] = "Schermo intero",
    [UI_MENU_WINDOW_SIZE] = "Dimensione finestra", [UI_MENU_WINDOW_SIZE_DESC] = "Imposta la dimensione della finestra in modalità In finestra.",
    [UI_MENU_WINDOW_SIZE_CUSTOM] = "Personalizzata",
    [UI_MENU_WINDOWED_ONLY] = "Disponibile solo in finestra",
    [UI_MENU_PRESENT] = "Sincronizzazione", [UI_MENU_PRESENT_DESC] = "VSync attende l'aggiornamento dello schermo.\n"
                             "Mailbox mostra a ogni aggiornamento l'ultimo frame completato, se supportato.\n"
                             "Immediata invia i frame appena sono pronti e può causare tearing.",
    [UI_MENU_PRESENT_MAILBOX] = "Mailbox", [UI_MENU_PRESENT_VSYNC] = "VSync", [UI_MENU_PRESENT_IMMEDIATE] = "Immediata",
    [UI_MENU_PRESENT_IN_USE] = "in uso: %s",
    [UI_MENU_FRAME_GEN] = "Frame generation (sperimentale)",
    [UI_MENU_FRAME_GEN_DESC] = "Mostra frame generati tra un frame del gioco e l'altro per un movimento più fluido, al costo di un po' di ritardo nei comandi. "
                               "Movimenti rapidi e stacchi di camera possono causare artefatti.\n\n"
                               "No: solo i frame del gioco, nessun ritardo aggiunto. Automatico: un frame per ogni aggiornamento dello schermo, "
                               "mostrato un frame di gioco più tardi. Da 2x a 8x: quel numero di frame per ogni frame del gioco, e non più di quanti lo schermo possa mostrare.\n\n"
                               "Richiede Sincronizzazione impostata su Mailbox o Immediata. "
                               "I frame generati vengono omessi dopo uno scatto e quando il frame successivo del gioco è già in attesa.",
    [UI_MENU_FRAME_GEN_2X] = "2x", [UI_MENU_FRAME_GEN_3X] = "3x", [UI_MENU_FRAME_GEN_4X] = "4x", [UI_MENU_FRAME_GEN_5X] = "5x",
    [UI_MENU_FRAME_GEN_6X] = "6x", [UI_MENU_FRAME_GEN_7X] = "7x", [UI_MENU_FRAME_GEN_8X] = "8x",
    [UI_MENU_FRAME_GEN_VSYNC] = "non attiva con VSync",
    [UI_MENU_FRAME_GEN_BY] = "Frame generation di",
    [UI_MENU_FRAME_GEN_BY_DESC] = "Integrata crea i frame dalla sola immagine. AMD FSR 3.1 usa anche profondità e movimento della scena "
                                  "e un flusso ottico, con più lavoro per la GPU. NVIDIA DLSS usa gli stessi dati con DLSS Frame Generation, "
                                  "su RTX 40 o successive (decide NGX; solo Windows). "
                                  "Entrambe creano solo la modalità 2x.\n\n"
                                  "Entrambe richiedono un upscaler temporale (DLSS, FSR 3.1 o FSR 4) con il 3D disegnato sotto la risoluzione di uscita; "
                                  "i frame che non riescono a creare vengono fatti da quella integrata.\n\n"
                                  "AMD FSR 4 (ML) li crea con la frame generation di AMD basata su machine learning, da un pacchetto che crei "
                                  "dalla tua copia della libreria di AMD (docs/dkb-framegen.md). Richiede lo stesso upscaler e "
                                  "un riavvio dopo la prima selezione.",
    [UI_MENU_FRAME_GEN_BUILTIN] = "Integrata", [UI_MENU_FRAME_GEN_FSR3] = "AMD FSR 3.1", [UI_MENU_FRAME_GEN_FSR4] = "AMD FSR 4 (ML)",
    [UI_MENU_FRAME_GEN_DLSS] = "NVIDIA DLSS",
    [UI_MENU_FRAME_GEN_BY_NEEDS] = "richiede DLSS, FSR 3.1 o FSR 4 con il 3D sotto la risoluzione di uscita",
    [UI_MENU_MIRROR_BUDGET] = "Limite memoria Mirror",
    [UI_MENU_MIRROR_BUDGET_DESC] = "Un tetto alla memoria video occupata dalle copie della memoria di gioco (modalità memoria GPU: Mirror), per lasciare spazio alle texture sulle schede con poca memoria. "
                                   "Automatico concede un quarto della scheda, al massimo 3 GiB, e un ottavo su schede da 4,5 GiB o meno. "
                                   "La memoria a cui viene negata la copia viene letta dalla GPU dalla memoria di sistema. Provalo se il gioco rallenta dopo un po' su una scheda con 8 GB o meno.",
    [UI_MENU_MIRROR_BUDGET_NONE] = "Nessun limite", [UI_MENU_FMT_MIB] = "%s MiB",
    [UI_MENU_LOD_BIAS] = "Dettaglio texture con upscaling (sperimentale)",
    [UI_MENU_LOD_BIAS_AMD] = "Regola di AMD",
    [UI_MENU_LOD_BIAS_DESC] = "Con FSR 3.1, FSR 4 o DLSS e la risoluzione della scena 3D diversa da Piena, le texture vengono scelte per l'immagine piccola e restano sfocate dopo l'upscaling.\n\n"
                              "No: il dettaglio texture originale del gioco. Automatico: le texture vengono scelte per la dimensione finale, così superfici e scritte sono più nitide; "
                              "i motivi fini possono sfarfallare di più. Regola di AMD: un gradino più nitido di Automatico, come consiglia la documentazione FSR di AMD; "
                              "i motivi fini possono sfarfallare ancora di più. Non ha effetto con l'upscaler del gioco.\n\nSi applica dopo il riavvio.",
    [UI_MENU_GPU] = "Scheda video", [UI_MENU_GPU_DESC] = "Scegli quale scheda video esegue il gioco. Usa Automatico, a meno che non ti serva una scheda specifica.",
    [UI_MENU_GPU_AUTO] = "Automatico",
    [UI_MENU_PERF_OVERLAY] = "Overlay prestazioni",
    [UI_MENU_PERF_OVERLAY_DESC] = "Mostra gli FPS in alto a destra. Contatore li mostra con un numero grande senza sfondo. Completo aggiunge il grafico del frame time e le statistiche hardware. "
                                  "Dettaglio divide ogni frame del grafico nelle sue parti: il lavoro del gioco, la preparazione dei frame per la GPU, "
                                  "le attese in base a cosa si aspettava e il limite di fps. Premi F10 per scorrere le modalità.",
    [UI_MENU_PERF_OFF] = "No", [UI_MENU_PERF_FPS] = "FPS", [UI_MENU_PERF_FULL] = "Completo", [UI_MENU_PERF_BREAKDOWN] = "Dettaglio",
    [UI_MENU_PERF_COUNTER] = "Contatore",
    // printf format of the overlay line in FPS mode: the frame rate
    [UI_PERF_LINE_FPS] = "%.0f fps",
    [UI_PERF_LINE_FPS_FG] = "%.0f fps (%.0f) FG",
    // the small label beside the number in Counter mode
    [UI_PERF_FPS_LABEL] = "FPS",
    [UI_MENU_RESOLUTION_GROUP] = "Risoluzione",
    [UI_MENU_DISPLAY_OUTPUT] = "Uscita video",
    [UI_MENU_RENDER_OPTIONS] = "Opzioni di rendering",
    [UI_MENU_OUTPUT_RES] = "Risoluzione di rendering",
    [UI_MENU_ULTRAWIDE] = "Ultrawide",
    [UI_MENU_ENABLE_ULTRAWIDE] = "Attiva ultrawide",
    [UI_MENU_ULTRAWIDE_DESC] = "Allarga la visuale del gioco per schermi 21:9 e 32:9.",
    [UI_MENU_WIDE_RES] = "Risoluzione di rendering",
    [UI_MENU_WIDE_RES_DESC] = "Imposta la risoluzione dell'immagine di gioco prima che venga adattata allo schermo. "
                             "Risoluzioni più alte possono apparire più nitide e usano più GPU e memoria video.\n\n"
                             "Attiva Ultrawide per le opzioni 21:9 e 32:9.",
    [UI_MENU_HUD_POSITION] = "Posizione HUD",
    [UI_MENU_HUD_POSITION_DESC] = "Mette gli elementi d'angolo vicino ai bordi dello schermo, o li tiene in un'area 16:9 "
                                 "centrata. Menu e mirini restano al centro.",
    [UI_MENU_HUD_EDGES] = "Bordi dello schermo", [UI_MENU_HUD_CENTERED] = "Centrato (16:9)",
    [UI_MENU_WIDE_DISABLED] = "Attiva prima Ultrawide",
    [UI_MENU_OUTPUT_RES_DESC] = "La dimensione a cui il gioco disegna immagine e interfaccia. Sopra 1920 x 1080 servono "
                                "più memoria video e tempo GPU. Un formato più largo (21:9) allarga la visuale e sposta "
                                "l'HUD negli angoli dello schermo; uno più alto (16:10, Steam Deck) lo sposta ai bordi "
                                "superiore e inferiore.",
    [UI_MENU_RENDER_SCALE] = "Scala rendering 3D",
    [UI_MENU_RENDER_SCALE_DESC] = "Dimensione della scena 3D rispetto alla risoluzione del gioco; l'FSR del gioco la riporta "
                                  "a quella dimensione. Sopra il 100 % attenua le scalettature (supersampling) con un forte costo GPU.",
    [UI_MENU_RENDER_SCALE_GAME] = "Del gioco (83 %)",
    [UI_MENU_SCENE_RES] = "Risoluzione scena 3D",
    [UI_MENU_SCENE_RES_DESC] = "Auto lascia che il gioco ridimensioni la scena 3D in base al carico, di solito a due terzi della risoluzione di rendering "
                               "per lato, per poi ingrandirla. Piena disegna la scena 3D all'intera risoluzione di rendering: "
                               "immagine più nitida ma più pesante per la GPU, e upscaler e DLSS non vengono usati. Si applica al prossimo avvio.",
    [UI_MENU_SCENE_RES_AUTO] = "Auto (gioco)", [UI_MENU_SCENE_RES_FULL] = "Piena",
    [UI_MENU_UPSCALER] = "Metodo di upscaling",
    [UI_MENU_UPSCALER_DESC] = "Cosa ingrandisce la scena 3D del gioco. Del gioco mantiene l'upscaler originale. NVIDIA DLSS (build Windows o Linux, GPU RTX, "
                              "il suo modello accanto al gioco: nvngx_dlss.dll, o libnvidia-ngx-dlss.so.<version> su Linux), AMD FSR 3.1, AMD FSR 4 e Intel XeSS (libxess.dll accanto a dkb.exe) lo sostituiscono; DLSS si applica al prossimo avvio. "
                              "L'adattamento dell'immagine finita alla finestra dipende invece dal Filtro di ridimensionamento.",
    [UI_MENU_UPSCALER_GAME] = "Del gioco", [UI_MENU_UPSCALER_DLSS] = "NVIDIA DLSS",
    [UI_MENU_UPSCALER_FSR3] = "AMD FSR 3.1", [UI_MENU_UPSCALER_FSR4] = "AMD FSR 4", [UI_MENU_UPSCALER_XESS] = "Intel XeSS",
    [UI_MENU_DLSS_NOT_IN_BUILD] = "DLSS richiede la build Windows o Linux",
    [UI_MENU_PRESET] = "Preset prestazioni",
    [UI_MENU_PRESET_DESC] = "Imposta risoluzione, upscaler, compressione delle texture e frame generation "
                            "per una categoria di PC. Consigliato sceglie il livello in base a memoria GPU, RAM e numero di processori. "
                            "Le opzioni impostate a mano hanno la precedenza sul preset. Si applica al prossimo avvio.",
    [UI_MENU_PRESET_CUSTOM] = "Personalizzato", [UI_MENU_PRESET_RECOMMENDED] = "Consigliato", [UI_MENU_PRESET_MINIMUM] = "1 Minimo",
    [UI_MENU_PRESET_LOW] = "2 Basso", [UI_MENU_PRESET_MEDIUM] = "3 Medio", [UI_MENU_PRESET_HIGH] = "4 Alto",
    [UI_MENU_PRESET_ULTRA] = "5 Ultra",
    [UI_MENU_PRESET_DECK_ACTIVE] = "Profilo portatile attivo",
    [UI_MENU_PRESET_DECK_DESC] = "Il profilo portatile (device_profile) ha i propri valori predefiniti. Puoi modificare le singole impostazioni. "
                                 "Per usare i preset prestazioni, imposta device_profile su desktop e riavvia.",
    [UI_MENU_DLSS_MODE] = "Qualità upscaler",
    [UI_MENU_DLSS_MODE_DESC] = "Quanto la scena 3D viene ingrandita da DLSS, FSR 3.1 o FSR 4: DLAA la disegna alla risoluzione di uscita, "
                               "Ultra Performance a un terzo. Usata quando la risoluzione della scena 3D è Auto. Si applica al prossimo avvio.",
    [UI_MENU_DLSS_MODE_DLAA] = "DLAA (nativa)", [UI_MENU_DLSS_MODE_QUALITY] = "Qualità",
    [UI_MENU_DLSS_MODE_BALANCED] = "Bilanciata", [UI_MENU_DLSS_MODE_PERFORMANCE] = "Prestazioni",
    [UI_MENU_DLSS_MODE_ULTRA_PERF] = "Ultra Performance",
    [UI_MENU_DLSS_PRESET] = "Modello DLSS",
    [UI_MENU_DLSS_PRESET_DESC] = "Quale modello DLSS esegue l'upscaling. Automatico usa il modello transformer K, e L in Ultra Performance. J e K sono i modelli transformer di DLSS 4, L e M quelli di DLSS 4.5; M è più nitido ma costa circa il triplo del tempo GPU di K. Si applica al prossimo upscaling.",
    [UI_MENU_DLSS_PRE_TONEMAP] = "DLSS prima del tonemap",
    [UI_MENU_DLSS_PRE_TONEMAP_DESC] = "Ingrandisce l'illuminazione 3D grezza prima di bloom, bagliori e color grading, poi applica questi effetti in modo pulito a piena risoluzione. "
                                      "Riduce riflessi tremolanti, scintillii e aloni scuri sia in SDR sia in HDR, usando un po' più di GPU e VRAM.",
    [UI_MENU_DLSS_PRE_TONEMAP_DOF] = "Sfocatura sfondo (DoF)",
    [UI_MENU_DLSS_PRE_TONEMAP_DOF_DESC] = "Con DLSS prima del tonemap attivo, stabilisce quando viene applicata la normale sfocatura dello sfondo. "
                                          "Prima di DLSS mantiene l'ordine del gioco, con bordi in primo piano più morbidi; Dopo DLSS rende prima nitido il mondo 3D e sfoca lo sfondo a piena risoluzione.",
    [UI_MENU_DLSS_PRE_TONEMAP_DOF_PRE] = "Prima di DLSS",
    [UI_MENU_DLSS_PRE_TONEMAP_DOF_POST] = "Dopo DLSS",
    [UI_MENU_FILTER] = "Filtro di ridimensionamento",
    [UI_MENU_FILTER_DESC] = "Come l'immagine finita viene adattata alla finestra, con qualsiasi Metodo di upscaling. AMD FSR 1, predefinito, "
                            "ingrandisce con l'upscaler di AMD che si adatta ai bordi quando la finestra è più grande dell'immagine, come prima. "
                            "Lineare è il più semplice e morbido; Catmull-Rom e Lanczos mantengono i bordi più netti, Lanczos più di tutti. "
                            "Questi tre applicano anche la Nitidezza a qualsiasi dimensione della finestra e ridimensionano l'HDR originale del gioco. "
                            "Una finestra più piccola dell'immagine viene filtrata sui pixel coperti da ciascun pixel della finestra.",
    [UI_MENU_FILTER_LINEAR] = "Lineare", [UI_MENU_FILTER_CATMULL_ROM] = "Catmull-Rom", [UI_MENU_FILTER_LANCZOS] = "Lanczos",
    [UI_MENU_FILTER_FSR1] = "AMD FSR 1",
    [UI_MENU_FILTER_SHARPNESS_ONLY] = "finestra = uscita: conta solo per la Nitidezza",
    [UI_MENU_ASPECT] = "Adattamento allo schermo",
    [UI_MENU_ASPECT_DESC] = "Predefinito mantiene le proporzioni del gioco e aggiunge bande nere se necessario.\n"
                            "Allunga per riempire usa tutta la finestra o lo schermo. L'immagine si deforma solo se le proporzioni sono diverse.",
    [UI_MENU_ASPECT_FIT] = "Predefinito", [UI_MENU_ASPECT_STRETCH] = "Allunga per riempire",
    [UI_MENU_FOV] = "Campo visivo",
    [UI_MENU_FOV_DESC] = "Regola la visuale della camera in percentuale dell'angolo originale. 100% usa la visuale predefinita del gioco.",
    [UI_MENU_SHARPNESS] = "Nitidezza",
    [UI_MENU_SHARPNESS_DESC] = "Aumenta la nitidezza dell'immagine finita mentre viene adattata alla finestra: con AMD FSR 1 quando ingrandisce, e "
                               "con Lineare, Catmull-Rom o Lanczos a qualsiasi dimensione, compresa quella di uscita. 0 la disattiva. "
                               "Valori troppo alti creano aloni attorno ai bordi.",
    [UI_MENU_SHARPNESS_NO_EFFECT] = "nessun effetto con questo filtro: scegline un altro",
    [UI_MENU_NO_UPSCALING] = "Richiede un'immagine di gioco più piccola",
    [UI_MENU_SMAA] = "Anti-aliasing",
    [UI_MENU_SMAA_DESC] = "Attenua le scalettature nell'immagine di gioco e nell'HUD. Le impostazioni più alte usano più GPU; FXAA è la più leggera e morbida.",
    [UI_MENU_SMAA_LOW] = "Basso", [UI_MENU_SMAA_MEDIUM] = "Medio", [UI_MENU_SMAA_HIGH] = "Alto", [UI_MENU_SMAA_FXAA] = "FXAA (più veloce)",
    [UI_MENU_AO] = "Occlusione ambientale",
    [UI_MENU_AO_DESC] = "Ombre di contatto morbide negli angoli, sotto gli oggetti e nelle scanalature, calcolate dalla profondità della scena. Medio lavora a metà risoluzione; Alto richiede più GPU.",
    [UI_MENU_DRAW_DISTANCE] = "Distanza decorazioni",
    [UI_MENU_DRAW_DISTANCE_DESC] = "Fino a che distanza vengono disegnati erba, erbacce, fiori e sassolini. Un valore basso pesa meno su CPU e GPU (a metà distanza, circa il 40 per cento di draw call in meno), ma le decorazioni compaiono più vicino; un valore alto le mostra più lontano.\n\nSi applica dopo il riavvio.",
    [UI_MENU_SHADOW_HIGH] = "Ombre ad alta risoluzione",
    [UI_MENU_SHADOW_HIGH_DESC] = "Disegna le ombre del sole in una shadow map larga e alta il doppio (quattro volte il dettaglio): bordi più netti e meno sfarfallio, con un po' di GPU in più e circa 50 MB di memoria video.\n\nSi applica dopo il riavvio.",
    [UI_MENU_SHADOW_FAR] = "Ombre lontane",
    [UI_MENU_SHADOW_FAR_DESC] = "Raddoppia la distanza coperta dalla shadow map del sole, da 350 a 700 metri. La stessa mappa copre così il doppio della distanza, quindi le ombre oltre i 40 metri diventano più morbide: abbinala alle ombre ad alta risoluzione.\n\nSi applica dopo il riavvio.",
    [UI_MENU_HUD_MINIMAL] = "HUD minimale",
    [UI_MENU_HUD_MINIMAL_DESC] = "Nasconde i contatori (oro, chip, oggetti, palloncini di ritorno e bottiglie di vita) e mantiene cuori, obiettivo e suggerimenti dei tasti, per avere meno elementi sullo schermo e meno rischio di burn-in su schermi OLED e al plasma.\n\nSi applica dopo il riavvio.",
    [UI_MENU_HUD_COUNTERS] = "Contatori HUD",
    [UI_MENU_HUD_COUNTERS_DESC] = "Dinamico fa sparire i contatori (oro, chip, oggetti, palloncini di ritorno, bottiglie di vita e adrenalina, barili cannone) e li mostra per 4 secondi quando il numero cambia. Nascosto li tiene spenti.\n\nSi applica subito.",
    [UI_MENU_HUD_OBJECTIVE] = "Obiettivo HUD",
    [UI_MENU_HUD_OBJECTIVE_DESC] = "Dinamico fa sparire la riga dell'obiettivo e la mostra per 8 secondi quando il testo cambia. Nascosto la tiene spenta.\n\nSi applica subito.",
    [UI_MENU_HUD_HEARTS] = "Cuori HUD",
    [UI_MENU_HUD_HEARTS_DESC] = "Dinamico fa sparire i cuori e li mostra per 4 secondi dopo un danno, e finché la salute è bassa. Nascosto li tiene spenti.\n\nSi applica subito.",
    [UI_MENU_HUD_SHOWN] = "Visibile",
    [UI_MENU_HUD_DYNAMIC] = "Dinamico",
    [UI_MENU_HUD_HIDDEN] = "Nascosto",
    [UI_MENU_CRT] = "Filtro CRT",
    [UI_MENU_CRT_DESC] = "Dà all'immagine finita, HUD del gioco compreso, l'aspetto di uno schermo CRT. Questo menu e l'overlay restano puliti. "
                         "Ha effetto subito.\n\n"
                         "No: nessun passaggio e nessuna memoria in più. Lottes aperture grille: il crt-lottes di Timothy Lottes, una griglia di apertura piatta "
                         "(aspetto da PVM, non un modello calibrato). Lottes TV domestica: lo stesso shader, curvo, con shadow mask e bloom "
                         "del fascio. Hyllian Fast: il crt-hyllian-fast di Hyllian, scanline e maschera magenta e verde. zfast CRT: lo zfast di "
                         "Greg Hogan, scanline più morbide e maschera di apertura monocromatica.\n\n"
                         "Sono filtri SDR: con l'HDR del gioco vengono ignorati, e la scelta resta salvata.",
    [UI_MENU_CRT_LOTTES_GRILLE] = "Lottes aperture grille", [UI_MENU_CRT_LOTTES_TV] = "Lottes TV domestica",
    [UI_MENU_CRT_HYLLIAN] = "Hyllian Fast", [UI_MENU_CRT_ZFAST] = "zfast CRT",
    [UI_MENU_CRT_NATIVE_HDR] = "ignorato con l'HDR del gioco",
    [UI_MENU_CRT_LINES] = "Linee CRT",
    [UI_MENU_CRT_LINES_DESC] = "Le linee dello schermo CRT virtuale su cui viene disegnata l'immagine, non la risoluzione di rendering. Al massimo metà "
                               "dell'altezza della finestra; la larghezza segue il formato dell'immagine. Un'altezza della finestra che non è un multiplo "
                               "intero delle linee può produrre effetto moiré.",
    [UI_MENU_CRT_LINES_240] = "240", [UI_MENU_CRT_LINES_480] = "480", [UI_MENU_CRT_LINES_720] = "720",
    [UI_MENU_COLOR] = "Colore",
    [UI_MENU_COLOR_PRESET] = "Profilo colore",
    [UI_MENU_COLOR_PRESET_DESC] = "Originale del gioco usa i colori originali.\nVivido (OLED) aumenta contrasto e colore.\n"
                                  "Chiarezza rende l'immagine un po' più luminosa e vivace.\n\n"
                                  "Modificando un cursore il profilo passa a Personalizzato.",
    [UI_MENU_COLOR_DEFAULT] = "Originale del gioco", [UI_MENU_COLOR_VIVID] = "Vivido (OLED)", [UI_MENU_COLOR_CLARITY] = "Chiarezza",
    [UI_MENU_COLOR_CUSTOM] = "Personalizzato",
    [UI_MENU_COLOR_BRIGHTNESS] = "Luminosità", [UI_MENU_COLOR_BRIGHTNESS_DESC] = "Rende l'immagine più chiara o più scura. Il valore predefinito è 0%.",
    [UI_MENU_COLOR_CONTRAST] = "Contrasto",
    [UI_MENU_COLOR_CONTRAST_DESC] = "Valori più alti rendono le zone scure più scure e quelle chiare più chiare. Il valore predefinito è 100%.",
    [UI_MENU_COLOR_SATURATION] = "Saturazione",
    [UI_MENU_COLOR_SATURATION_DESC] = "Valori più alti rendono i colori più vividi. Il valore predefinito è 100%.",
    [UI_MENU_COLOR_GAMMA] = "Gamma",
    [UI_MENU_COLOR_GAMMA_DESC] = "Sotto 1,00 schiarisce ombre e mezzi toni. Sopra 1,00 li scurisce.",
    [UI_MENU_HDR_GROUP] = "HDR (sperimentale)",
    [UI_MENU_HDR] = "Uscita HDR",
    [UI_MENU_HDR_DESC] = "Rende più brillanti le alte luci dell'immagine SDR del gioco su uno schermo HDR.\n\n"
                         "Attiva prima l'HDR nelle impostazioni schermo del sistema.",
    [UI_MENU_HDR_NATIVE] = "HDR del gioco",
    [UI_MENU_HDR_NATIVE_DESC] = "Usa l'HDR originale del gioco con l'aggiornamento 3.2.0. Le alte luci seguono la Luminosità di picco fino a 1400 nit. "
                                "Questa modalità disattiva FSR 1, SMAA e le regolazioni del colore.",
    [UI_MENU_HDR_PEAK] = "Luminosità di picco",
    [UI_MENU_HDR_PEAK_DESC] = "Imposta le alte luci più intense in base alla luminosità di picco del tuo schermo, in nit.",
    [UI_MENU_HDR_GAME] = "Luminosità del gioco",
    [UI_MENU_HDR_GAME_DESC] = "Imposta la luminosità dei bianchi normali nel gioco e nell'HUD. Alzala se l'immagine sembra troppo scura.",
    [UI_MENU_HDR_UI] = "Luminosità del menu",
    [UI_MENU_HDR_UI_DESC] = "Imposta la luminosità dei bianchi in questo menu. L'HUD del gioco segue la Luminosità del gioco.",

    [UI_MENU_FRAME_RATE_GROUP] = "Frame rate",
    [UI_MENU_FPS_LIMIT] = "Limite di fps",
    [UI_MENU_DKB_FPS_LIMIT_DESC] = "Limita il frame rate del gioco. Frequenza del monitor usa l'attuale frequenza di aggiornamento dello schermo.",
    [UI_MENU_FPS_LIMIT_DESC] = "Il massimo di frame al secondo disegnati dal gioco. Oltre 60 è sperimentale e richiede Velocità di gioco "
                               "legata all'orologio. Illimitato è sperimentale.",
    [UI_MENU_FPS_30] = "30 FPS", [UI_MENU_FPS_40] = "40 FPS", [UI_MENU_FPS_45] = "45 FPS",
    [UI_MENU_FPS_60] = "60 FPS", [UI_MENU_FPS_90] = "90 FPS", [UI_MENU_FPS_120] = "120 FPS", [UI_MENU_FPS_144] = "144 FPS",
    // the monitor's refresh rate; printf format with the rate in Hz when it is known
    [UI_MENU_FPS_DISPLAY] = "Frequenza del monitor", [UI_MENU_FPS_DISPLAY_HZ] = "Frequenza del monitor (%.0f Hz)",
    // the monitor's rate divided evenly (frame_rate.c match_hz); printf format with that frame rate when it is known
    [UI_MENU_FPS_MATCH] = "Adatta al monitor", [UI_MENU_FPS_MATCH_HZ] = "Adatta al monitor (%.0f FPS)",
    [UI_MENU_FPS_UNLIMITED] = "Illimitato",
    [UI_MENU_FPS_NEEDS_REALTIME] = "Attiva \"Consenti frame rate più alti\" e riavvia",
    [UI_MENU_REALTIME] = "Velocità di gioco legata all'orologio",
    [UI_MENU_REALTIME_DESC] = "Fa avanzare il gioco in base al tempo reale, così un frame lento non lo rallenta.",
    [UI_MENU_DKB_REALTIME] = "Consenti frame rate più alti",
    [UI_MENU_DKB_REALTIME_DESC] = "Sblocca l'opzione Limite di fps, compresi i valori sopra 60 FPS. "
                                "La temporizzazione del gioco si adatta al variare degli FPS. Modalità sperimentale.",
    [UI_MENU_ANTILAG] = "AMD Anti-Lag 2 (sperimentale)",
    [UI_MENU_ANTILAG_DESC] = "GPU AMD: ogni frame inizia il più tardi possibile, per ridurre il ritardo dei comandi. Visibile solo se il "
                             "driver lo supporta.",
    [UI_MENU_REFLEX] = "NVIDIA Reflex",
    [UI_MENU_REFLEX_DESC] = "GPU NVIDIA: ogni frame inizia il più tardi possibile, per ridurre il ritardo dei comandi. Non usato con la frame "
                            "generation. Visibile solo se il driver lo supporta.",
    [UI_MENU_REFLEX2] = "NVIDIA Reflex 2 (Frame Warp)",
    [UI_MENU_REFLEX2_DESC] = "GPU NVIDIA (nvngx_latewarp.dll): deforma ogni frame appena prima della visualizzazione con l'ultima rotazione del mouse. Esclude Reflex 1; non usato con la frame generation.",
    [UI_MENU_REFLEX_ON] = "Sì", [UI_MENU_REFLEX_BOOST] = "Sì + Boost",
    [UI_MENU_CLOTH_REALTIME] = "Tessuti in tempo reale",
    [UI_MENU_CLOTH_REALTIME_DESC] = "Anche tessuti e capelli avanzano in base al tempo reale.",
    [UI_MENU_HIGHFPS_FIX] = "Correzioni per frame rate alti",
    [UI_MENU_HIGHFPS_FIX_DESC] = "Corregge la fisica che si comporta male sopra i 30 frame al secondo e gli oggetti che restano trasparenti o invisibili sopra i 60.",
    [UI_MENU_GAME_LANG] = "Lingua del gioco", [UI_MENU_GAME_LANG_DESC] = "Lingua dei testi e delle voci del gioco.",
    [UI_MENU_GAME_LANG_AUTO] = "Automatica",
    [UI_MENU_OPERATION_MODE] = "Modalità console",
    [UI_MENU_OPERATION_MODE_DESC] = "Scegli quale modalità della Switch usa il gioco. Fissa è il profilo per la TV. Portatile usa il profilo portatile.",
    [UI_MENU_MODE_DOCKED] = "Fissa", [UI_MENU_MODE_HANDHELD] = "Portatile",
    [UI_MENU_ASSUME_FOCUS] = "Continua in background",
    [UI_MENU_ASSUME_FOCUS_DESC] = "Il gioco continua mentre usi un'altra finestra. Disattiva per metterlo in pausa quando cambi finestra.\n\n"
                                  "Una pausa durante un caricamento può impedirne il completamento.",

    [UI_MENU_AMIIBO_FOLDER] = "Cartella amiibo",
    [UI_MENU_AMIIBO_FOLDER_DESC] = "Quale sottocartella della cartella amiibo viene mostrata nell'elenco sotto.",
    [UI_MENU_AMIIBO_TOP] = "Cartella principale",
    [UI_MENU_AMIIBO] = "Amiibo sul lettore",
    [UI_MENU_AMIIBO_DESC] = "L'amiibo che il gioco trova quando ti chiede di scansionarne uno. Selezionalo, poi usa l'opzione amiibo del "
                            "gioco o parla con un personaggio che ne chiede uno; viene scansionato ogni volta che il gioco lo cerca.\n\n"
                            "Nessuno: al gioco risulta che non c'è un lettore NFC.",
    [UI_MENU_AMIIBO_NONE] = "Nessuno",
    [UI_MENU_AMIIBO_EMPTY] = "Ancora nessun file amiibo. Apri qui sotto la cartella amiibo e mettici i tuoi dump di tag "
                             "(.bin o .nfc di Flipper), anche in sottocartelle. Compaiono qui in pochi secondi.",
    [UI_MENU_AMIIBO_OPEN] = "File amiibo",
    [UI_MENU_AMIIBO_OPEN_DO] = "Apri cartella",
    [UI_MENU_AMIIBO_OPEN_DESC] = "Apre la cartella da cui vengono letti i file amiibo, per aggiungerli o rimuoverli. "
                                 "Anche la schermata iniziale del setup può copiarci file o un'intera cartella.\n\n"
                                 "amiibo_dir in dkb.ini indica un'altra cartella.",

    [UI_MENU_VOLUME] = "Volume", [UI_MENU_VOLUME_DESC] = "Regola il volume generale del gioco. Imposta 0% per silenziarlo.", [UI_MENU_MUSIC_VOLUME] = "Volume musica", [UI_MENU_MUSIC_VOLUME_DESC] = "Solo la musica, in base al volume qui sopra. A 0 la musica è spenta mentre effetti e voci restano.",
    [UI_MENU_AUDIO_CHANNELS] = "Uscita audio",
    [UI_MENU_AUDIO_CHANNELS_DESC] = "Scegli Stereo o surround 5.1. Automatico usa il 5.1 quando il dispositivo audio predefinito supporta almeno sei canali.",
    [UI_MENU_CHANNELS_AUTO] = "Automatico", [UI_MENU_CHANNELS_STEREO] = "Stereo", [UI_MENU_CHANNELS_51] = "Surround 5.1",

    [UI_MENU_CONTROLLER] = "Controller", [UI_MENU_MOUSE_KEYBOARD] = "Mouse e tastiera",
    [UI_MENU_MOTION] = "Controlli di movimento", [UI_MENU_MOTION_DESC] = "Mira con il giroscopio del controller.",
    [UI_MENU_GYRO_CALIBRATION] = "Compensazione deriva giroscopio",
    [UI_MENU_GYRO_CALIBRATION_DESC] = "Sottrae la deriva a riposo del controller, misurata con la voce di calibrazione "
                                      "qui sotto. I valori misurati restano salvati anche se disattivata.",
    [UI_MENU_GYRO_CALIBRATE] = "Calibra giroscopio",
    [UI_MENU_GYRO_CALIBRATE_DESC] = "Misura la deriva a riposo del giroscopio e la rimuove. Appoggia il controller o "
                                    "tienilo fermo per due secondi.",
    [UI_MENU_GYRO_CALIBRATE_WAIT] = "Calibrazione...",
    [UI_MENU_GYRO_CALIBRATED] = "%s, calibrato",
    [UI_MENU_GYRO_CALIBRATE_FAILED] = "Calibrazione non riuscita",
    [UI_MENU_GYRO_CALIBRATE_MOVED] = "Controller mosso: tienilo fermo e riprova",
    [UI_MENU_GYRO_AUTO_BIAS] = "Apprendimento deriva a riposo",
    [UI_MENU_GYRO_AUTO_BIAS_DESC] = "Impara la deriva residua del giroscopio ogni volta che il controller è fermo su un "
                                    "tavolo e la sottrae. Utile se la mira scivola lentamente anche dopo la "
                                    "calibrazione. Non impara da un controller tenuto in mano. Sperimentale.",
    [UI_MENU_RUMBLE_STRENGTH] = "Intensità vibrazione",
    [UI_MENU_RUMBLE_STRENGTH_DESC] = "Quanto forte vibra il controller.",
    [UI_MENU_RUMBLE_CURVE] = "Curva di vibrazione",
    [UI_MENU_RUMBLE_CURVE_DESC] = "Valori più bassi rendono più percepibili le vibrazioni leggere.",
    [UI_MENU_RUMBLE_TRIGGERS] = "Vibrazione grilletti (Xbox)",
    [UI_MENU_RUMBLE_TRIGGERS_DESC] = "Attiva la vibrazione nei grilletti sui controller Xbox supportati.",
    [UI_MENU_RENHDRUM] = "Aptica dettagliata (RenHDrum)",
    [UI_MENU_RENHDRUM_DESC] = "Riproduce la vibrazione HD del gioco tramite RenHDrum su controller DualSense, Switch Pro e Xbox. Automatico usa la libreria di RenHDrum quando si trova accanto al gioco (la scarica il setup); No non la carica mai, ad esempio se un pad Switch Pro di terze parti si comporta male. Si applica al prossimo avvio.",
    [UI_MENU_RENHDRUM_SPEAKER] = "Volume altoparlante DualSense",
    [UI_MENU_RENHDRUM_SPEAKER_DESC] = "Volume dell'altoparlante del DualSense usato dall'aptica dettagliata di RenHDrum. Imposta 0% per silenziarlo mantenendo vibrazione aptica e grilletti adattivi.",
    [UI_MENU_SWITCH2] = "Controller Switch 2 (Bluetooth)",
    [UI_MENU_SWITCH2_DESC] = "Joy-Con 2 e Pro Controller 2 via Bluetooth, con rumble HD. Per associarne uno, tieni premuto il tasto Sync con il gioco aperto; poi basta un tasto qualsiasi per ricollegarlo. Via USB funzionano senza questa opzione. Si applica al prossimo avvio.",
    [UI_MENU_PAD_LIBUSB] = "Controller Switch 2 (USB / libusb)",
    [UI_MENU_PAD_LIBUSB_DESC] = "Gestisce il backend libusb di SDL, che attiva i controller Switch 2 e gli adattatori Nintendo GameCube via USB senza Steam. Automatico lo abilita su Windows solo se ce n'è già uno collegato all'avvio, evitando blocchi con alcuni controller XInput; Sì lo tiene attivo per il collegamento a caldo; No non carica mai libusb. Si applica al prossimo avvio.",
    [UI_MENU_PAD_LAYOUT] = "Disposizione tasti",
    [UI_MENU_PAD_LAYOUT_DESC] = "Scegli la disposizione fisica dei tasti frontali. Automatico usa quella Switch quando il tasto "
                                "a destra è etichettato A, altrimenti scambia A/B e X/Y.\n\n"
                                "Disposizione Switch mette A a destra e X in alto. Scambia A/B e X/Y mette A in basso "
                                "e X a sinistra, mantenendo le solite lettere nei suggerimenti.\n\n"
                                "Switch + lettere scambiate mantiene le posizioni Switch e scambia A/B e X/Y "
                                "nei suggerimenti dopo il riavvio. I simboli PlayStation seguono la disposizione all'avvio.",
    [UI_MENU_PAD_LAYOUT_AUTO] = "Automatica", [UI_MENU_PAD_LAYOUT_NINTENDO] = "Disposizione Switch",
    [UI_MENU_PAD_LAYOUT_XBOX] = "Scambia A/B e X/Y", [UI_MENU_PAD_LAYOUT_XBOX_PROMPTS] = "Switch + lettere scambiate",
    [UI_MENU_PAD_LAYOUT_IN_USE] = "in uso: %s",
    [UI_MENU_PAD_LAYOUT_PROMPTS_MISSING] = "file delle icone mancanti: riesegui il setup",
    [UI_MENU_PAD_LAYOUT_PROMPTS_RESTART] = "Le icone cambiano dopo il riavvio",
    [UI_MENU_DKB_PAD_LAYOUT_RESTART_DETAIL] = "Riavvia il gioco per aggiornare le icone dei tasti a schermo secondo la disposizione scelta.",
    [UI_MENU_PAD_PROMPTS] = "Stile icone dei tasti",
    [UI_MENU_DKB_PAD_LAYOUT_DESC] = "Disposizione Switch mette A a destra e X in alto. "
                                    "Scambia A/B e X/Y mette A in basso e X a sinistra. I comandi cambiano "
                                    "subito. Le icone a schermo si aggiornano dopo il riavvio.",
    [UI_MENU_PAD_PROMPTS_DESC] = "Scegli le icone dei tasti a schermo. Nintendo e Xbox usano le rispettive lettere. "
                                "PlayStation usa i simboli. Automatico rileva i controller PlayStation all'avvio. "
                                "Ogni stile ha effetto dopo il riavvio.",
    [UI_MENU_PAD_PROMPTS_NINTENDO] = "Nintendo", [UI_MENU_PAD_PROMPTS_XBOX] = "Xbox",
    [UI_MENU_PAD_PROMPTS_PLAYSTATION] = "PlayStation",
    [UI_MENU_PAD_PROMPTS_KEYBOARD] = "Tastiera",
    [UI_MENU_PAD_PROMPTS_KEYBOARD_SETUP] = "Per le icone tastiera riesegui il setup (o tools/dkb_ps_prompts.py --keyboard)",
    [UI_MENU_STICK_DEADZONE] = "Zona morta levette",
    [UI_MENU_STICK_DEADZONE_DESC] = "Quanto una levetta deve muoversi prima di essere rilevata. Aumentala se il personaggio o la camera si muovono da soli.",
    [UI_MENU_TRIGGER_THRESHOLD] = "Soglia grilletti",
    [UI_MENU_TRIGGER_THRESHOLD_DESC] = "Quanto vanno premuti ZL e ZR per contare come premuti. Un valore basso reagisce prima.",
    [UI_MENU_PAD_BACKGROUND] = "Controller in background",
    [UI_MENU_PAD_BACKGROUND_DESC] = "Sì: il controller continua a funzionare mentre un'altra finestra è in primo piano.\n\n"
                                   "No: il gioco ignora il controller finché la sua finestra non torna in primo piano, come fa con la tastiera. "
                                   "I tasti tenuti premuti al ritorno valgono dopo essere stati rilasciati.",
    [UI_MENU_MOUSE_CAMERA] = "Camera diretta col mouse",
    [UI_MENU_MOUSE_CAMERA_DESC] = "Il movimento del mouse ruota direttamente la camera che segue il personaggio. Le altre modalità camera lo interpretano come input della levetta.",
    [UI_MENU_MOUSE_SENS] = "Sensibilità mouse",
    [UI_MENU_MOUSE_SENS_DESC] = "Quanto ruota la camera quando muovi il mouse.",

    [UI_BINDS_HELP_KEYS] = "Clicca un'assegnazione o premi Invio, poi premi un tasto o un pulsante del mouse. Canc o Backspace la cancella. "
                           "Un tasto già in uso passa alla nuova azione.",
    [UI_BINDS_HELP_PAD] = "Premi A su un'assegnazione, poi un tasto del controller. X la cancella. I tasti già in uso "
                          "si scambiano. La levetta sinistra muove e quella destra controlla la camera.",
    [UI_BINDS_COL_KEY1] = "Principale", [UI_BINDS_COL_KEY2] = "Secondario",
    [UI_BINDS_GROUP_BUTTONS] = "Tasti", [UI_BINDS_GROUP_MOVE] = "Movimento", [UI_BINDS_GROUP_CAMERA] = "Camera",
    [UI_BINDS_PRESS_KEY] = "Premi un tasto o un pulsante del mouse per %s",
    [UI_BINDS_PRESS_PAD] = "Premi un tasto del controller per %s",
    [UI_BINDS_CANCEL_HINT] = "Esc per annullare, o attendi %d s",
    [UI_BINDS_TAKEN] = "%s è stato tolto da %s", [UI_BINDS_SWAPPED] = "%s scambiato con %s",
    [UI_BINDS_SET] = "Assegnazioni per", [UI_BINDS_SET_PLAY] = "Gioco", [UI_BINDS_SET_MAP] = "Mappa",
    [UI_BINDS_SET_DESC] = "Gioco è il set normale. Mappa è un secondo set valido solo mentre la mappa 3D è aperta.",
    [UI_BINDS_HELP_MAP] = "Valgono solo con la mappa aperta. Una riga lasciata su \"Come nel gioco\" mantiene l'assegnazione di gioco; "
                          "Canc o Backspace ripristina la riga. Un tasto dato a una riga della mappa viene tolto alle altre righe della mappa.",
    [UI_BINDS_SAME] = "Come nel gioco",
    [UI_BINDS_RESET] = "Ripristina tutte le assegnazioni",
    [UI_BINDS_RESET_DESC] = "Torna a tasti e pulsanti predefiniti. La disposizione tasti qui sopra torna valida: i tasti del controller riassegnati restano dove li hai messi fino al ripristino.",
    [UI_BIND_A] = "A", [UI_BIND_B] = "B", [UI_BIND_X] = "X", [UI_BIND_Y] = "Y",
    [UI_BIND_LCLICK] = "Pressione levetta sinistra", [UI_BIND_RCLICK] = "Pressione levetta destra", [UI_BIND_L] = "L",
    [UI_BIND_R] = "R", [UI_BIND_ZL] = "ZL", [UI_BIND_ZR] = "ZR", [UI_BIND_PLUS] = "Più", [UI_BIND_MINUS] = "Meno",
    [UI_BIND_LEFT] = "Croce sinistra", [UI_BIND_UP] = "Croce su", [UI_BIND_RIGHT] = "Croce destra",
    [UI_BIND_DOWN] = "Croce giù",
    [UI_BIND_LSTICK_LEFT] = "Muovi a sinistra", [UI_BIND_LSTICK_UP] = "Muovi in avanti", [UI_BIND_LSTICK_RIGHT] = "Muovi a destra",
    [UI_BIND_LSTICK_DOWN] = "Muovi indietro",
    [UI_BIND_RSTICK_LEFT] = "Camera a sinistra", [UI_BIND_RSTICK_UP] = "Camera in su", [UI_BIND_RSTICK_RIGHT] = "Camera a destra",
    [UI_BIND_RSTICK_DOWN] = "Camera in giù",
    [UI_BIND_DESC_A] = "Interagisci, raccogli, parla.", [UI_BIND_DESC_B] = "Corri, annulla, torna indietro.",
    [UI_BIND_DESC_X] = "Salta.", [UI_BIND_DESC_Y] = "Attacca.", [UI_BIND_DESC_LCLICK] = "Accovacciati.",
    [UI_BIND_DESC_RCLICK] = "Visuale in prima persona.", [UI_BIND_DESC_L] = "Abilità.",
    [UI_BIND_DESC_R] = "Lancia un'arma.", [UI_BIND_DESC_ZL] = "Scudo, aggancia il bersaglio.", [UI_BIND_DESC_ZR] = "Arco.",
    [UI_BIND_DESC_PLUS] = "Menu, inventario.", [UI_BIND_DESC_MINUS] = "Mappa.",
    [UI_BIND_DESC_DPAD] = "Selezione rapida.",
    [UI_BIND_DESC_MOVE] = "Muove DK come la levetta sinistra. La levetta sinistra del controller funziona sempre.",
    [UI_BIND_DESC_CAMERA] = "Ruota la camera come la levetta destra. Anche il mouse e la levetta destra del controller "
                            "funzionano sempre.",
    [UI_DKB_BIND_A] = "Salta. Conferma le scelte nei menu.",
    [UI_DKB_BIND_B] = "Pugno verso il basso. Torna indietro nei menu.",
    [UI_DKB_BIND_X] = "Pugno verso l'alto.",
    [UI_DKB_BIND_Y] = "Pugno in avanti o colpo con il blocco che tieni in mano.",
    [UI_DKB_BIND_LCLICK] = "Usa l'azione assegnata alla pressione della levetta sinistra nei comandi di Bananza.",
    [UI_DKB_BIND_RCLICK] = "Usa l'azione assegnata alla pressione della levetta destra nei comandi di Bananza.",
    [UI_DKB_BIND_L] = "Tieni premuto per fischiare e vedere il percorso verso l'obiettivo.",
    [UI_DKB_BIND_R] = "Usa lo schiaffo a terra per raccogliere oggetti vicini e rivelare quelli nascosti.",
    [UI_DKB_BIND_ZL] = "Rotola in avanti o fai surf sul terreno mentre tieni un blocco.",
    [UI_DKB_BIND_ZR] = "Strappa un blocco di terreno o lancia quello che tieni in mano.",
    [UI_DKB_BIND_PLUS] = "Apri il menu di pausa.",
    [UI_DKB_BIND_MINUS] = "Apri la mappa.",
    [UI_DKB_BIND_LEFT] = "Passa alla forma Bananza sbloccata precedente.",
    [UI_DKB_BIND_UP] = "Apri il menu Abilità.",
    [UI_DKB_BIND_RIGHT] = "Passa alla forma Bananza sbloccata successiva.",
    [UI_DKB_BIND_DOWN] = "Apri la modalità foto, se disponibile.",
    [UI_DKB_BIND_MOVE] = "Muovi Donkey Kong in questa direzione.",
    [UI_DKB_BIND_CAMERA] = "Ruota la camera in questa direzione.",
    [UI_KEY_SPACE] = "Spazio", [UI_KEY_TAB] = "Tab", [UI_KEY_LSHIFT] = "Maiusc sinistro", [UI_KEY_LCTRL] = "Ctrl sinistro",
    [UI_KEY_UP] = "Freccia su", [UI_KEY_DOWN] = "Freccia giù", [UI_KEY_LEFT] = "Freccia sinistra",
    [UI_KEY_RIGHT] = "Freccia destra",
    [UI_KEY_MOUSE_L] = "Tasto sinistro mouse", [UI_KEY_MOUSE_R] = "Tasto destro mouse", [UI_KEY_MOUSE_M] = "Tasto centrale mouse",
    [UI_KEY_MOUSE_X1] = "Mouse 4", [UI_KEY_MOUSE_X2] = "Mouse 5",
    [UI_KEY_ENTER] = "Invio", [UI_KEY_BACKSPACE] = "Backspace", [UI_KEY_RSHIFT] = "Maiusc destro",
    [UI_KEY_RCTRL] = "Ctrl destro", [UI_KEY_LALT] = "Alt", [UI_KEY_CAPSLOCK] = "Bloc Maiusc", [UI_KEY_INSERT] = "Ins",
    [UI_KEY_DELETE] = "Canc", [UI_KEY_HOME] = "Home", [UI_KEY_END] = "Fine", [UI_KEY_PAGEUP] = "Pag su",
    [UI_KEY_PAGEDOWN] = "Pag giù", [UI_KEY_NUM_FMT] = "Num %s",
    [UI_KEY_WHEEL_UP] = "Rotella su", [UI_KEY_WHEEL_DOWN] = "Rotella giù",
    [UI_PAD_SOUTH] = "Tasto in basso", [UI_PAD_EAST] = "Tasto destro", [UI_PAD_WEST] = "Tasto sinistro",
    [UI_PAD_NORTH] = "Tasto in alto", [UI_PAD_LSTICK] = "Levetta sinistra", [UI_PAD_RSTICK] = "Levetta destra",
    [UI_PAD_L] = "Dorsale sinistro", [UI_PAD_R] = "Dorsale destro", [UI_PAD_START] = "Start", [UI_PAD_BACK] = "Back",
    [UI_PAD_DPAD_LEFT] = "Croce sinistra", [UI_PAD_DPAD_UP] = "Croce su", [UI_PAD_DPAD_RIGHT] = "Croce destra",
    [UI_PAD_DPAD_DOWN] = "Croce giù", [UI_PAD_ZL] = "Grilletto sinistro", [UI_PAD_ZR] = "Grilletto destro",
    [UI_PAD_LPADDLE1] = "Tasto posteriore sinistro", [UI_PAD_RPADDLE1] = "Tasto posteriore destro",
    [UI_PAD_LPADDLE2] = "Tasto posteriore sinistro 2", [UI_PAD_RPADDLE2] = "Tasto posteriore destro 2", [UI_PAD_TOUCHPAD] = "Touchpad",
    [UI_PAD_CROSS] = "Croce", [UI_PAD_CIRCLE] = "Cerchio", [UI_PAD_SQUARE] = "Quadrato", [UI_PAD_TRIANGLE] = "Triangolo",

    [UI_MENU_MENU_LANG] = "Lingua del menu", [UI_MENU_MENU_LANG_DESC] = "Lingua del menu impostazioni e dell'overlay prestazioni. Predefinita di sistema segue "
                             "la lingua del sistema, se disponibile, altrimenti usa l'inglese.",
    [UI_MENU_MENU_LANG_AUTO] = "Predefinita di sistema",
    [UI_MENU_THEME] = "Tema del menu", [UI_MENU_THEME_DK] = "Donkey Kong", [UI_MENU_THEME_CLASSIC] = "Classico",
    [UI_MENU_THEME_DESC] = "Scegli il tema Donkey Kong o quello classico verde e oro.",
    [UI_MENU_HINT] = "Suggerimento all'avvio", [UI_MENU_HINT_TEXT] = "F1 o Meno + Più: impostazioni ed Esci dal gioco",
    [UI_MENU_STALE_BUILD] = "Questo gioco è stato creato con %s; il setup è %s. Riesegui il setup per aggiornare il gioco.",
    [UI_MENU_HINT_DESC] = "Mostra per qualche secondo all'avvio del gioco come aprire le impostazioni.",

    [UI_MENU_ADV_WARNING] = "Queste impostazioni servono per test e risoluzione problemi. Modificale solo se sai perché.",
    [UI_MENU_GROUP_SCHED] = "Pianificazione", [UI_MENU_GROUP_SHADERS] = "Shader e pipeline",
    [UI_MENU_GROUP_TEXMEM] = "Texture e memoria", [UI_MENU_GROUP_FIXES] = "Correzioni di rendering",
    [UI_MENU_GROUP_VULKAN] = "Vulkan", [UI_MENU_GROUP_DIAG] = "Diagnostica",
    [UI_MENU_ASYNC_PREEMPT] = "Prelazione dei core virtuali",
    [UI_MENU_ASYNC_PREEMPT_DESC] = "Permette a un thread del gioco di interromperne un altro sullo stesso core virtuale.",
    [UI_MENU_PREEMPT_OFF] = "No", [UI_MENU_PREEMPT_ON] = "Sì", [UI_MENU_PREEMPT_INHERIT] = "Solo ereditarietà",
    [UI_MENU_REPLAY_ASYNC] = "Preparazione frame GPU su thread dedicato",
    [UI_MENU_REPLAY_ASYNC_DESC] = "Prepara i frame per la GPU su un thread separato invece che su quello del gioco. Aggiunge fino a un frame di latenza.",
    [UI_MENU_REPLAY_THREADS] = "Thread per i render pass grandi",
    [UI_MENU_REPLAY_THREADS_DESC] = "Registra le draw call dei render pass grandi su questo numero di thread insieme. Automatico usa 6 thread con 12 o più processori logici e 4 da 6 a 11 (su AMD solo schede dedicate, con il driver proprietario o RADV, dove è stato misurato); No le registra su un solo thread. Più veloce nelle aree affollate su CPU con molti core.",
    [UI_MENU_TIMER_1MS] = "Timer di Windows a 1 ms",
    [UI_MENU_TIMER_1MS_DESC] = "Porta la risoluzione del timer di sistema a 1 ms per un frame pacing più regolare.",
    [UI_MENU_PIPE_WAIT] = "Gestione draw in attesa",
    [UI_MENU_PIPE_WAIT_DESC] = "Predefinito usa la pianificazione attuale con un worker riservato alle draw in attesa; Vecchio (draw) usa quella precedente.",
    [UI_MENU_PIPE_WAIT_DEFAULT] = "Predefinito", [UI_MENU_PIPE_WAIT_DRAW] = "Vecchio (draw)",
    [UI_MENU_PIPE_SKIP] = "Draw saltate durante la creazione pipeline",
    [UI_MENU_PIPE_SKIP_DESC] = "Quali draw vengono scartate invece di aspettare la loro pipeline.",
    [UI_MENU_PIPE_SKIP_STRICT] = "Rigoroso", [UI_MENU_PIPE_SKIP_ANY] = "Qualsiasi",
    [UI_MENU_PIPE_SKIP_FULLSCREEN] = "Passaggi a schermo intero",
    [UI_MENU_LIB_PREBUILD] = "Precompilazione stage library",
    [UI_MENU_LIB_PREBUILD_DESC] = "Crea in anticipo, in background, le librerie degli shader stage.",
    [UI_MENU_LIB_PREBUILD_THREADS] = "Thread per le stage library",
    [UI_MENU_LIB_PREBUILD_THREADS_DESC] = "Thread usati per la precompilazione; Automatico ne sceglie il numero in base alla CPU.",
    [UI_MENU_PIPE_PREBUILD] = "Precompilazione pipeline",
    [UI_MENU_PIPE_PREBUILD_DESC] = "Crea in anticipo le pipeline già note.",
    [UI_MENU_PREWARM_XLATE] = "Prewarm del traduttore",
    [UI_MENU_PREWARM_XLATE_DESC] = "Thread che traducono all'avvio gli shader noti; Automatico usa metà dei thread della CPU, al massimo 16.",
    [UI_MENU_GPL] = "Graphics pipeline library",
    [UI_MENU_GPL_DESC] = "Usa l'estensione Vulkan pipeline library; disattivala se il driver ha problemi.",
    [UI_MENU_ASTC] = "Decodifica texture ASTC", [UI_MENU_ASTC_DESC] = "Dove vengono decodificate le texture compresse ASTC.",
    [UI_MENU_ASTC_AUTO] = "Automatico", [UI_MENU_ASTC_GPU] = "Shader GPU", [UI_MENU_ASTC_NATIVE] = "Nativa",
    [UI_MENU_ASTC_CPU] = "CPU",
    [UI_MENU_MEMORY] = "Modalità memoria GPU", [UI_MENU_MEMORY_DESC] = "Come la memoria di gioco viene condivisa con la GPU.",
    [UI_MENU_MEMORY_AUTO] = "Automatico", [UI_MENU_MEMORY_IMPORT] = "Import", [UI_MENU_MEMORY_MIRROR] = "Mirror",
    [UI_MENU_MEMORY_VERIFY] = "Verifica",
    [UI_MENU_TEX_ALIAS] = "Aliasing delle texture", [UI_MENU_TEX_ALIAS_DESC] = "Una nuova texture creata sulla memoria di una texture attiva parte con quel contenuto invece che vuota.",
    [UI_MENU_TEX_VRAM_PRESSURE] = "Limite memoria texture", [UI_MENU_TEX_VRAM_PRESSURE_DESC] = "Percentuale di memoria video oltre la quale vengono scartate le texture rilasciate dal gioco (vengono ricaricate da disco quando servono). 0 le conserva.",
    [UI_MENU_ASTC_BC] = "Comprimi ASTC in BC3", [UI_MENU_ASTC_BC_DESC] = "Con il decoder GPU: ricodifica in BC3 le texture ASTC decodificate, usando un quarto della memoria video. Per GPU con 4 GB o meno; le texture appaiono un po' più squadrettate.",
    [UI_MENU_LOD_GUARD] = "Protezione LOD", [UI_MENU_LOD_GUARD_DESC] = "Evita che per un frame gli oggetti lampeggino nel posto sbagliato o lo sfondo appaia piatto, aspettando che il gioco finisca di riscrivere i dati dei livelli di dettaglio prima che la GPU li legga.",
    [UI_MENU_FIX_C0] = "Correzione constant buffer",
    [UI_MENU_FIX_C0_DESC] = "Riempie il banco costanti c0 riservato al driver (dimensioni storage, dimensione dispatch, dimensione punti, base instance) invece di leggere zeri.",
    [UI_MENU_FIX_ZERO] = "Azzera la nuova memoria GPU",
    [UI_MENU_FIX_ZERO_DESC] = "I nuovi pool di memoria GPU partono riempiti di zeri, come la memoria della Switch.",
    [UI_MENU_LIST_RESTART] = "Primitive restart sulle liste",
    [UI_MENU_LIST_RESTART_DESC] = "Applica il primitive restart del gioco alle draw a triangle list, come fa la Switch. Senza, gli indici di restart vengono disegnati come vertici: lunghi triangoli allungati, per esempio sulla mappa. Richiede una GPU con primitiveTopologyListRestart.",
    [UI_MENU_BIND_SKIP] = "Salta bind ripetuti",
    [UI_MENU_BIND_SKIP_DESC] = "Ottimizzazione: salta i binding che non sono cambiati.",
    [UI_MENU_SHADER_MEMO] = "Memo shader", [UI_MENU_SHADER_MEMO_DESC] = "Ottimizzazione: ricorda le ricerche degli shader.",
    [UI_MENU_PIPE_MEMO] = "Memo pipeline", [UI_MENU_PIPE_MEMO_DESC] = "Ottimizzazione: riusa la pipeline della draw precedente se lo stato si ripete.",
    [UI_MENU_TEX_MEMO] = "Memo binding texture", [UI_MENU_TEX_MEMO_DESC] = "Ottimizzazione: ricorda i descrittori delle texture tra una draw e l'altra.",
    [UI_MENU_DESC_TEMPLATE] = "Template dei descrittori",
    [UI_MENU_DESC_TEMPLATE_DESC] = "Ottimizzazione: aggiorna i descrittori in blocco.",
    [UI_MENU_PUSH_SKIP] = "Salta push constant ripetute",
    [UI_MENU_PUSH_SKIP_DESC] = "Ottimizzazione: salta le push constant che non sono cambiate.",
    [UI_MENU_SPLIT_DRAWS] = "Invio anticipato alla GPU",
    [UI_MENU_SPLIT_DRAWS_DESC] = "Invia il lavoro alla GPU a parti, ogni N draw tra un pass e l'altro, così la GPU inizia prima; 0 lo disattiva.",
    [UI_MENU_VK_VALIDATION] = "Layer di validazione",
    [UI_MENU_VK_VALIDATION_DESC] = "Controlla ogni chiamata Vulkan e rallenta molto il gioco.",
    [UI_MENU_VK_VALIDATION_MISSING] = "Il layer di validazione non è installato.",
    [UI_MENU_VK_DYN_VERTEX] = "Vertex state dinamico",
    [UI_MENU_VK_DYN_VERTEX_DESC] = "Forza l'attivazione o disattivazione del vertex input dinamico; il valore predefinito dipende dalla GPU.",
    [UI_MENU_VK_DYN_A2C] = "Alpha to coverage dinamico",
    [UI_MENU_VK_DYN_A2C_DESC] = "Forza l'attivazione o disattivazione dell'alpha to coverage dinamico. Predefinito: disattivato sul driver AMD per RDNA 2 e "
                                "precedenti, che con esso disegna i personaggi neri, attivato altrove.",
    [UI_MENU_VK_SUBGROUP_PIN] = "Dimensione subgroup fissa", [UI_MENU_VK_SUBGROUP_PIN_DESC] = "Blocca la dimensione dei subgroup degli shader.",
    [UI_MENU_TRACE] = "Log prestazioni", [UI_MENU_TRACE_DESC] = "Scrive i tempi dei frame su un file.",
    [UI_MENU_FLIGHT] = "Registratore di volo",
    [UI_MENU_FLIGHT_DESC] = "Conserva una breve cronologia e la salva quando un frame si blocca.",
    [UI_MENU_FLIGHT_SPIKE_MS] = "Soglia di blocco (ms)",
    [UI_MENU_FLIGHT_SPIKE_MS_DESC] = "Durata di un frame considerata un blocco.",
    [UI_MENU_INPUT_RECORD] = "Registrazione input",
    [UI_MENU_INPUT_RECORD_DESC] = "Scrive i tuoi input su un file per le segnalazioni di bug.",
    [UI_MENU_OPEN_LOG] = "Apri cartella dei log", [UI_MENU_OPEN_LOG_DESC] = "Mostra la cartella con i file di log.",
    [UI_MENU_COPY_INFO] = "Copia info di sistema",
    [UI_MENU_COPY_INFO_DESC] = "Copia negli appunti GPU, driver, CPU, RAM e impostazioni modificate.",
    [UI_MENU_SAVE_REPORT] = "Salva report del bug",
    [UI_MENU_SAVE_REPORT_DESC] = "Crea uno zip con info di sistema, log e impostazioni nella cartella reports accanto a dkb.exe e lo mostra. Allegalo a una issue su GitHub.",
    [UI_MENU_SAVE_REPORT_DONE] = "Salvato",
    [UI_MENU_COPY_INFO_DONE] = "Copiato", [UI_MENU_ACTION_FAILED] = "non riuscito",
    [UI_MENU_RESET] = "Ripristina tutte le impostazioni", [UI_MENU_RESET_DESC] = "Vale per tutte le schede.",
    [UI_MENU_RESET_CONFIRM] = "Ripristinare tutte le impostazioni predefinite?", [UI_MENU_RESET_YES] = "Ripristina",
    [UI_MENU_RESET_NO] = "Annulla",
    [UI_MENU_TAB_MODS] = "Mod",
    [UI_MENU_MODS_NOTE] = "Le modifiche si applicano al prossimo avvio. Clicca una mod o premi A per attivarla o disattivarla; sinistra e destra la spostano nell'ordine, e dove due mod hanno lo stesso file vince la prima.",
    [UI_MENU_MODS_EMPTY] = "Nessuna mod. Metti ogni mod in una sua cartella dentro la cartella mods accanto a dkb.exe (Apri cartella mod qui sotto), poi riavvia il gioco. Vedi docs/mods.md.",
    [UI_MENU_MODS_OFF] = "Le mod sono disattivate (DKB_ROMFS_MODS=0).",
    [UI_MENU_MODS_OPEN] = "Apri cartella mod",
    [UI_MENU_MODS_OPEN_DESC] = "Mostra la cartella mods accanto a dkb.exe, creandola se manca.",
    [UI_MENU_MODS_LOOSE] = "File sciolti",
    [UI_MENU_MODS_BY] = "di %s", [UI_MENU_MODS_FILES] = "%u file",
    [UI_MENU_MODS_OVERRIDDEN] = "%u sostituiti da mod con priorità più alta",
    [UI_MENU_MODS_PATCHES] = "le patch del codice richiedono il setup",
    [UI_MENU_MODS_DETAIL] = "%u sostituiti, %u aggiunti. Cartella: %s (struttura %s).",
    [UI_MENU_TAB_DEBUG] = "Debug",
    [UI_MENU_DBG_NOTE] = "Per test e segnalazioni di bug: visibile perché debug_menu è attivo in dkb.ini (o DKB_DEBUG_MENU=1). Cambiare un'opzione qui può rendere il gioco più lento o instabile.",
    [UI_MENU_DBG_GROUP_LIVE] = "Valori in tempo reale",
    [UI_MENU_DBG_GROUP_SWITCHES] = "Opzioni di debug",
    [UI_MENU_DBG_GROUP_ACTIONS] = "Report",
    [UI_MENU_DBG_FPS] = "Frame rate",
    [UI_MENU_DBG_FRAME] = "Frame time",
    [UI_MENU_DBG_REPLAY] = "Tempo di replay",
    [UI_MENU_DBG_DRAWS] = "Draw per frame",
    [UI_MENU_DBG_PIPES_BUILT] = "Pipeline create",
    [UI_MENU_DBG_PIPES_QUEUED] = "Pipeline in coda",
    [UI_MENU_DBG_PIPES_DESC] = "Pipeline grafiche create da quando la scheda è stata aperta la prima volta in questa sessione (i contatori avanzano mentre è visibile questa scheda o l'overlay completo).",
    [UI_MENU_DBG_COUNTER_DESC] = "Sola lettura; aggiornato mentre questa scheda è aperta.",
    [UI_MENU_DBG_STALLS] = "Stalli",
    [UI_MENU_DBG_STALLS_DESC] = "Quante volte il watchdog non ha visto frame presentati per il Tempo di dump stallo; ogni caso ha un dump nel log.",
    [UI_MENU_DBG_PROFILE] = "Profilo dispositivo",
    [UI_MENU_DBG_MODS] = "Mod attive",
    [UI_MENU_DBG_BUILD] = "Versione del gioco",
    [UI_MENU_DBG_FIX_VS_FAULT] = "Salto light-quad",
    [UI_MENU_DBG_FIX_VS_FAULT_ALL] = "Tutte le GPU",
    [UI_MENU_DBG_FIX_VS_FAULT_DESC] = "Il salto del vertex stage che manda in errore le GPU NVIDIA nella discesa di Snow World (docs/dkb-testing.md). Tutte le GPU lo applica ovunque, per confrontare una perdita del dispositivo su AMD.",
    [UI_MENU_DBG_STALL_DUMP] = "Tempo di dump stallo",
    [UI_MENU_DBG_STALL_DUMP_DESC] = "Secondi senza frame presentati prima che il log riceva il dump dello scheduler. 0 lo disattiva.",

    [UI_MENU_OV_FPS] = "%.0f FPS", [UI_MENU_OV_FPS_FG] = "%.0f (%.0f) FG", [UI_MENU_OV_FRAME_MS] = "%.1f ms", [UI_MENU_OV_GAME_PCT] = "gioco %.0f%%",
    [UI_MENU_OV_MAX_MS] = "max %.1f ms",
    [UI_MENU_OV_GPU] = "GPU", [UI_MENU_OV_CPU] = "CPU", [UI_MENU_OV_RAM] = "RAM", [UI_MENU_OV_VRAM] = "VRAM",
    [UI_MENU_OV_TEMP] = "Temperatura", [UI_MENU_OV_POWER] = "Consumo", [UI_MENU_OV_CLOCK] = "Clock",
    [UI_MENU_OV_NONE] = "-",
    [UI_MENU_OV_REPLAY] = "Preparazione frame GPU", [UI_MENU_OV_GPU_TIME] = "GPU occupata per frame",
    [UI_MENU_OV_PIPE_WAIT] = "Attese pipeline",
    [UI_MENU_OV_SHADER_WAIT] = "Attese shader", [UI_MENU_OV_TEX_UPLOADS] = "Caricamenti texture",
    [UI_MENU_OV_PART_GAME] = "Gioco", [UI_MENU_OV_PART_TEX] = "Attese texture", [UI_MENU_OV_PART_FENCE] = "Attese GPU",
    [UI_MENU_OV_PART_PRESENT] = "Attese present", [UI_MENU_OV_PART_PACE] = "Limite fps",
    [UI_MENU_OV_FMT_PCT] = "%.0f%%", [UI_MENU_OV_FMT_TEMP] = "%.0f °C", [UI_MENU_OV_FMT_POWER] = "%.0f W",
    [UI_MENU_OV_FMT_MHZ] = "%.0f MHz", [UI_MENU_OV_FMT_GB] = "%.1f GB", [UI_MENU_OV_FMT_GB_OF] = "/ %.1f GB",
    [UI_MENU_OV_GAME_GB] = "gioco %.1f GB", [UI_MENU_OV_FMT_MS] = "%.2f ms", [UI_MENU_OV_PER_FRAME] = "%.1f per frame",
    [UI_MENU_OV_WINDOW] = "Finestra", [UI_MENU_OV_OUTPUT] = "Immagine di gioco", [UI_MENU_OV_SCENE] = "Scena 3D",
    [UI_MENU_OV_SCALING] = "Ridimensionamento", [UI_MENU_OV_LIMIT] = "Limite fps", [UI_MENU_OV_PRESENT] = "Presentazione",
    [UI_MENU_OV_GAME_TIMING] = "Tempo di gioco",
    [UI_MENU_OV_FMT_SIZE] = "%ux%u", [UI_MENU_OV_FMT_SCENE] = "%ux%u, %.0f%%",
    [UI_MENU_OV_FMT_UPSCALE] = "%ux%u -> %ux%u",
    [UI_MENU_OV_NO_UPSCALER] = "nessun upscaler",
    [UI_MENU_OV_FMT_SHARP] = "%s, nitidezza %d%%", [UI_MENU_OV_SCALE_NONE] = "nessuno (1:1)",
    [UI_MENU_OV_SCALE_BILINEAR] = "bilineare",
};

#define SWKBD_ONLY(name, ...) static const char *const name[UI_TEXT_COUNT] = {SWKBD(__VA_ARGS__)}
// Japanese menu text.
static const char *const text_ja[UI_TEXT_COUNT] = {
    [UI_MENU_SPLASH_STARTING] = "起動中", [UI_MENU_SPLASH_SHADERS] = "シェーダーを準備中",
    [UI_MENU_SPLASH_PIPELINES] = "パイプラインを構築中", [UI_MENU_SPLASH_GAME] = "ゲームを起動中",
    [UI_MENU_SPLASH_COUNT_SHADERS] = "シェーダー %s / %s", [UI_MENU_SPLASH_COUNT_PIPELINES] = "パイプライン %s / %s",
    [UI_MENU_SPLASH_LEFT_SECONDS] = "この工程の残り時間: 約%d秒",
    [UI_MENU_SPLASH_LEFT_MINUTES] = "この工程の残り時間: 約%d分",
    [UI_MENU_SPLASH_VERSION] = "v%s  \xc2\xb7  ゲーム %s",
    [UI_MENU_SPLASH_TIP_FULLSCREEN] = "F11キーでウィンドウとフルスクリーンを切り替えられます。",
    [UI_MENU_SPLASH_TIP_SETTINGS] = "ゲーム中にF1キーまたはEscキーを押すと設定を開けます。ゲームパッドのHomeボタンでも開けます。",
    [UI_MENU_SPLASH_TIP_OVERLAY] = "ゲーム中にF10キーを押すと、パフォーマンスオーバーレイを表示できます。",
    [UI_MENU_SPLASH_TIP_GRAPHICS] = "アップスケーラーとHDRは、設定の「グラフィック」タブにあります。",
    [UI_MENU_SPLASH_TIP_FRAME_RATE] = "フレームレート制限とフレーム生成は、設定の「ディスプレイ」タブにあります。",
    [UI_MENU_SPLASH_TIP_REMAP] = "ボタンやキーの割り当ては、設定の「操作」タブで変更できます。",
    [UI_MENU_SPLASH_TIP_KEPT] = "ここで準備した内容は保存されるので、次回からは起動が速くなります。",
    [UI_MENU_SPLASH_TIP_TABS] = "設定画面では、QキーとEキーでタブを切り替えられます。",
    [UI_MENU_PAD_DEVICE] = "コントローラー", [UI_MENU_PAD_DEVICE_AUTO_FMT] = "自動: %s",
    [UI_MENU_PAD_DEVICE_DESC] = "使用するコントローラーを選びます。変更はすぐに反映されます。\n\n"
        "協力プレイがオフのとき、新しく接続したコントローラーがプレイヤー1を引き継ぐことがあります。"
        "使用中のコントローラーが切断されると、接続中の別のコントローラーが引き継ぎます。\n\n"
        "手動で選んだ内容はすぐに反映されます。プレイヤー1の割り当ては、1人プレイと協力プレイで別々に保存されます。"
        "「自動」では、接続中のコントローラーから使用します。\n\n"
        "キーボードとマウスはそのまま使えます。",
    [UI_MENU_COOP] = "協力プレイ",
    [UI_MENU_COOP_DESC] = "オン: 2台目に接続したコントローラーでプレイヤー2として遊べます。\n\n"
        "オフ: 新しく接続したコントローラーがプレイヤー1を引き継ぐことがあります。"
        "すでに接続しているコントローラーは、接続し直すか、「コントローラー」で選択してください。",
    [UI_MENU_PAD2_DEVICE] = "プレイヤー2のコントローラー",
    [UI_MENU_PAD2_DEVICE_DESC] = "「自動」では、接続中のコントローラーを使います。手動で割り当てると、"
        "ほかのコントローラーでプレイヤー1を操作できる場合に限り、そのコントローラーがプレイヤー2用に確保されます。"
        "両方の割り当てが同じコントローラーの場合は、プレイヤー1が優先されます。",
    [UI_MENU_PAD2_NEEDS_COOP] = "協力プレイが必要です",
    [UI_MENU_PAD_SHORTCUTS] = "コントローラーのショートカット",
    [UI_MENU_PAD_SHORTCUTS_DESC] = "オン: +ボタンと-ボタン、またはGuide/Homeボタンで設定を開き、L3 + R3でパフォーマンスオーバーレイを切り替えます。\n\n"
        "オフ: コントローラーのショートカットを無効にし、すべてのボタンをゲームに渡します（Steam Deckでは、"
        "本体のショートカットがこれらのボタンを使うため便利です）。キーボードのF1キーでは引き続き設定を開けます。",
    [UI_MENU_PAD_FULLSCREEN_HOLD] = "フルスクリーン長押しショートカット",
    [UI_MENU_PAD_FULLSCREEN_HOLD_DESC] = "オフ: +ボタンと-ボタンで設定を開閉します。\n\n"
        "オン: +ボタンと-ボタンを0.5秒間長押しすると、代わりにフルスクリーンを切り替えます。\n\n"
        "Guide/HomeボタンとキーボードのF1キーは、どちらのモードでも使えます。",
    [UI_MENU_SHORTCUT_SETTINGS_COMBO_DESC] = "表示されている+と-の割り当てを同時に押すと、設定を開閉します。\n\n"
        "このショートカットは、現在のボタン割り当てに従います。\n\nキーボードでは F1 です。",
    [UI_MENU_SHORTCUTS] = "ショートカット",
    [UI_MENU_SHORTCUT_READONLY] = "変更できないショートカット",
    [UI_MENU_SHORTCUT_SETTINGS] = "設定メニューを開く",
    [UI_MENU_SHORTCUT_SETTINGS_DESC] = "GuideボタンまたはHomeボタンを押すと、設定を開閉します。\n\nキーボードでは F1 です。\n\n"
        "このボタンは、クライアントまたはOSがゲームに渡す必要があります。",
    [UI_MENU_SHORTCUT_FULLSCREEN] = "フルスクリーン切り替え",
    [UI_MENU_SHORTCUT_FULLSCREEN_DESC] = "表示されている2つのボタンを同時に0.5秒間長押しすると、フルスクリーンを切り替えます。\n\n"
        "もう一度行うときは、いったん両方のボタンを離してください。\n\nキーボードでは F11 です。",
    [UI_MENU_SHORTCUT_PERFORMANCE] = "パフォーマンス表示の切り替え",
    [UI_MENU_SHORTCUT_PERFORMANCE_DESC] = "スティック押し込みの2つの割り当てを同時に押すと、パフォーマンス表示を"
        "オフ、FPS、フル、内訳の順に切り替えます。\n\nこのショートカットは、現在のスティック押し込みの割り当てに従います。\n\n"
        "キーボードでは F10 です。",
    [UI_MENU_PAD_CONNECTED] = "接続済み",
    [UI_MENU_PAD_WAITING] = "コントローラーを接続すると再開します",
    [UI_MENU_PAD_NONE] = "コントローラーが接続されていません",
    [UI_MENU_PAD_SAVED] = "保存されたコントローラー",
    SWKBD("文字入力", "名前を入力してください", "ウマ", "OK", "キャンセル", "コントローラー: A = OK、B = キャンセル"),

    [UI_MENU_TITLE] = "設定",
    [UI_MENU_TAB_DISPLAY] = "ディスプレイ", [UI_MENU_TAB_GRAPHICS] = "グラフィック",
    [UI_MENU_TAB_GAME] = "ゲーム", [UI_MENU_TAB_SOUND] = "サウンド",
    [UI_MENU_TAB_CONTROLS] = "操作", [UI_MENU_TAB_MENU] = "メニュー", [UI_MENU_TAB_ADVANCED] = "詳細設定",
    [UI_MENU_TAB_AMIIBO] = "amiibo",
    [UI_MENU_CONTINUE] = "ゲームに戻る", [UI_MENU_QUIT] = "ゲームを終了",
    [UI_MENU_ON] = "オン", [UI_MENU_OFF] = "オフ", [UI_MENU_AUTO] = "自動", [UI_MENU_IS_DEFAULT] = "初期設定",
    [UI_MENU_AFTER_RESTART] = "再起動が必要です", [UI_MENU_SET_BY_ENV] = "環境変数により固定されています",
    [UI_MENU_SAVE_FAILED] = "設定を保存できませんでした",
    [UI_MENU_VERSION] = "DKB Recomp %s、ゲーム %s",
    [UI_MENU_SUPPORT] = "プロジェクトを応援する: ko-fi.com/lucasblippng",

    [UI_MENU_FULLSCREEN] = "フルスクリーン", [UI_MENU_FULLSCREEN_DESC] = "ゲームを画面全体に表示します。F11キーで切り替えられます。",
    [UI_MENU_WINDOW_MODE] = "ウィンドウモード",
    [UI_MENU_WINDOW_MODE_DESC] = "F11キーで、「ウィンドウ」と、最後に使ったフルスクリーンモードを切り替えます。",
    [UI_MENU_WINDOW_MODE_WINDOWED] = "ウィンドウ", [UI_MENU_WINDOW_MODE_BORDERLESS] = "ボーダーレス",
    [UI_MENU_WINDOW_MODE_FULLSCREEN] = "フルスクリーン",
    [UI_MENU_WINDOW_SIZE] = "ウィンドウサイズ", [UI_MENU_WINDOW_SIZE_DESC] = "ウィンドウモードでのデスクトップウィンドウの大きさを設定します。",
    [UI_MENU_WINDOW_SIZE_CUSTOM] = "カスタム",
    [UI_MENU_WINDOWED_ONLY] = "ウィンドウモードでのみ使えます",
    [UI_MENU_PRESENT] = "フレーム同期", [UI_MENU_PRESENT_DESC] = "V-Sync: ディスプレイの更新を待ってから表示します。\n"
                             "メールボックス: 対応している場合、更新のたびに最新の完成フレームを表示します。\n"
                             "即時: フレームができ次第表示します。画面のティアリングが起きることがあります。",
    [UI_MENU_PRESENT_MAILBOX] = "メールボックス", [UI_MENU_PRESENT_VSYNC] = "V-Sync", [UI_MENU_PRESENT_IMMEDIATE] = "即時",
    [UI_MENU_PRESENT_IN_USE] = "使用中: %s",
    [UI_MENU_FRAME_GEN] = "フレーム生成（試験的）",
    [UI_MENU_FRAME_GEN_DESC] = "ゲームのフレームの間に生成したフレームを挿入して、動きをなめらかにします。入力の遅延がやや増えます。"
                               "動きが速いときやカメラが切り替わるときに、映像が乱れることがあります。\n\n"
                               "オフ: ゲーム本来のフレームのみで、遅延は増えません。自動: ディスプレイの更新ごとに1フレームを表示し、"
                               "ゲームのフレームより1つ遅れて表示します。2x～8x: ゲームの1フレームにつきその数のフレームを表示します。ただし、ディスプレイが表示できる数までです。\n\n"
                               "フレーム同期を「メールボックス」または「即時」にする必要があります。"
                               "処理が一瞬止まったときや、ゲームの次のフレームがすでに待機しているときは、生成フレームを省略します。",
    [UI_MENU_FRAME_GEN_2X] = "2x", [UI_MENU_FRAME_GEN_3X] = "3x", [UI_MENU_FRAME_GEN_4X] = "4x", [UI_MENU_FRAME_GEN_5X] = "5x",
    [UI_MENU_FRAME_GEN_6X] = "6x", [UI_MENU_FRAME_GEN_7X] = "7x", [UI_MENU_FRAME_GEN_8X] = "8x",
    [UI_MENU_FRAME_GEN_VSYNC] = "V-Syncでは無効",
    [UI_MENU_FRAME_GEN_BY] = "フレーム生成の方式",
    [UI_MENU_FRAME_GEN_BY_DESC] = "内蔵: 映像だけからフレームを作ります。AMD FSR 3.1: シーンの深度とモーション、さらにオプティカルフローも使うため、"
                                  "GPUの負荷が増えます。NVIDIA DLSS: 同じ情報をDLSS Frame Generationで使います。"
                                  "RTX 40シリーズ以降が必要です（NGXが判断。Windowsのみ）。"
                                  "どちらも2xのフレームのみ生成します。\n\n"
                                  "どちらも、3D描画を出力サイズより小さくした時間方向アップスケーラー（DLSS、FSR 3.1、FSR 4）が必要です。"
                                  "生成できなかったフレームは、内蔵方式で補います。\n\n"
                                  "AMD FSR 4 (ML): AMDの機械学習によるフレーム生成で作ります。お手持ちのAMDライブラリから作成したパックが必要です"
                                  "（docs/dkb-framegen.md）。同じアップスケーラーが必要で、"
                                  "初めて選んだあとは再起動が必要です。",
    [UI_MENU_FRAME_GEN_BUILTIN] = "内蔵", [UI_MENU_FRAME_GEN_FSR3] = "AMD FSR 3.1", [UI_MENU_FRAME_GEN_FSR4] = "AMD FSR 4 (ML)",
    [UI_MENU_FRAME_GEN_DLSS] = "NVIDIA DLSS",
    [UI_MENU_FRAME_GEN_BY_NEEDS] = "3D描画を出力サイズより小さくしたDLSS、FSR 3.1、FSR 4が必要です",
    [UI_MENU_MIRROR_BUDGET] = "ミラーメモリの上限",
    [UI_MENU_MIRROR_BUDGET_DESC] = "ゲームメモリのコピー（GPUメモリモード: ミラー）が合計で使うビデオメモリの上限です。容量の小さいカードで、"
                                   "テクスチャの余裕を確保します。"
                                   "「自動」では、カードの容量の4分の1（最大3 GiB）まで使い、4.5 GiB以下のカードでは8分の1までです。"
                                   "コピーを断られたメモリは、GPUがシステムメモリから直接読み込みます。8 GB以下のカードで、しばらくするとゲームが重くなるときに試してください。",
    [UI_MENU_MIRROR_BUDGET_NONE] = "上限なし", [UI_MENU_FMT_MIB] = "%s MiB",
    [UI_MENU_LOD_BIAS] = "アップスケール時のテクスチャ精細度（試験的）",
    [UI_MENU_LOD_BIAS_AMD] = "AMD推奨",
    [UI_MENU_LOD_BIAS_DESC] = "FSR 3.1、FSR 4、DLSSを使い、3Dシーン解像度が「フル」以外のとき、テクスチャは小さい映像に合わせて選ばれるため、"
                              "アップスケール後もぼやけたままになります。\n\n"
                              "オフ: ゲーム本来のテクスチャ精細度。自動: アップスケール後のサイズに合わせてテクスチャを選ぶため、"
                              "表面やその上の文字が鮮明になります。細かい模様はちらつきやすくなります。AMD推奨: AMDのFSR資料の推奨に従い、"
                              "「自動」よりさらに1段階鮮明にします。細かい模様のちらつきはさらに増えます。"
                              "ゲーム標準のアップスケーラーでは効果がありません。\n\n再起動後に反映されます。",
    [UI_MENU_GPU] = "グラフィックスカード", [UI_MENU_GPU_DESC] = "ゲームを実行するグラフィックスカードを選びます。特定のカードを使う必要がなければ「自動」のままにしてください。",
    [UI_MENU_GPU_AUTO] = "自動",
    [UI_MENU_PERF_OVERLAY] = "パフォーマンスオーバーレイ",
    [UI_MENU_PERF_OVERLAY_DESC] = "右上にFPSを表示します。「カウンター」は背景なしの大きな数字で表示します。「フル」ではフレームタイムのグラフとハードウェアの統計も表示します。"
                                  "「内訳」ではグラフ内の各フレームを、ゲーム自身の処理、GPUフレーム準備、"
                                  "待機の種類ごとの待ち時間、フレームレート制限に分けて表示します。F10キーでモードを切り替えられます。",
    [UI_MENU_PERF_OFF] = "オフ", [UI_MENU_PERF_FPS] = "FPS", [UI_MENU_PERF_FULL] = "フル", [UI_MENU_PERF_BREAKDOWN] = "内訳",
    [UI_MENU_PERF_COUNTER] = "カウンター",
    // printf format of the overlay line in FPS mode: the frame rate
    [UI_PERF_LINE_FPS] = "%.0f fps",
    [UI_PERF_LINE_FPS_FG] = "%.0f fps (%.0f) FG",
    // the small label beside the number in Counter mode
    [UI_PERF_FPS_LABEL] = "FPS",
    [UI_MENU_RESOLUTION_GROUP] = "解像度",
    [UI_MENU_DISPLAY_OUTPUT] = "ディスプレイ出力",
    [UI_MENU_RENDER_OPTIONS] = "描画オプション",
    [UI_MENU_OUTPUT_RES] = "描画解像度",
    [UI_MENU_ULTRAWIDE] = "ウルトラワイド",
    [UI_MENU_ENABLE_ULTRAWIDE] = "ウルトラワイドを有効にする",
    [UI_MENU_ULTRAWIDE_DESC] = "21:9や32:9のディスプレイ向けに、ゲームの視界を広げます。",
    [UI_MENU_WIDE_RES] = "描画解像度",
    [UI_MENU_WIDE_RES_DESC] = "ディスプレイに合わせて拡大縮小する前の、ゲーム映像の解像度を設定します。"
                             "解像度が高いほど鮮明になりますが、GPUの負荷とビデオメモリの使用量が増えます。\n\n"
                             "21:9や32:9の選択肢を使うには、ウルトラワイドを有効にしてください。",
    [UI_MENU_HUD_POSITION] = "HUDの位置",
    [UI_MENU_HUD_POSITION_DESC] = "四隅の表示を画面の端に寄せるか、中央の16:9の範囲内に収めるかを選びます。"
                                 "メニューと照準マーカーは中央のままです。",
    [UI_MENU_HUD_EDGES] = "画面の端", [UI_MENU_HUD_CENTERED] = "中央 (16:9)",
    [UI_MENU_WIDE_DISABLED] = "先にウルトラワイドを有効にしてください",
    [UI_MENU_OUTPUT_RES_DESC] = "ゲームが映像とインターフェースを描画するサイズです。1920 x 1080を超えると、"
                                "ビデオメモリとGPU時間がより多く必要になります。横長のサイズ（21:9）では、カメラの視界が広がり、"
                                "HUDが画面の四隅に移ります。縦長のサイズ（16:10、Steam Deck）では、HUDが画面の上端と"
                                "下端に移ります。",
    [UI_MENU_RENDER_SCALE] = "3D描画スケール",
    [UI_MENU_RENDER_SCALE_DESC] = "ゲーム解像度に対する3Dシーンの大きさです。ゲームのFSRがそのサイズに拡大します。"
                                  "100 %を超えると、ギザギザが滑らかになります（スーパーサンプリング）が、GPUの負荷が大きくなります。",
    [UI_MENU_RENDER_SCALE_GAME] = "ゲーム標準 (83 %)",
    [UI_MENU_SCENE_RES] = "3Dシーン解像度",
    [UI_MENU_SCENE_RES_DESC] = "「自動」では、ゲームが負荷に応じて3Dシーンの大きさを調整します。通常は描画解像度の縦横それぞれ3分の2で描画し、"
                               "あとから拡大します。「フル」では、3Dシーンを描画解像度いっぱいで描画します。"
                               "映像は鮮明になりますがGPUの負荷が高くなり、アップスケーラーとDLSSは使われません。次回の起動時に反映されます。",
    [UI_MENU_SCENE_RES_AUTO] = "自動（ゲーム標準）", [UI_MENU_SCENE_RES_FULL] = "フル",
    [UI_MENU_UPSCALER] = "アップスケール方式",
    [UI_MENU_UPSCALER_DESC] = "ゲームの3Dシーンを拡大する方式です。「ゲーム標準」では、ゲーム本来のアップスケーラーを使います。"
                              "NVIDIA DLSS（WindowsまたはLinux版、RTX GPU、モデルをゲームと同じ場所に置きます: "
                              "nvngx_dlss.dll、Linuxではlibnvidia-ngx-dlss.so.<バージョン>）、AMD FSR 3.1、AMD FSR 4、Intel XeSS"
                              "（dkb.exeと同じ場所にlibxess.dll）を選ぶと置き換わります。DLSSは次回の起動時に反映されます。"
                              "完成した映像をウィンドウに合わせる処理は、ウィンドウスケーリングフィルターが行います。",
    [UI_MENU_UPSCALER_GAME] = "ゲーム標準", [UI_MENU_UPSCALER_DLSS] = "NVIDIA DLSS",
    [UI_MENU_UPSCALER_FSR3] = "AMD FSR 3.1", [UI_MENU_UPSCALER_FSR4] = "AMD FSR 4", [UI_MENU_UPSCALER_XESS] = "Intel XeSS",
    [UI_MENU_DLSS_NOT_IN_BUILD] = "DLSSにはWindows版またはLinux版が必要です",
    [UI_MENU_PRESET] = "パフォーマンスプリセット",
    [UI_MENU_PRESET_DESC] = "PCの性能帯に合わせて、描画解像度、アップスケーラー、テクスチャ圧縮、フレーム生成を設定します。"
                            "「おすすめ」では、GPUメモリ、RAM、プロセッサー数からレベルを選びます。"
                            "手動で設定した項目は、プリセットより優先されます。次回の起動時に反映されます。",
    [UI_MENU_PRESET_CUSTOM] = "カスタム", [UI_MENU_PRESET_RECOMMENDED] = "おすすめ", [UI_MENU_PRESET_MINIMUM] = "1 最小",
    [UI_MENU_PRESET_LOW] = "2 低", [UI_MENU_PRESET_MEDIUM] = "3 中", [UI_MENU_PRESET_HIGH] = "4 高",
    [UI_MENU_PRESET_ULTRA] = "5 ウルトラ",
    [UI_MENU_PRESET_DECK_ACTIVE] = "携帯モード用プロファイルが有効です",
    [UI_MENU_PRESET_DECK_DESC] = "携帯モード用プロファイル（device_profile）が、それ専用の初期値を設定します。個別の設定は調整できます。"
                                 "パフォーマンスプリセットを使うには、device_profileをdesktopにして再起動してください。",
    [UI_MENU_DLSS_MODE] = "アップスケーラーの品質モード",
    [UI_MENU_DLSS_MODE_DESC] = "DLSS、FSR 3.1、FSR 4が3Dシーンをどこまで拡大するかを決めます。DLAAは出力サイズのまま描画し、"
                               "ウルトラパフォーマンスは出力の3分の1で描画します。3Dシーン解像度が「自動」のときに使われます。次回の起動時に反映されます。",
    [UI_MENU_DLSS_MODE_DLAA] = "DLAA（ネイティブ）", [UI_MENU_DLSS_MODE_QUALITY] = "クオリティ",
    [UI_MENU_DLSS_MODE_BALANCED] = "バランス", [UI_MENU_DLSS_MODE_PERFORMANCE] = "パフォーマンス",
    [UI_MENU_DLSS_MODE_ULTRA_PERF] = "ウルトラパフォーマンス",
    [UI_MENU_DLSS_PRESET] = "DLSSモデル",
    [UI_MENU_DLSS_PRESET_DESC] = "アップスケールに使うDLSSモデルを選びます。「自動」ではトランスフォーマーモデルのKを使い、ウルトラパフォーマンスではLを使います。"
                                 "JとKはDLSS 4、LとMはDLSS 4.5のトランスフォーマーモデルです。Mはより鮮明ですが、GPU時間はKの約3倍かかります。次回のアップスケール時に反映されます。",
    [UI_MENU_DLSS_PRE_TONEMAP] = "DLSSをトーンマップ前に適用",
    [UI_MENU_DLSS_PRE_TONEMAP_DESC] = "ブルーム、グロー、カラーグレーディングの前の生の3D照明をアップスケールし、"
                                      "その後にそれらの効果をフル画面解像度で適用します。"
                                      "SDRでもHDRでも、ハイライトのちらつき、キラキラ、暗いハロが減ります。GPUとVRAMの使用量がわずかに増えます。",
    [UI_MENU_DLSS_PRE_TONEMAP_DOF] = "背景ぼかし（被写界深度）",
    [UI_MENU_DLSS_PRE_TONEMAP_DOF_DESC] = "DLSSをトーンマップ前に適用しているとき、ゲームが通常使う背景ぼかしをいつ行うかを選びます。"
                                          "「DLSSの前」ではゲーム本来の順序を保ち、手前の輪郭がなめらかになります。「DLSSの後」では、先に3D世界を鮮明にしてから、フル解像度で背景をぼかします。",
    [UI_MENU_DLSS_PRE_TONEMAP_DOF_PRE] = "DLSSの前",
    [UI_MENU_DLSS_PRE_TONEMAP_DOF_POST] = "DLSSの後",
    [UI_MENU_FILTER] = "ウィンドウスケーリングフィルター",
    [UI_MENU_FILTER_DESC] = "完成した映像をウィンドウに合わせて拡大縮小する方法です。どのアップスケール方式でも使えます。初期設定のAMD FSR 1は、"
                            "ウィンドウが映像より大きい場合に、従来どおりAMDのエッジ適応型アップスケーラーで拡大します。"
                            "リニアは最もシンプルで、最もやわらかくなります。Catmull-RomとLanczosは輪郭を鮮明に保ち、Lanczosが最も鮮明です。"
                            "この3つは、ウィンドウの大きさにかかわらずシャープネスで鮮明化でき、ゲーム標準のHDR映像も拡大できます。"
                            "映像より小さいウィンドウでは、ウィンドウの各ピクセルが覆う範囲のピクセルを使ってフィルターをかけます。",
    [UI_MENU_FILTER_LINEAR] = "リニア", [UI_MENU_FILTER_CATMULL_ROM] = "Catmull-Rom", [UI_MENU_FILTER_LANCZOS] = "Lanczos",
    [UI_MENU_FILTER_FSR1] = "AMD FSR 1",
    [UI_MENU_FILTER_SHARPNESS_ONLY] = "ウィンドウ = 出力: シャープネスにのみ影響します",
    [UI_MENU_ASPECT] = "ディスプレイスケーリング",
    [UI_MENU_ASPECT_DESC] = "「初期設定」では、ゲームの縦横比を保ち、必要に応じて黒帯を加えます。\n"
                            "「引き伸ばして表示」では、ウィンドウまたは画面全体を使います。縦横比が異なる場合のみ、映像が引き伸ばされます。",
    [UI_MENU_ASPECT_FIT] = "初期設定", [UI_MENU_ASPECT_STRETCH] = "引き伸ばして表示",
    [UI_MENU_FOV] = "視野角",
    [UI_MENU_FOV_DESC] = "元の角度に対する割合で、カメラの視野を調整します。100%でゲーム本来の視野になります。",
    [UI_MENU_SHARPNESS] = "シャープネス",
    [UI_MENU_SHARPNESS_DESC] = "完成した映像をウィンドウに合わせて拡大縮小するときに鮮明化します。AMD FSR 1では拡大するときに、"
                               "リニア、Catmull-Rom、Lanczosでは出力と同じサイズを含め、どのウィンドウサイズでも働きます。0でオフになります。"
                               "強すぎると、輪郭のまわりにハロが出ます。",
    [UI_MENU_SHARPNESS_NO_EFFECT] = "このスケーリングフィルターでは効果がありません。ほかのフィルターを選んでください",
    [UI_MENU_NO_UPSCALING] = "ゲームの映像を小さくする必要があります",
    [UI_MENU_SMAA] = "アンチエイリアス",
    [UI_MENU_SMAA_DESC] = "ゲーム映像とHUDのギザギザを滑らかにします。設定が高いほどGPU時間を使います。FXAAは最も軽く、最もやわらかくなります。",
    [UI_MENU_SMAA_LOW] = "低", [UI_MENU_SMAA_MEDIUM] = "中", [UI_MENU_SMAA_HIGH] = "高", [UI_MENU_SMAA_FXAA] = "FXAA（最速）",
    [UI_MENU_AO] = "アンビエントオクルージョン",
    [UI_MENU_AO_DESC] = "シーンの深度をもとに、隅、物の下、溝にやわらかな接触影を付けます。「中」は半分の解像度で処理し、「高」はGPU時間が増えます。",
    [UI_MENU_DRAW_DISTANCE] = "装飾物の描画距離",
    [UI_MENU_DRAW_DISTANCE_DESC] = "草、雑草、花、小さな岩をどこまで遠くまで描画するかを決めます。低くするとCPUとGPUの負荷が下がります（距離を半分にすると、描画回数が約40パーセント減ります）が、"
                                   "装飾物が近くで現れるようになります。高くすると、より遠くまで表示されます。\n\n再起動後に反映されます。",
    [UI_MENU_SHADOW_HIGH] = "高解像度シャドウ",
    [UI_MENU_SHADOW_HIGH_DESC] = "太陽の影を、縦横2倍（精細度は4倍）のシャドウマップに描画します。影の輪郭が鮮明になり、ちらつきが減ります。"
                                 "GPU時間がわずかに増え、ビデオメモリを約50 MB多く使います。\n\n再起動後に反映されます。",
    [UI_MENU_SHADOW_FAR] = "遠距離シャドウ",
    [UI_MENU_SHADOW_FAR_DESC] = "太陽のシャドウマップが届く距離を、350mから700mに倍にします。同じシャドウマップがより遠くまで届くため、"
                                "40mより先の影はやわらかくなります。高解像度シャドウとあわせて使うのがおすすめです。\n\n再起動後に反映されます。",
    [UI_MENU_HUD_MINIMAL] = "最小限のHUD",
    [UI_MENU_HUD_MINIMAL_DESC] = "カウンター（ゴールド、チップ、アイテム、帰還バルーン、ライフボトル）を隠し、ハート、目的、操作ガイドだけを残します。"
                                 "画面の情報が減り、有機ELやプラズマの画面での焼き付きのリスクも下がります。\n\n再起動後に反映されます。",
    [UI_MENU_HUD_COUNTERS] = "HUDカウンター",
    [UI_MENU_HUD_COUNTERS_DESC] = "「自動で隠す」では、カウンター（ゴールド、チップ、アイテム、帰還バルーン、ライフボトルとアドレナリンボトル、樽キャノン）を徐々に消し、"
                                  "数値が変わったときだけ4秒間表示します。「非表示」では常に隠します。\n\nすぐに反映されます。",
    [UI_MENU_HUD_OBJECTIVE] = "HUDの目的表示",
    [UI_MENU_HUD_OBJECTIVE_DESC] = "「自動で隠す」では、目的の行を徐々に消し、文章が変わったときだけ8秒間表示します。「非表示」では常に隠します。\n\nすぐに反映されます。",
    [UI_MENU_HUD_HEARTS] = "HUDのハート",
    [UI_MENU_HUD_HEARTS_DESC] = "「自動で隠す」では、ハートを徐々に消し、ダメージを受けたあとの4秒間と、体力が少ないあいだは表示します。「非表示」では常に隠します。\n\nすぐに反映されます。",
    [UI_MENU_HUD_SHOWN] = "表示",
    [UI_MENU_HUD_DYNAMIC] = "自動で隠す",
    [UI_MENU_HUD_HIDDEN] = "非表示",
    [UI_MENU_CRT] = "CRTフィルター",
    [UI_MENU_CRT_DESC] = "ゲームのHUDを含む完成した映像を、CRTモニターのような見た目にします。このメニューとオーバーレイには適用されません。"
                         "すぐに反映されます。\n\n"
                         "オフ: 追加の処理もメモリも使いません。Lottes アパーチャーグリル: Timothy Lottesのcrt-lottesによる、フラットなアパーチャーグリルです"
                         "（PVMに近い見た目で、校正されたモデルではありません）。Lottes 家庭用テレビ: 同じシェーダーで、湾曲があり、シャドウマスクとビームの"
                         "ブルームが加わります。Hyllian Fast: Hyllianのcrt-hyllian-fastによる、走査線とマゼンタ・緑のマスクです。zfast CRT: Greg Hoganの"
                         "zfastによる、よりやわらかい走査線とモノクロのアパーチャーマスクです。\n\n"
                         "これらはSDR用のフィルターです。ゲーム標準のHDRでは適用されませんが、選択は保持されます。",
    [UI_MENU_CRT_LOTTES_GRILLE] = "Lottes アパーチャーグリル", [UI_MENU_CRT_LOTTES_TV] = "Lottes 家庭用テレビ",
    [UI_MENU_CRT_HYLLIAN] = "Hyllian Fast", [UI_MENU_CRT_ZFAST] = "zfast CRT",
    [UI_MENU_CRT_NATIVE_HDR] = "ゲーム標準のHDRでは適用されません",
    [UI_MENU_CRT_LINES] = "CRTの走査線数",
    [UI_MENU_CRT_LINES_DESC] = "映像を描画する仮想CRT画面の走査線数です。描画解像度とは別です。最大でウィンドウの高さの半分までで、"
                               "幅は映像の縦横比に従います。ウィンドウの高さが走査線数の整数倍でないと、"
                               "モアレが出ることがあります。",
    [UI_MENU_CRT_LINES_240] = "240", [UI_MENU_CRT_LINES_480] = "480", [UI_MENU_CRT_LINES_720] = "720",
    [UI_MENU_COLOR] = "カラー",
    [UI_MENU_COLOR_PRESET] = "カラープロファイル",
    [UI_MENU_COLOR_PRESET_DESC] = "「ゲーム標準」では、元の色を使います。\n「ビビッド（有機EL）」では、コントラストと色を強めます。\n"
                                  "「クリア」では、映像を少し明るく鮮やかにします。\n\n"
                                  "スライダーを調整すると、プロファイルは「カスタム」に切り替わります。",
    [UI_MENU_COLOR_DEFAULT] = "ゲーム標準", [UI_MENU_COLOR_VIVID] = "ビビッド（有機EL）", [UI_MENU_COLOR_CLARITY] = "クリア",
    [UI_MENU_COLOR_CUSTOM] = "カスタム",
    [UI_MENU_COLOR_BRIGHTNESS] = "明るさ", [UI_MENU_COLOR_BRIGHTNESS_DESC] = "映像を明るく、または暗くします。初期値は0%です。",
    [UI_MENU_COLOR_CONTRAST] = "コントラスト",
    [UI_MENU_COLOR_CONTRAST_DESC] = "値を上げると、暗い部分はより暗く、明るい部分はより明るくなります。初期値は100%です。",
    [UI_MENU_COLOR_SATURATION] = "彩度",
    [UI_MENU_COLOR_SATURATION_DESC] = "値を上げると、色が鮮やかになります。初期値は100%です。",
    [UI_MENU_COLOR_GAMMA] = "ガンマ",
    [UI_MENU_COLOR_GAMMA_DESC] = "1.00より小さくすると、影と中間調が明るくなります。1.00より大きくすると、暗くなります。",
    [UI_MENU_HDR_GROUP] = "HDR（試験的）",
    [UI_MENU_HDR] = "HDR出力",
    [UI_MENU_HDR_DESC] = "HDRディスプレイで、ゲームのSDR映像のハイライトを明るくします。\n\n"
                         "先に、システムのディスプレイ設定でHDRを有効にしてください。",
    [UI_MENU_HDR_NATIVE] = "ゲーム標準のHDR",
    [UI_MENU_HDR_NATIVE_DESC] = "アップデート3.2.0のゲーム標準のHDRを使います。ハイライトは、最大1400ニトまでピーク輝度に従います。"
                                "このモードでは、FSR 1、SMAA、色調整が無効になります。",
    [UI_MENU_HDR_PEAK] = "ピーク輝度",
    [UI_MENU_HDR_PEAK_DESC] = "最も明るいハイライトを、ディスプレイのピーク輝度（ニト）に合わせて設定します。",
    [UI_MENU_HDR_GAME] = "ゲームの明るさ",
    [UI_MENU_HDR_GAME_DESC] = "ゲームとHUDの通常の白の明るさを設定します。映像が暗すぎるときは上げてください。",
    [UI_MENU_HDR_UI] = "設定メニューの明るさ",
    [UI_MENU_HDR_UI_DESC] = "この設定メニューの白の明るさを設定します。ゲームのHUDは「ゲームの明るさ」に従います。",

    [UI_MENU_FRAME_RATE_GROUP] = "フレームレート",
    [UI_MENU_FPS_LIMIT] = "フレームレート制限",
    [UI_MENU_DKB_FPS_LIMIT_DESC] = "ゲームのフレームレートに上限を設けます。「モニターの更新レート」では、ディスプレイの現在のリフレッシュレートを使います。",
    [UI_MENU_FPS_LIMIT_DESC] = "ゲームが1秒間に描画するフレーム数の上限です。60を超える設定は試験的で、「ゲームの速度を時計に合わせる」が必要です。"
                               "「無制限」は試験的です。",
    [UI_MENU_FPS_30] = "30 FPS", [UI_MENU_FPS_40] = "40 FPS", [UI_MENU_FPS_45] = "45 FPS",
    [UI_MENU_FPS_60] = "60 FPS", [UI_MENU_FPS_90] = "90 FPS", [UI_MENU_FPS_120] = "120 FPS", [UI_MENU_FPS_144] = "144 FPS",
    // the monitor's refresh rate; printf format with the rate in Hz when it is known
    [UI_MENU_FPS_DISPLAY] = "モニターの更新レート", [UI_MENU_FPS_DISPLAY_HZ] = "モニターの更新レート (%.0f Hz)",
    // the monitor's rate divided evenly (frame_rate.c match_hz); printf format with that frame rate when it is known
    [UI_MENU_FPS_MATCH] = "モニターに合わせる", [UI_MENU_FPS_MATCH_HZ] = "モニターに合わせる (%.0f FPS)",
    [UI_MENU_FPS_UNLIMITED] = "無制限",
    [UI_MENU_FPS_NEEDS_REALTIME] = "「高フレームレートを許可」を有効にして再起動してください",
    [UI_MENU_REALTIME] = "ゲームの速度を時計に合わせる",
    [UI_MENU_REALTIME_DESC] = "ゲームを実時間で進めるので、処理の遅いフレームがあってもゲームの速度は落ちません。",
    [UI_MENU_DKB_REALTIME] = "高フレームレートを許可",
    [UI_MENU_DKB_REALTIME_DESC] = "「フレームレート制限」の設定を解放し、60 FPSを超える値も選べるようにします。"
                                  "FPSが変わるとゲーム内のタイミングも合わせて変わります。このモードは試験的です。",
    [UI_MENU_ANTILAG] = "AMD Anti-Lag 2（試験的）",
    [UI_MENU_ANTILAG_DESC] = "AMD GPU向け: 各フレームをできるだけ遅く開始し、入力の遅延を減らします。ドライバーが"
                             "対応している場合のみ表示されます。",
    [UI_MENU_REFLEX] = "NVIDIA Reflex",
    [UI_MENU_REFLEX_DESC] = "NVIDIA GPU向け: 各フレームをできるだけ遅く開始し、入力の遅延を減らします。フレーム"
                            "生成とは併用できません。ドライバーが対応している場合のみ表示されます。",
    [UI_MENU_REFLEX2] = "NVIDIA Reflex 2 (Frame Warp)",
    [UI_MENU_REFLEX2_DESC] = "NVIDIA GPU向け (nvngx_latewarp.dll): 表示の直前に、最新のマウスの回転に合わせて各フレームを補正します。Reflex 1とは同時に使えず、フレーム生成中は使われません。",
    [UI_MENU_REFLEX_ON] = "オン", [UI_MENU_REFLEX_BOOST] = "オン + Boost",
    [UI_MENU_CLOTH_REALTIME] = "布の動きを時計に合わせる",
    [UI_MENU_CLOTH_REALTIME_DESC] = "布や髪の動きも実時間で進めます。",
    [UI_MENU_HIGHFPS_FIX] = "高フレームレート用の修正",
    [UI_MENU_HIGHFPS_FIX_DESC] = "30フレーム/秒を超えると不自然になる物理演算と、60を超えると透けたまま、または見えないままになるオブジェクトを修正します。",
    [UI_MENU_GAME_LANG] = "ゲームの言語", [UI_MENU_GAME_LANG_DESC] = "ゲーム内の文章と音声の言語です。",
    [UI_MENU_GAME_LANG_AUTO] = "自動",
    [UI_MENU_OPERATION_MODE] = "本体モード",
    [UI_MENU_OPERATION_MODE_DESC] = "ゲームが使うSwitchのモードを選びます。「TVモード」はテレビ向けのプロファイルで、「携帯モード」は携帯向けのプロファイルです。",
    [UI_MENU_MODE_DOCKED] = "TVモード", [UI_MENU_MODE_HANDHELD] = "携帯モード",
    [UI_MENU_ASSUME_FOCUS] = "バックグラウンドでも動作する",
    [UI_MENU_ASSUME_FOCUS_DESC] = "別のウィンドウを使っているあいだも、ゲームを動かし続けます。オフにすると、切り替えたときに一時停止します。\n\n"
                                  "読み込み中に一時停止すると、読み込みが完了しなくなることがあります。",

    [UI_MENU_AMIIBO_FOLDER] = "amiiboフォルダー",
    [UI_MENU_AMIIBO_FOLDER_DESC] = "下の一覧に表示する、amiiboフォルダー内のサブフォルダーを選びます。",
    [UI_MENU_AMIIBO_TOP] = "最上位のフォルダー",
    [UI_MENU_AMIIBO] = "リーダーにかざすamiibo",
    [UI_MENU_AMIIBO_DESC] = "ゲームがamiiboのスキャンを求めたときに見つかるamiiboです。ここで選んでから、ゲーム内のamiiboの項目を使うか、"
                            "amiiboを求めるキャラクターに話しかけてください。ゲームが確認するたびにスキャンされます。\n\n"
                            "なし: NFCリーダーがないものとしてゲームに伝えます。",
    [UI_MENU_AMIIBO_NONE] = "なし",
    [UI_MENU_AMIIBO_EMPTY] = "amiiboファイルがまだありません。下のamiiboフォルダーを開いて、ご自身のタグダンプ"
                             "（.binまたはFlipperの.nfc）を入れてください。サブフォルダーに分けてもかまいません。数秒でここに表示されます。",
    [UI_MENU_AMIIBO_OPEN] = "amiiboファイル",
    [UI_MENU_AMIIBO_OPEN_DO] = "フォルダーを開く",
    [UI_MENU_AMIIBO_OPEN_DESC] = "amiiboファイルを読み込むフォルダーを開きます。ここでファイルを追加したり削除したりできます。"
                                 "セットアッププログラムのホーム画面からも、ファイルやフォルダーごとコピーできます。\n\n"
                                 "dkb.iniのamiibo_dirで、別のフォルダーを指定できます。",

    [UI_MENU_VOLUME] = "音量", [UI_MENU_VOLUME_DESC] = "ゲーム全体の音量を調整します。0%にすると消音します。", [UI_MENU_MUSIC_VOLUME] = "音楽の音量", [UI_MENU_MUSIC_VOLUME_DESC] = "上の音量の範囲内で、音楽だけの音量を調整します。0にすると音楽はオフになり、効果音と音声はそのままです。",
    [UI_MENU_AUDIO_CHANNELS] = "音声出力",
    [UI_MENU_AUDIO_CHANNELS_DESC] = "ステレオまたは5.1サラウンドを選びます。「自動」では、既定のオーディオデバイスが6チャンネル以上に対応しているときに5.1を使います。",
    [UI_MENU_CHANNELS_AUTO] = "自動", [UI_MENU_CHANNELS_STEREO] = "ステレオ", [UI_MENU_CHANNELS_51] = "5.1サラウンド",

    [UI_MENU_CONTROLLER] = "コントローラー", [UI_MENU_MOUSE_KEYBOARD] = "マウスとキーボード",
    [UI_MENU_MOTION] = "モーションコントロール", [UI_MENU_MOTION_DESC] = "コントローラーのジャイロセンサーで狙いを定めます。",
    [UI_MENU_GYRO_CALIBRATION] = "ジャイロのずれ補正",
    [UI_MENU_GYRO_CALIBRATION_DESC] = "下の「ジャイロを補正」で測定した、静止時のコントローラーのずれを差し引きます。"
                                      "この設定をオフにしても、測定値は保存されたままです。",
    [UI_MENU_GYRO_CALIBRATE] = "ジャイロを補正",
    [UI_MENU_GYRO_CALIBRATE_DESC] = "ジャイロセンサーの静止時のずれを測定して取り除きます。コントローラーを置くか、"
                                    "2秒間じっと持っていてください。",
    [UI_MENU_GYRO_CALIBRATE_WAIT] = "補正中...",
    [UI_MENU_GYRO_CALIBRATED] = "%s、補正済み",
    [UI_MENU_GYRO_CALIBRATE_FAILED] = "補正に失敗しました",
    [UI_MENU_GYRO_CALIBRATE_MOVED] = "コントローラーが動きました。じっと持って、もう一度お試しください",
    [UI_MENU_GYRO_AUTO_BIAS] = "静止時にジャイロのずれを学習",
    [UI_MENU_GYRO_AUTO_BIAS_DESC] = "コントローラーが机の上などで静止しているときに、ジャイロに残るずれを学習して"
                                    "差し引きます。補正したあとも狙いがゆっくりずれていく場合に使います。"
                                    "手に持っているコントローラーからは学習しません。試験的な機能です。",
    [UI_MENU_RUMBLE_STRENGTH] = "振動の強さ",
    [UI_MENU_RUMBLE_STRENGTH_DESC] = "コントローラーの振動の強さです。",
    [UI_MENU_RUMBLE_CURVE] = "振動カーブ",
    [UI_MENU_RUMBLE_CURVE_DESC] = "値を下げると、小さな振動を感じやすくなります。",
    [UI_MENU_RUMBLE_TRIGGERS] = "トリガーの振動（Xbox）",
    [UI_MENU_RUMBLE_TRIGGERS_DESC] = "対応するXboxコントローラーで、トリガーの振動を有効にします。",
    [UI_MENU_RENHDRUM] = "高精細ハプティクス（RenHDrum）",
    [UI_MENU_RENHDRUM_DESC] = "ゲームのHD振動を、RenHDrumを通じてDualSense、Switch Pro、Xboxコントローラーで再生します。"
                              "「自動」では、RenHDrumのライブラリがゲームと同じ場所にあれば使います（セットアップがダウンロードします）。"
                              "「オフ」では読み込みません。サードパーティ製のSwitch Proコントローラーの動作がおかしいときなどに使ってください。次回の起動時に反映されます。",
    [UI_MENU_RENHDRUM_SPEAKER] = "コントローラースピーカーの音量（DualSense）",
    [UI_MENU_RENHDRUM_SPEAKER_DESC] = "RenHDrumの高精細ハプティクスが使う、DualSenseコントローラーのスピーカーの音量です。"
                                      "0%にすると、ハプティクス振動とアダプティブトリガーはそのままで、コントローラーのスピーカーだけを消音します。",
    [UI_MENU_SWITCH2] = "Switch 2コントローラー（Bluetooth）",
    [UI_MENU_SWITCH2_DESC] = "Joy-Con 2とSwitch 2 Proコントローラーを、Bluetoothで使います（HD振動に対応）。ペアリングするには、"
                             "ゲームを開いた状態でSYNCボタンを長押ししてください。以降は、どのボタンでも再接続できます。"
                             "USBで接続する場合は、この設定なしで動作します。次回の起動時に反映されます。",
    [UI_MENU_PAD_LIBUSB] = "Switch 2コントローラー（USB / libusb）",
    [UI_MENU_PAD_LIBUSB_DESC] = "SDLのlibusbバックエンドを制御します。Steamがなくても、USB接続のSwitch 2コントローラーやニンテンドーゲームキューブコントローラ接続タップを認識できるようにします。"
                                "Windowsでは、「自動」は起動時にすでに接続されている場合にのみ有効にします（一部のXInputコントローラーでのフリーズを避けるためです）。"
                                "「オン」は、抜き差しに対応するため常に有効にします。「オフ」はlibusbを一切読み込みません。次回の起動時に反映されます。",
    [UI_MENU_PAD_LAYOUT] = "ボタン配置",
    [UI_MENU_PAD_LAYOUT_DESC] = "フェイスボタンの物理的な配置を選びます。「自動」では、右のボタンにAと書かれている場合はSwitch配置を使い、"
                                "そうでない場合はA/BとX/Yを入れ替えます。\n\n"
                                "「Switch配置」では、Aが右、Xが上になります。「A/BとX/Yを入れ替え」では、Aが下、"
                                "Xが左になり、文字の表示は通常のままです。\n\n"
                                "「Switch配置 + 文字を入れ替え」では、Switchのボタン位置を保ったまま、再起動後に文字の表示のA/BとX/Yを入れ替えます。"
                                "PlayStationの記号は、起動時の配置に従います。",
    [UI_MENU_PAD_LAYOUT_AUTO] = "自動", [UI_MENU_PAD_LAYOUT_NINTENDO] = "Switch配置",
    [UI_MENU_PAD_LAYOUT_XBOX] = "A/BとX/Yを入れ替え", [UI_MENU_PAD_LAYOUT_XBOX_PROMPTS] = "Switch配置 + 文字を入れ替え",
    [UI_MENU_PAD_LAYOUT_IN_USE] = "使用中: %s",
    [UI_MENU_PAD_LAYOUT_PROMPTS_MISSING] = "ボタン表示用ファイルがありません。セットアップをもう一度実行してください",
    [UI_MENU_PAD_LAYOUT_PROMPTS_RESTART] = "ボタン表示は再起動後に変わります",
    [UI_MENU_DKB_PAD_LAYOUT_RESTART_DETAIL] = "画面上のボタン表示を選んだ配置に合わせるには、ゲームを再起動してください。",
    [UI_MENU_PAD_PROMPTS] = "ボタン表示のスタイル",
    [UI_MENU_DKB_PAD_LAYOUT_DESC] = "「Switch配置」では、Aが右、Xが上になります。"
                                    "「A/BとX/Yを入れ替え」では、Aが下、Xが左になります。操作はすぐに"
                                    "変わります。画面上のボタン表示は、再起動後に更新されます。",
    [UI_MENU_PAD_PROMPTS_DESC] = "画面に表示するボタンのアイコンを選びます。NintendoとXboxは、それぞれの文字を使います。"
                                "PlayStationは記号を使います。「自動」では、起動時にPlayStationコントローラーを検出します。"
                                "どのスタイルも、再起動後に反映されます。",
    [UI_MENU_PAD_PROMPTS_NINTENDO] = "Nintendo", [UI_MENU_PAD_PROMPTS_XBOX] = "Xbox",
    [UI_MENU_PAD_PROMPTS_PLAYSTATION] = "PlayStation",
    [UI_MENU_PAD_PROMPTS_KEYBOARD] = "キーボード",
    [UI_MENU_PAD_PROMPTS_KEYBOARD_SETUP] = "キーボード表示を使うには、セットアップをもう一度実行してください（またはtools/dkb_ps_prompts.py --keyboard）",
    [UI_MENU_STICK_DEADZONE] = "スティックのデッドゾーン",
    [UI_MENU_STICK_DEADZONE_DESC] = "スティックを傾けたときに、どこから入力として認識するかを設定します。キャラクターやカメラが勝手に動くときは、値を上げてください。",
    [UI_MENU_TRIGGER_THRESHOLD] = "トリガーのしきい値",
    [UI_MENU_TRIGGER_THRESHOLD_DESC] = "ZLとZRをどこまで押すと押したとみなすかを設定します。低いほど早く反応します。",
    [UI_MENU_PAD_BACKGROUND] = "バックグラウンドでのコントローラー入力",
    [UI_MENU_PAD_BACKGROUND_DESC] = "オン: 別のウィンドウが手前にあるあいだも、コントローラーで操作できます。\n\n"
                                   "オフ: ゲームのウィンドウが再び手前に来るまで、キーボードと同じようにコントローラーの入力を無視します。"
                                   "ウィンドウが戻ったときに押していたボタンは、離したときに1回押されたものとして扱われます。",
    [UI_MENU_MOUSE_CAMERA] = "マウスで直接カメラを操作",
    [UI_MENU_MOUSE_CAMERA_DESC] = "マウスの動きで、追従カメラを直接回転させます。ほかのカメラモードでは、マウスの動きをスティック入力として扱います。",
    [UI_MENU_MOUSE_SENS] = "マウス感度",
    [UI_MENU_MOUSE_SENS_DESC] = "マウスを動かしたときにカメラが回る量を設定します。",

    [UI_BINDS_HELP_KEYS] = "割り当てをクリックするかEnterキーを押してから、キーまたはマウスボタンを押してください。DeleteキーまたはBackspaceキーで解除します。"
                           "すでに使われているキーは、新しい操作に移ります。",
    [UI_BINDS_HELP_PAD] = "割り当てでAボタンを押してから、コントローラーのボタンを押してください。Xボタンで解除します。すでに使われているボタンは"
                          "入れ替わります。左スティックで移動し、右スティックでカメラを操作します。",
    [UI_BINDS_COL_KEY1] = "メイン", [UI_BINDS_COL_KEY2] = "サブ",
    [UI_BINDS_GROUP_BUTTONS] = "ボタン", [UI_BINDS_GROUP_MOVE] = "移動", [UI_BINDS_GROUP_CAMERA] = "カメラ",
    [UI_BINDS_PRESS_KEY] = "%sに割り当てるキーまたはマウスボタンを押してください",
    [UI_BINDS_PRESS_PAD] = "%sに割り当てるコントローラーのボタンを押してください",
    [UI_BINDS_CANCEL_HINT] = "Escキーでキャンセル、または%d秒待つ",
    [UI_BINDS_TAKEN] = "%sを%sから割り当て直しました", [UI_BINDS_SWAPPED] = "%sと%sを入れ替えました",
    [UI_BINDS_SET] = "割り当てセット", [UI_BINDS_SET_PLAY] = "プレイ", [UI_BINDS_SET_MAP] = "マップ",
    [UI_BINDS_SET_DESC] = "「プレイ」は通常のセットです。「マップ」は、3Dマップ画面を開いているあいだだけ使われる、もう1つのセットです。",
    [UI_BINDS_HELP_MAP] = "これらは、マップを開いているあいだだけ使われます。「プレイと同じ」のままの行は、プレイ用の割り当てを使います。"
                          "DeleteキーまたはBackspaceキーで、その行を「プレイと同じ」に戻せます。マップの行に割り当てたキーは、そこにある別の行から取り除かれます。",
    [UI_BINDS_SAME] = "プレイと同じ",
    [UI_BINDS_RESET] = "すべての割り当てをリセット",
    [UI_BINDS_RESET_DESC] = "キーとコントローラーのボタンを初期設定に戻します。上のボタン配置が再び適用されます。割り当てを変えたコントローラーのボタンは、このリセットを行うまでそのままです。",
    [UI_BIND_A] = "A", [UI_BIND_B] = "B", [UI_BIND_X] = "X", [UI_BIND_Y] = "Y",
    [UI_BIND_LCLICK] = "左スティック押し込み", [UI_BIND_RCLICK] = "右スティック押し込み", [UI_BIND_L] = "L",
    [UI_BIND_R] = "R", [UI_BIND_ZL] = "ZL", [UI_BIND_ZR] = "ZR", [UI_BIND_PLUS] = "+", [UI_BIND_MINUS] = "-",
    [UI_BIND_LEFT] = "十字キー左", [UI_BIND_UP] = "十字キー上", [UI_BIND_RIGHT] = "十字キー右",
    [UI_BIND_DOWN] = "十字キー下",
    [UI_BIND_LSTICK_LEFT] = "左へ移動", [UI_BIND_LSTICK_UP] = "前へ移動", [UI_BIND_LSTICK_RIGHT] = "右へ移動",
    [UI_BIND_LSTICK_DOWN] = "後ろへ移動",
    [UI_BIND_RSTICK_LEFT] = "カメラ左", [UI_BIND_RSTICK_UP] = "カメラ上", [UI_BIND_RSTICK_RIGHT] = "カメラ右",
    [UI_BIND_RSTICK_DOWN] = "カメラ下",
    [UI_BIND_DESC_A] = "調べる、拾う、話す。", [UI_BIND_DESC_B] = "ダッシュ、キャンセル、戻る。",
    [UI_BIND_DESC_X] = "ジャンプ。", [UI_BIND_DESC_Y] = "攻撃。", [UI_BIND_DESC_LCLICK] = "しゃがむ。",
    [UI_BIND_DESC_RCLICK] = "一人称視点。", [UI_BIND_DESC_L] = "アビリティ。",
    [UI_BIND_DESC_R] = "武器を投げる。", [UI_BIND_DESC_ZL] = "盾、ロックオン。", [UI_BIND_DESC_ZR] = "弓。",
    [UI_BIND_DESC_PLUS] = "メニュー、持ち物。", [UI_BIND_DESC_MINUS] = "マップ。",
    [UI_BIND_DESC_DPAD] = "クイック選択。",
    [UI_BIND_DESC_MOVE] = "左スティックと同じように、DKを動かします。コントローラーの左スティックも常に使えます。",
    [UI_BIND_DESC_CAMERA] = "右スティックと同じように、カメラを動かします。マウスとコントローラーの右スティックも常に"
                            "使えます。",
    [UI_DKB_BIND_A] = "ジャンプ。メニューでは決定します。",
    [UI_DKB_BIND_B] = "下にパンチ。メニューでは戻ります。",
    [UI_DKB_BIND_X] = "上にパンチ。",
    [UI_DKB_BIND_Y] = "前にパンチ、または持っているカタマリを振る。",
    [UI_DKB_BIND_LCLICK] = "バナンザのコントロール設定で割り当てた、左スティック押し込みの操作を行います。",
    [UI_DKB_BIND_RCLICK] = "バナンザのコントロール設定で割り当てた、右スティック押し込みの操作を行います。",
    [UI_DKB_BIND_L] = "長押しで口笛を吹き、目的地へのルートを表示します。",
    [UI_DKB_BIND_R] = "ハンドスラップで、近くのアイテムを集め、隠れたものを見つけます。",
    [UI_DKB_BIND_ZL] = "前転、またはカタマリを持っているときはターフサーフ。",
    [UI_DKB_BIND_ZR] = "地形のカタマリをつかむ、または持っているカタマリを投げる。",
    [UI_DKB_BIND_PLUS] = "ポーズメニューを開く。",
    [UI_DKB_BIND_MINUS] = "マップを開く。",
    [UI_DKB_BIND_LEFT] = "解放済みのバナンザ変身を、前のものに切り替える。",
    [UI_DKB_BIND_UP] = "スキルメニューを開く。",
    [UI_DKB_BIND_RIGHT] = "解放済みのバナンザ変身を、次のものに切り替える。",
    [UI_DKB_BIND_DOWN] = "使えるときに、フォトモードを開く。",
    [UI_DKB_BIND_MOVE] = "ドンキーコングをこの方向に動かします。",
    [UI_DKB_BIND_CAMERA] = "カメラをこの方向に回します。",
    [UI_KEY_SPACE] = "スペース", [UI_KEY_TAB] = "Tab", [UI_KEY_LSHIFT] = "左Shift", [UI_KEY_LCTRL] = "左Ctrl",
    [UI_KEY_UP] = "上矢印", [UI_KEY_DOWN] = "下矢印", [UI_KEY_LEFT] = "左矢印",
    [UI_KEY_RIGHT] = "右矢印",
    [UI_KEY_MOUSE_L] = "マウス左", [UI_KEY_MOUSE_R] = "マウス右", [UI_KEY_MOUSE_M] = "マウス中",
    [UI_KEY_MOUSE_X1] = "マウス4", [UI_KEY_MOUSE_X2] = "マウス5",
    [UI_KEY_ENTER] = "Enter", [UI_KEY_BACKSPACE] = "Backspace", [UI_KEY_RSHIFT] = "右Shift",
    [UI_KEY_RCTRL] = "右Ctrl", [UI_KEY_LALT] = "Alt", [UI_KEY_CAPSLOCK] = "Caps Lock", [UI_KEY_INSERT] = "Insert",
    [UI_KEY_DELETE] = "Delete", [UI_KEY_HOME] = "Home", [UI_KEY_END] = "End", [UI_KEY_PAGEUP] = "Page Up",
    [UI_KEY_PAGEDOWN] = "Page Down", [UI_KEY_NUM_FMT] = "テンキー %s",
    [UI_KEY_WHEEL_UP] = "ホイール上", [UI_KEY_WHEEL_DOWN] = "ホイール下",
    [UI_PAD_SOUTH] = "下ボタン", [UI_PAD_EAST] = "右ボタン", [UI_PAD_WEST] = "左ボタン",
    [UI_PAD_NORTH] = "上ボタン", [UI_PAD_LSTICK] = "左スティック", [UI_PAD_RSTICK] = "右スティック",
    [UI_PAD_L] = "左バンパー", [UI_PAD_R] = "右バンパー", [UI_PAD_START] = "スタート", [UI_PAD_BACK] = "バック",
    [UI_PAD_DPAD_LEFT] = "十字キー左", [UI_PAD_DPAD_UP] = "十字キー上", [UI_PAD_DPAD_RIGHT] = "十字キー右",
    [UI_PAD_DPAD_DOWN] = "十字キー下", [UI_PAD_ZL] = "左トリガー", [UI_PAD_ZR] = "右トリガー",
    [UI_PAD_LPADDLE1] = "左背面ボタン", [UI_PAD_RPADDLE1] = "右背面ボタン",
    [UI_PAD_LPADDLE2] = "左背面ボタン2", [UI_PAD_RPADDLE2] = "右背面ボタン2", [UI_PAD_TOUCHPAD] = "タッチパッド",
    [UI_PAD_CROSS] = "×", [UI_PAD_CIRCLE] = "○", [UI_PAD_SQUARE] = "□", [UI_PAD_TRIANGLE] = "△",

    [UI_MENU_MENU_LANG] = "設定の言語", [UI_MENU_MENU_LANG_DESC] = "設定メニューとパフォーマンスオーバーレイの言語を設定します。「システムの設定」では、"
                             "メニューが対応していればシステムの言語に従い、対応していなければ英語になります。",
    [UI_MENU_MENU_LANG_AUTO] = "システムの設定",
    [UI_MENU_THEME] = "メニューのテーマ", [UI_MENU_THEME_DK] = "ドンキーコング", [UI_MENU_THEME_CLASSIC] = "クラシック",
    [UI_MENU_THEME_DESC] = "ドンキーコングのテーマか、緑と金のクラシックなテーマを選びます。",
    [UI_MENU_HINT] = "起動時のヒント", [UI_MENU_HINT_TEXT] = "F1または-+ボタン: 設定とゲーム終了",
    [UI_MENU_STALE_BUILD] = "このゲームは%sでビルドされていますが、セットアップは%sです。ゲームを更新するには、セットアップをもう一度実行してください。",
    [UI_MENU_HINT_DESC] = "ゲームの起動時に、設定メニューの開き方を数秒間表示します。",

    [UI_MENU_ADV_WARNING] = "これらの設定は、テストやトラブルシューティング用です。理由がわかっている場合にのみ変更してください。",
    [UI_MENU_GROUP_SCHED] = "スケジューリング", [UI_MENU_GROUP_SHADERS] = "シェーダーとパイプライン",
    [UI_MENU_GROUP_TEXMEM] = "テクスチャとメモリ", [UI_MENU_GROUP_FIXES] = "描画の修正",
    [UI_MENU_GROUP_VULKAN] = "Vulkan", [UI_MENU_GROUP_DIAG] = "診断",
    [UI_MENU_ASYNC_PREEMPT] = "仮想コアのプリエンプション",
    [UI_MENU_ASYNC_PREEMPT_DESC] = "同じ仮想コア上で、ゲームのスレッドが別のスレッドに割り込めるようにします。",
    [UI_MENU_PREEMPT_OFF] = "オフ", [UI_MENU_PREEMPT_ON] = "オン", [UI_MENU_PREEMPT_INHERIT] = "継承のみ",
    [UI_MENU_REPLAY_ASYNC] = "GPUフレーム準備を専用スレッドで実行",
    [UI_MENU_REPLAY_ASYNC_DESC] = "GPU向けのフレーム準備を、ゲームスレッドではなく別のスレッドで行います。遅延が最大で1フレーム増えます。",
    [UI_MENU_REPLAY_THREADS] = "大きなレンダーパスを記録するスレッド数",
    [UI_MENU_REPLAY_THREADS_DESC] = "大きなレンダーパスの描画を、このスレッド数で同時に記録します。「自動」では、論理プロセッサーが12個以上なら6スレッド、6～11個なら4スレッドを使います"
                                    "（AMDでは、測定を行った専用カードで、プロプライエタリドライバーまたはRADVの場合のみ）。「オフ」では1スレッドで記録します。コア数の多いCPUで、負荷の高い場面が速くなります。",
    [UI_MENU_TIMER_1MS] = "Windowsの1msタイマー",
    [UI_MENU_TIMER_1MS_DESC] = "システムタイマーの分解能を1msに上げ、フレーム間隔を安定させます。",
    [UI_MENU_PIPE_WAIT] = "待機中の描画の処理",
    [UI_MENU_PIPE_WAIT_DESC] = "「初期設定」では、待機中の描画用に専用ワーカーを確保する現在のスケジューリングを使います。「旧方式（描画）」では、以前のスケジューリングを使います。",
    [UI_MENU_PIPE_WAIT_DEFAULT] = "初期設定", [UI_MENU_PIPE_WAIT_DRAW] = "旧方式（描画）",
    [UI_MENU_PIPE_SKIP] = "パイプライン構築中にスキップする描画",
    [UI_MENU_PIPE_SKIP_DESC] = "パイプラインの完成を待たずに破棄する描画を選びます。",
    [UI_MENU_PIPE_SKIP_STRICT] = "厳格", [UI_MENU_PIPE_SKIP_ANY] = "すべて",
    [UI_MENU_PIPE_SKIP_FULLSCREEN] = "フルスクリーンパス",
    [UI_MENU_LIB_PREBUILD] = "ステージライブラリの事前構築",
    [UI_MENU_LIB_PREBUILD_DESC] = "シェーダーステージのライブラリを、バックグラウンドで事前に構築します。",
    [UI_MENU_LIB_PREBUILD_THREADS] = "ステージライブラリ事前構築のスレッド数",
    [UI_MENU_LIB_PREBUILD_THREADS_DESC] = "事前構築に使うスレッド数です。「自動」では、CPUに合わせて数を選びます。",
    [UI_MENU_PIPE_PREBUILD] = "パイプラインの事前構築",
    [UI_MENU_PIPE_PREBUILD_DESC] = "既知のパイプラインを事前に構築します。",
    [UI_MENU_PREWARM_XLATE] = "トランスレーターの事前ウォームアップ",
    [UI_MENU_PREWARM_XLATE_DESC] = "起動時に既知のシェーダーを変換するスレッド数です。「自動」では、CPUスレッド数の半分（最大16）を使います。",
    [UI_MENU_GPL] = "グラフィックスパイプラインライブラリ",
    [UI_MENU_GPL_DESC] = "Vulkanのパイプラインライブラリ拡張機能を使います。ドライバーの動作がおかしいときはオフにしてください。",
    [UI_MENU_ASTC] = "ASTCテクスチャのデコード", [UI_MENU_ASTC_DESC] = "圧縮されたASTCテクスチャをどこでデコードするかを選びます。",
    [UI_MENU_ASTC_AUTO] = "自動", [UI_MENU_ASTC_GPU] = "GPUシェーダー", [UI_MENU_ASTC_NATIVE] = "ネイティブ",
    [UI_MENU_ASTC_CPU] = "CPU",
    [UI_MENU_MEMORY] = "GPUメモリモード", [UI_MENU_MEMORY_DESC] = "ゲームメモリをGPUと共有する方法です。",
    [UI_MENU_MEMORY_AUTO] = "自動", [UI_MENU_MEMORY_IMPORT] = "インポート", [UI_MENU_MEMORY_MIRROR] = "ミラー",
    [UI_MENU_MEMORY_VERIFY] = "検証",
    [UI_MENU_TEX_ALIAS] = "テクスチャのエイリアス", [UI_MENU_TEX_ALIAS_DESC] = "使用中のテクスチャのメモリ上に新しいテクスチャを作ると、空ではなく、そのテクスチャの内容を引き継いで始まります。",
    [UI_MENU_TEX_VRAM_PRESSURE] = "テクスチャメモリの上限", [UI_MENU_TEX_VRAM_PRESSURE_DESC] = "ビデオメモリの使用率がこの割合を超えると、ゲームが解放したテクスチャを破棄します（再び使うときにストレージから読み込まれます）。0にすると保持します。",
    [UI_MENU_ASTC_BC] = "ASTCをBC3に圧縮", [UI_MENU_ASTC_BC_DESC] = "GPUデコーダーを使う場合: デコードしたASTCテクスチャをBC3に再エンコードし、ビデオメモリを4分の1にします。4 GB以下のGPU向けです。テクスチャは少しブロックノイズが目立ちます。",
    [UI_MENU_LOD_GUARD] = "LODガード", [UI_MENU_LOD_GUARD_DESC] = "ゲームがLOD（詳細度）データの書き換えを終えるのを、GPUが読み込む前に待つことで、オブジェクトが誤った位置で点滅したり、遠景が一瞬平らに見えたりするのを防ぎます。",
    [UI_MENU_FIX_C0] = "定数バッファの修正",
    [UI_MENU_FIX_C0_DESC] = "ドライバーが予約している定数バンクc0（ストレージサイズ、ディスパッチサイズ、ポイントサイズ、ベースインスタンス）を、0を読む代わりに埋めます。",
    [UI_MENU_FIX_ZERO] = "新しいGPUメモリをゼロで埋める",
    [UI_MENU_FIX_ZERO_DESC] = "Switchのメモリと同じように、新しいGPUメモリプールをゼロで埋めた状態から始めます。",
    [UI_MENU_LIST_RESTART] = "リストでのプリミティブリスタート",
    [UI_MENU_LIST_RESTART_DESC] = "Switchと同じように、ゲームのプリミティブリスタートを三角形リストの描画に適用します。無効だと、リスタート用のインデックスが頂点として描画され、"
                                  "マップなどで細長く伸びた三角形が出ます。primitiveTopologyListRestartに対応したGPUが必要です。",
    [UI_MENU_BIND_SKIP] = "重複するバインドをスキップ",
    [UI_MENU_BIND_SKIP_DESC] = "最適化: 変更のないバインドをスキップします。",
    [UI_MENU_SHADER_MEMO] = "シェーダーメモ", [UI_MENU_SHADER_MEMO_DESC] = "最適化: シェーダーの検索結果を記憶します。",
    [UI_MENU_PIPE_MEMO] = "パイプラインメモ", [UI_MENU_PIPE_MEMO_DESC] = "最適化: ステートが同じ場合に、直前の描画のパイプラインを再利用します。",
    [UI_MENU_TEX_MEMO] = "テクスチャバインドメモ", [UI_MENU_TEX_MEMO_DESC] = "最適化: 描画間でテクスチャディスクリプターを記憶します。",
    [UI_MENU_DESC_TEMPLATE] = "ディスクリプターテンプレート",
    [UI_MENU_DESC_TEMPLATE_DESC] = "最適化: ディスクリプターをまとめて更新します。",
    [UI_MENU_PUSH_SKIP] = "重複するプッシュ定数をスキップ",
    [UI_MENU_PUSH_SKIP_DESC] = "最適化: 変更のないプッシュ定数をスキップします。",
    [UI_MENU_SPLIT_DRAWS] = "GPUへの早期送信",
    [UI_MENU_SPLIT_DRAWS_DESC] = "パスの合間にN回の描画ごとにGPUの処理を分割して送信し、GPUがより早く動き始めるようにします。0でオフになります。",
    [UI_MENU_VK_VALIDATION] = "検証レイヤー",
    [UI_MENU_VK_VALIDATION_DESC] = "すべてのVulkan呼び出しを検査するため、ゲームがかなり遅くなります。",
    [UI_MENU_VK_VALIDATION_MISSING] = "検証レイヤーがインストールされていません。",
    [UI_MENU_VK_DYN_VERTEX] = "動的頂点ステート",
    [UI_MENU_VK_DYN_VERTEX_DESC] = "動的頂点入力を強制的にオンまたはオフにします。初期値はGPUによって異なります。",
    [UI_MENU_VK_DYN_A2C] = "動的アルファトゥカバレッジ",
    [UI_MENU_VK_DYN_A2C_DESC] = "動的アルファトゥカバレッジを強制的にオンまたはオフにします。初期値: RDNA 2以前向けのAMDドライバーでは、"
                                "有効にするとキャラクターが黒く描画されるためオフ、それ以外ではオンです。",
    [UI_MENU_VK_SUBGROUP_PIN] = "サブグループサイズを固定", [UI_MENU_VK_SUBGROUP_PIN_DESC] = "シェーダーのサブグループサイズを固定します。",
    [UI_MENU_TRACE] = "パフォーマンスログ", [UI_MENU_TRACE_DESC] = "フレームのタイミングをファイルに書き出します。",
    [UI_MENU_FLIGHT] = "フライトレコーダー",
    [UI_MENU_FLIGHT_DESC] = "短い履歴を保持し、フレームがフリーズしたときに保存します。",
    [UI_MENU_FLIGHT_SPIKE_MS] = "フリーズのしきい値 (ms)",
    [UI_MENU_FLIGHT_SPIKE_MS_DESC] = "フリーズとみなすフレーム時間です。",
    [UI_MENU_INPUT_RECORD] = "入力の記録",
    [UI_MENU_INPUT_RECORD_DESC] = "不具合報告用に、入力内容をファイルに書き出します。",
    [UI_MENU_OPEN_LOG] = "ログフォルダーを開く", [UI_MENU_OPEN_LOG_DESC] = "ログファイルのあるフォルダーを表示します。",
    [UI_MENU_COPY_INFO] = "システム情報をコピー",
    [UI_MENU_COPY_INFO_DESC] = "GPU、ドライバー、CPU、RAM、変更した設定をクリップボードにコピーします。",
    [UI_MENU_SAVE_REPORT] = "不具合報告を保存",
    [UI_MENU_SAVE_REPORT_DESC] = "システム情報、ログ、設定をまとめたzipを、dkb.exeと同じ場所のreportsフォルダーに書き出して表示します。GitHubのissueに添付してください。",
    [UI_MENU_SAVE_REPORT_DONE] = "保存しました",
    [UI_MENU_COPY_INFO_DONE] = "コピーしました", [UI_MENU_ACTION_FAILED] = "失敗しました",
    [UI_MENU_RESET] = "すべての設定を初期化", [UI_MENU_RESET_DESC] = "すべてのタブに適用されます。",
    [UI_MENU_RESET_CONFIRM] = "すべての設定を初期値に戻しますか？", [UI_MENU_RESET_YES] = "初期化する",
    [UI_MENU_RESET_NO] = "キャンセル",
    [UI_MENU_TAB_MODS] = "Mod",
    [UI_MENU_MODS_NOTE] = "変更は次回の起動時に反映されます。Modをクリックするか、Aボタンを押すと、オン/オフを切り替えられます。左右キーで順番を変更でき、"
                          "同じファイルを2つのModが使う場合は、先頭のModが優先されます。",
    [UI_MENU_MODS_EMPTY] = "Modはまだありません。dkb.exeと同じ場所にあるmodsフォルダー（下の「modsフォルダーを開く」）に、Modごとに専用のフォルダーを作って入れ、ゲームを再起動してください。docs/mods.mdも参照してください。",
    [UI_MENU_MODS_OFF] = "Modは無効です (DKB_ROMFS_MODS=0)。",
    [UI_MENU_MODS_OPEN] = "modsフォルダーを開く",
    [UI_MENU_MODS_OPEN_DESC] = "dkb.exeと同じ場所にあるmodsフォルダーを表示します。ない場合は作成します。",
    [UI_MENU_MODS_LOOSE] = "個別のファイル",
    [UI_MENU_MODS_BY] = "作者: %s", [UI_MENU_MODS_FILES] = "%u個のファイル",
    [UI_MENU_MODS_OVERRIDDEN] = "%u個が上位のModに上書きされています",
    [UI_MENU_MODS_PATCHES] = "コードパッチにはセットアップが必要です",
    [UI_MENU_MODS_DETAIL] = "置き換え %u、追加 %u。フォルダー: %s（%sレイアウト）。",
    [UI_MENU_TAB_DEBUG] = "デバッグ",
    [UI_MENU_DBG_NOTE] = "テストと不具合報告用です。dkb.iniでdebug_menuがオン（またはDKB_DEBUG_MENU=1）のため表示されています。ここのスイッチを変更すると、ゲームが遅くなったり不安定になったりすることがあります。",
    [UI_MENU_DBG_GROUP_LIVE] = "リアルタイムの数値",
    [UI_MENU_DBG_GROUP_SWITCHES] = "デバッグスイッチ",
    [UI_MENU_DBG_GROUP_ACTIONS] = "レポート",
    [UI_MENU_DBG_FPS] = "フレームレート",
    [UI_MENU_DBG_FRAME] = "フレームタイム",
    [UI_MENU_DBG_REPLAY] = "リプレイ時間",
    [UI_MENU_DBG_DRAWS] = "フレームあたりの描画数",
    [UI_MENU_DBG_PIPES_BUILT] = "構築したパイプライン",
    [UI_MENU_DBG_PIPES_QUEUED] = "待機中のパイプライン",
    [UI_MENU_DBG_PIPES_DESC] = "このセッションでタブを最初に開いてから構築したグラフィックスパイプラインの数です（カウンターは、このタブまたはフルオーバーレイの表示中に動きます）。",
    [UI_MENU_DBG_COUNTER_DESC] = "読み取り専用です。このタブを開いているあいだ更新されます。",
    [UI_MENU_DBG_STALLS] = "ストール",
    [UI_MENU_DBG_STALLS_DESC] = "ストールダンプ時間のあいだ、フレームが1つも表示されなかったことをストール監視が検出した回数です。それぞれのダンプがログに残ります。",
    [UI_MENU_DBG_PROFILE] = "デバイスプロファイル",
    [UI_MENU_DBG_MODS] = "有効なMod",
    [UI_MENU_DBG_BUILD] = "ゲームのバージョン",
    [UI_MENU_DBG_FIX_VS_FAULT] = "ライトクアッドのスキップ",
    [UI_MENU_DBG_FIX_VS_FAULT_ALL] = "すべてのGPU",
    [UI_MENU_DBG_FIX_VS_FAULT_DESC] = "雪の世界の降下中にNVIDIA GPUで障害を起こす頂点ステージを、スキップします（docs/dkb-testing.md）。「すべてのGPU」では、AMDのデバイス消失を比較するため、どのGPUでもスキップします。",
    [UI_MENU_DBG_STALL_DUMP] = "ストールダンプ時間",
    [UI_MENU_DBG_STALL_DUMP_DESC] = "フレームが表示されないまま、この秒数が過ぎると、スケジューラーのダンプをログに書き出します。0でオフになります。",

    [UI_MENU_OV_FPS] = "%.0f FPS", [UI_MENU_OV_FPS_FG] = "%.0f (%.0f) FG", [UI_MENU_OV_FRAME_MS] = "%.1f ms", [UI_MENU_OV_GAME_PCT] = "ゲーム %.0f%%",
    [UI_MENU_OV_MAX_MS] = "最大 %.1f ms",
    [UI_MENU_OV_GPU] = "GPU", [UI_MENU_OV_CPU] = "CPU", [UI_MENU_OV_RAM] = "RAM", [UI_MENU_OV_VRAM] = "VRAM",
    [UI_MENU_OV_TEMP] = "温度", [UI_MENU_OV_POWER] = "電力", [UI_MENU_OV_CLOCK] = "クロック",
    [UI_MENU_OV_NONE] = "-",
    [UI_MENU_OV_REPLAY] = "GPUフレーム準備", [UI_MENU_OV_GPU_TIME] = "フレームあたりのGPU使用時間",
    [UI_MENU_OV_PIPE_WAIT] = "パイプライン待ち",
    [UI_MENU_OV_SHADER_WAIT] = "シェーダー待ち", [UI_MENU_OV_TEX_UPLOADS] = "テクスチャのアップロード",
    [UI_MENU_OV_PART_GAME] = "ゲーム", [UI_MENU_OV_PART_TEX] = "テクスチャ待ち", [UI_MENU_OV_PART_FENCE] = "GPU待ち",
    [UI_MENU_OV_PART_PRESENT] = "表示待ち", [UI_MENU_OV_PART_PACE] = "フレーム制限",
    [UI_MENU_OV_FMT_PCT] = "%.0f%%", [UI_MENU_OV_FMT_TEMP] = "%.0f °C", [UI_MENU_OV_FMT_POWER] = "%.0f W",
    [UI_MENU_OV_FMT_MHZ] = "%.0f MHz", [UI_MENU_OV_FMT_GB] = "%.1f GB", [UI_MENU_OV_FMT_GB_OF] = "/ %.1f GB",
    [UI_MENU_OV_GAME_GB] = "ゲーム %.1f GB", [UI_MENU_OV_FMT_MS] = "%.2f ms", [UI_MENU_OV_PER_FRAME] = "1フレームあたり %.1f",
    [UI_MENU_OV_WINDOW] = "ウィンドウ", [UI_MENU_OV_OUTPUT] = "ゲーム映像", [UI_MENU_OV_SCENE] = "3Dシーン",
    [UI_MENU_OV_SCALING] = "スケーリング", [UI_MENU_OV_LIMIT] = "フレーム制限", [UI_MENU_OV_PRESENT] = "表示方式",
    [UI_MENU_OV_GAME_TIMING] = "ゲームのタイミング",
    [UI_MENU_OV_FMT_SIZE] = "%ux%u", [UI_MENU_OV_FMT_SCENE] = "%ux%u, %.0f%%",
    [UI_MENU_OV_FMT_UPSCALE] = "%ux%u -> %ux%u",
    [UI_MENU_OV_NO_UPSCALER] = "アップスケーラーなし",
    [UI_MENU_OV_FMT_SHARP] = "%s、シャープネス %d%%", [UI_MENU_OV_SCALE_NONE] = "なし (1:1)",
    [UI_MENU_OV_SCALE_BILINEAR] = "バイリニア",
};

// French menu text.
static const char *const text_fr[UI_TEXT_COUNT] = {
    [UI_MENU_SPLASH_STARTING] = "DÉMARRAGE", [UI_MENU_SPLASH_SHADERS] = "PRÉPARATION DES SHADERS",
    [UI_MENU_SPLASH_PIPELINES] = "CRÉATION DES PIPELINES", [UI_MENU_SPLASH_GAME] = "LANCEMENT DU JEU",
    [UI_MENU_SPLASH_COUNT_SHADERS] = "%s shaders sur %s", [UI_MENU_SPLASH_COUNT_PIPELINES] = "%s pipelines sur %s",
    [UI_MENU_SPLASH_LEFT_SECONDS] = "environ %d s restantes pour cette étape",
    [UI_MENU_SPLASH_LEFT_MINUTES] = "environ %d min restantes pour cette étape",
    [UI_MENU_SPLASH_VERSION] = "v%s  \xc2\xb7  jeu %s",
    [UI_MENU_SPLASH_TIP_FULLSCREEN] = "F11 permet de basculer entre le mode fenêtré et le plein écran.",
    [UI_MENU_SPLASH_TIP_SETTINGS] = "En jeu, F1 ou Échap ouvre les paramètres, tout comme le bouton Home d'une manette.",
    [UI_MENU_SPLASH_TIP_OVERLAY] = "En jeu, F10 affiche l'incrustation de performances.",
    [UI_MENU_SPLASH_TIP_GRAPHICS] = "L'upscaler et le HDR se trouvent dans l'onglet Graphismes des paramètres.",
    [UI_MENU_SPLASH_TIP_FRAME_RATE] = "La limite d'images par seconde et la génération d'images se trouvent dans l'onglet Affichage des paramètres.",
    [UI_MENU_SPLASH_TIP_REMAP] = "Les boutons et les touches se réassignent dans l'onglet Commandes des paramètres.",
    [UI_MENU_SPLASH_TIP_KEPT] = "Ce qui est préparé maintenant est conservé : les prochains lancements seront plus rapides.",
    [UI_MENU_SPLASH_TIP_TABS] = "Dans les paramètres, Q et E permettent de changer d'onglet.",
    [UI_MENU_PAD_DEVICE] = "Manette utilisée", [UI_MENU_PAD_DEVICE_AUTO_FMT] = "Auto : %s",
    [UI_MENU_PAD_DEVICE_DESC] = "Choisissez la manette à utiliser. Les changements sont immédiats.\n\n"
        "Si le mode coop est désactivé, une manette nouvellement connectée peut prendre le contrôle du joueur 1. Si la manette active se déconnecte, une autre manette disponible la remplace.\n\n"
        "Les choix manuels s'appliquent immédiatement. Le mode solo et le mode coop enregistrent des assignations distinctes pour le joueur 1. "
        "Auto démarre avec une manette disponible.\n\n"
        "Le clavier et la souris restent utilisables.",
    [UI_MENU_COOP] = "Coop",
    [UI_MENU_COOP_DESC] = "Activé : une deuxième manette connectée peut jouer en tant que joueur 2.\n\n"
        "Désactivé : une manette nouvellement connectée peut prendre le contrôle du joueur 1. Reconnectez une manette déjà connectée ou sélectionnez-la dans « Manette utilisée ».",
    [UI_MENU_PAD2_DEVICE] = "Manette du joueur 2",
    [UI_MENU_PAD2_DEVICE_DESC] = "Auto utilise une manette disponible. Une assignation manuelle réserve cette manette au joueur 2 "
        "lorsqu'une autre manette peut jouer en tant que joueur 1. Le joueur 1 est prioritaire si les deux assignations désignent la même manette.",
    [UI_MENU_PAD2_NEEDS_COOP] = "Nécessite le mode coop",
    [UI_MENU_PAD_SHORTCUTS] = "Raccourcis de la manette",
    [UI_MENU_PAD_SHORTCUTS_DESC] = "Activé : Plus + Moins ou Guide/Home ouvre les paramètres, L3 + R3 change le mode de l'incrustation de performances.\n\nDésactivé : la manette n'a aucun raccourci et chaque bouton est transmis au jeu (utile sur Steam Deck, dont les propres raccourcis utilisent ces boutons). La touche F1 du clavier ouvre toujours les paramètres.",
    [UI_MENU_PAD_FULLSCREEN_HOLD] = "Raccourci plein écran (maintien)",
    [UI_MENU_PAD_FULLSCREEN_HOLD_DESC] = "Désactivé : Plus + Moins ouvre ou ferme les paramètres.\n\nActivé : maintenez Plus + Moins pendant 0,5 seconde pour basculer en plein écran.\n\nGuide/Home et la touche F1 du clavier restent disponibles dans les deux modes.",
    [UI_MENU_SHORTCUT_SETTINGS_COMBO_DESC] = "Appuyez en même temps sur les deux assignations Plus et Moins affichées pour ouvrir ou fermer les paramètres.\n\nCe raccourci suit les assignations actuelles des boutons.\n\nÉquivalent clavier : F1.",
    [UI_MENU_SHORTCUTS] = "Raccourcis",
    [UI_MENU_SHORTCUT_READONLY] = "Raccourcis en lecture seule",
    [UI_MENU_SHORTCUT_SETTINGS] = "Ouvrir le menu des paramètres",
    [UI_MENU_SHORTCUT_SETTINGS_DESC] = "Appuyez sur le bouton Guide ou Home pour ouvrir ou fermer les paramètres.\n\nÉquivalent clavier : F1.\n\nLe client ou le système d'exploitation doit transmettre ce bouton au jeu.",
    [UI_MENU_SHORTCUT_FULLSCREEN] = "Basculer en plein écran",
    [UI_MENU_SHORTCUT_FULLSCREEN_DESC] = "Maintenez en même temps les deux boutons affichés pendant 0,5 seconde pour basculer en plein écran.\n\nRelâchez les deux avant de recommencer.\n\nÉquivalent clavier : F11.",
    [UI_MENU_SHORTCUT_PERFORMANCE] = "Basculer les données de performances",
    [UI_MENU_SHORTCUT_PERFORMANCE_DESC] = "Appuyez en même temps sur les deux assignations de clic des sticks pour parcourir les données de performances : Désactivé, FPS, Complet, puis Détail.\n\nCe raccourci suit les assignations actuelles du clic des sticks.\n\nÉquivalent clavier : F10.",
    [UI_MENU_PAD_CONNECTED] = "Connectée",
    [UI_MENU_PAD_WAITING] = "Connectez une manette pour reprendre",
    [UI_MENU_PAD_NONE] = "Aucune manette connectée",
    [UI_MENU_PAD_SAVED] = "Manette enregistrée",
    SWKBD("Saisie de texte", "Entrez un nom", "Cheval", "OK", "Annuler", "Manette : A = OK, B = Annuler"),

    [UI_MENU_TITLE] = "Paramètres",
    [UI_MENU_TAB_DISPLAY] = "Affichage", [UI_MENU_TAB_GRAPHICS] = "Graphismes",
    [UI_MENU_TAB_GAME] = "Jeu", [UI_MENU_TAB_SOUND] = "Son",
    [UI_MENU_TAB_CONTROLS] = "Commandes", [UI_MENU_TAB_MENU] = "Menu", [UI_MENU_TAB_ADVANCED] = "Avancé",
    [UI_MENU_TAB_AMIIBO] = "Amiibo",
    [UI_MENU_CONTINUE] = "Continuer", [UI_MENU_QUIT] = "Quitter le jeu",
    [UI_MENU_ON] = "Activé", [UI_MENU_OFF] = "Désactivé", [UI_MENU_AUTO] = "Automatique", [UI_MENU_IS_DEFAULT] = "Par défaut",
    [UI_MENU_AFTER_RESTART] = "Redémarrage nécessaire", [UI_MENU_SET_BY_ENV] = "Verrouillé par une variable d'environnement",
    [UI_MENU_SAVE_FAILED] = "échec de l'enregistrement des paramètres",
    [UI_MENU_VERSION] = "DKB Recomp %s, jeu %s",
    [UI_MENU_SUPPORT] = "Soutenez le projet : ko-fi.com/lucasblippng",

    [UI_MENU_FULLSCREEN] = "Plein écran", [UI_MENU_FULLSCREEN_DESC] = "Affiche le jeu sur tout l'écran ; F11 permet de basculer.",
    [UI_MENU_WINDOW_MODE] = "Mode d'affichage",
    [UI_MENU_WINDOW_MODE_DESC] = "F11 bascule entre le mode fenêtré et le dernier mode plein écran utilisé.",
    [UI_MENU_WINDOW_MODE_WINDOWED] = "Fenêtré", [UI_MENU_WINDOW_MODE_BORDERLESS] = "Fenêtré sans bordure",
    [UI_MENU_WINDOW_MODE_FULLSCREEN] = "Plein écran",
    [UI_MENU_WINDOW_SIZE] = "Taille de la fenêtre", [UI_MENU_WINDOW_SIZE_DESC] = "Définit la taille de la fenêtre sur le bureau en mode fenêtré.",
    [UI_MENU_WINDOW_SIZE_CUSTOM] = "Personnalisée",
    [UI_MENU_WINDOWED_ONLY] = "Disponible uniquement en mode fenêtré",
    [UI_MENU_PRESENT] = "Synchronisation d'images", [UI_MENU_PRESENT_DESC] = "VSync attend le rafraîchissement de l'écran.\n"
                             "Mailbox affiche la dernière image terminée à chaque rafraîchissement, si c'est pris en charge.\n"
                             "Immediate envoie les images dès qu'elles sont prêtes et peut provoquer du tearing.",
    [UI_MENU_PRESENT_MAILBOX] = "Mailbox", [UI_MENU_PRESENT_VSYNC] = "VSync", [UI_MENU_PRESENT_IMMEDIATE] = "Immediate",
    [UI_MENU_PRESENT_IN_USE] = "utilisé : %s",
    [UI_MENU_FRAME_GEN] = "Génération d'images (expérimental)",
    [UI_MENU_FRAME_GEN_DESC] = "Affiche des images générées entre chaque paire d'images du jeu pour des mouvements plus fluides, au prix d'un léger délai de réponse. "
                               "Les mouvements rapides et les changements de plan de la caméra peuvent provoquer des artefacts.\n\n"
                               "Désactivé : uniquement les images du jeu, sans délai ajouté. Automatique : une image pour chaque rafraîchissement de l'écran, "
                               "affichée une image de jeu plus tard. 2x à 8x : ce nombre d'images pour chaque image du jeu, sans dépasser ce que l'écran peut afficher.\n\n"
                               "Cette option nécessite que la synchronisation d'images soit réglée sur Mailbox ou Immediate. "
                               "Les images générées sont omises après un à-coup et lorsque l'image suivante du jeu est déjà prête.",
    [UI_MENU_FRAME_GEN_2X] = "2x", [UI_MENU_FRAME_GEN_3X] = "3x", [UI_MENU_FRAME_GEN_4X] = "4x", [UI_MENU_FRAME_GEN_5X] = "5x",
    [UI_MENU_FRAME_GEN_6X] = "6x", [UI_MENU_FRAME_GEN_7X] = "7x", [UI_MENU_FRAME_GEN_8X] = "8x",
    [UI_MENU_FRAME_GEN_VSYNC] = "inactif avec VSync",
    [UI_MENU_FRAME_GEN_BY] = "Génération d'images assurée par",
    [UI_MENU_FRAME_GEN_BY_DESC] = "Intégré crée les images à partir de l'image seule. AMD FSR 3.1 utilise aussi la profondeur et le mouvement de la scène "
                                  "ainsi qu'un flux optique, ce qui demande plus de temps GPU. NVIDIA DLSS utilise les mêmes données avec DLSS Frame Generation, "
                                  "sur une RTX série 40 ou plus récente (NGX décide ; Windows uniquement). "
                                  "Les deux ne produisent que des images en 2x.\n\n"
                                  "Les deux nécessitent un upscaler temporel (DLSS, FSR 3.1 ou FSR 4) avec la 3D dessinée en dessous de la taille de sortie ; "
                                  "une image qu'ils ne peuvent pas produire est remplacée par celle du mode intégré.\n\n"
                                  "AMD FSR 4 (ML) les produit avec la génération d'images par apprentissage automatique d'AMD, à partir d'un pack que vous créez "
                                  "à partir de votre propre copie de la bibliothèque d'AMD (docs/dkb-framegen.md). Elle nécessite le même upscaler, ainsi que "
                                  "un redémarrage après le premier choix.",
    [UI_MENU_FRAME_GEN_BUILTIN] = "Intégré", [UI_MENU_FRAME_GEN_FSR3] = "AMD FSR 3.1", [UI_MENU_FRAME_GEN_FSR4] = "AMD FSR 4 (ML)",
    [UI_MENU_FRAME_GEN_DLSS] = "NVIDIA DLSS",
    [UI_MENU_FRAME_GEN_BY_NEEDS] = "nécessite DLSS, FSR 3.1 ou FSR 4 avec la 3D en dessous de la taille de sortie",
    [UI_MENU_MIRROR_BUDGET] = "Limite de la mémoire miroir",
    [UI_MENU_MIRROR_BUDGET_DESC] = "Plafond de la mémoire vidéo que prennent ensemble les copies de la mémoire du jeu (mode mémoire GPU : Miroir), afin de laisser de la place aux textures sur une petite carte. "
                                   "Automatique autorise un quart de la carte, 3 Gio au maximum, et un huitième sur une carte de 4,5 Gio ou moins. "
                                   "Lorsqu'une copie est refusée, le GPU lit la mémoire système à la place. À essayer si le jeu ralentit au bout d'un moment sur une carte de 8 Go ou moins.",
    [UI_MENU_MIRROR_BUDGET_NONE] = "Aucune limite", [UI_MENU_FMT_MIB] = "%s Mio",
    [UI_MENU_LOD_BIAS] = "Détail des textures avec upscaling (expérimental)",
    [UI_MENU_LOD_BIAS_AMD] = "Règle d'AMD",
    [UI_MENU_LOD_BIAS_DESC] = "Avec FSR 3.1, FSR 4 ou DLSS et une résolution de scène 3D différente de Complète, les textures sont choisies pour la petite image et restent floues après l'upscaling.\n\n"
                              "Désactivé : le détail de texture d'origine du jeu. Automatique : les textures sont choisies pour la taille upscalée, ce qui rend les surfaces et leur texte plus nets ; "
                              "les motifs fins peuvent scintiller davantage. Règle d'AMD : un cran plus net qu'Automatique, comme le recommande la documentation FSR d'AMD ; "
                              "les motifs fins peuvent scintiller encore plus. Sans effet avec l'upscaler d'origine du jeu.\n\nS'applique après un redémarrage.",
    [UI_MENU_GPU] = "Carte graphique", [UI_MENU_GPU_DESC] = "Choisissez la carte graphique qui exécute le jeu. Utilisez Automatique, sauf si vous devez sélectionner une carte précise.",
    [UI_MENU_GPU_AUTO] = "Automatique",
    [UI_MENU_PERF_OVERLAY] = "Incrustation de performances",
    [UI_MENU_PERF_OVERLAY_DESC] = "Affiche les FPS en haut à droite. Compteur les affiche en grand, sans fond. Complet ajoute un graphique du temps de rendu des images et des statistiques matérielles. "
                                  "Détail décompose chaque image du graphique en ses parties : le travail propre du jeu, la préparation des images par le GPU, "
                                  "les attentes selon leur cause, et la limite d'images par seconde. Appuyez sur F10 pour parcourir les modes.",
    [UI_MENU_PERF_OFF] = "Désactivé", [UI_MENU_PERF_FPS] = "FPS", [UI_MENU_PERF_FULL] = "Complet", [UI_MENU_PERF_BREAKDOWN] = "Détail",
    [UI_MENU_PERF_COUNTER] = "Compteur",
    // printf format of the overlay line in FPS mode: the frame rate
    [UI_PERF_LINE_FPS] = "%.0f fps",
    [UI_PERF_LINE_FPS_FG] = "%.0f fps (%.0f) FG",
    // the small label beside the number in Counter mode
    [UI_PERF_FPS_LABEL] = "FPS",
    [UI_MENU_RESOLUTION_GROUP] = "Résolution",
    [UI_MENU_DISPLAY_OUTPUT] = "Sortie d'affichage",
    [UI_MENU_RENDER_OPTIONS] = "Options de rendu",
    [UI_MENU_OUTPUT_RES] = "Résolution de rendu",
    [UI_MENU_ULTRAWIDE] = "Ultra-large",
    [UI_MENU_ENABLE_ULTRAWIDE] = "Activer l'ultra-large",
    [UI_MENU_ULTRAWIDE_DESC] = "Élargit le champ de vision du jeu pour les écrans 21:9 et 32:9.",
    [UI_MENU_WIDE_RES] = "Résolution de rendu",
    [UI_MENU_WIDE_RES_DESC] = "Définit la résolution de l'image du jeu avant sa mise à l'échelle sur votre écran. "
                             "Une résolution plus élevée peut être plus nette, mais utilise plus de puissance GPU et de mémoire vidéo.\n\n"
                             "Activez l'ultra-large pour obtenir les options 21:9 et 32:9.",
    [UI_MENU_HUD_POSITION] = "Position de l'ATH",
    [UI_MENU_HUD_POSITION_DESC] = "Place les éléments des coins près des bords de l'écran, ou les garde dans une zone "
                                 "16:9 centrée. Les menus et les réticules de visée restent centrés.",
    [UI_MENU_HUD_EDGES] = "Bords de l'écran", [UI_MENU_HUD_CENTERED] = "Centrée (16:9)",
    [UI_MENU_WIDE_DISABLED] = "Activez d'abord l'ultra-large",
    [UI_MENU_OUTPUT_RES_DESC] = "La taille dans laquelle le jeu dessine son image et son interface. Au-delà de 1920 x 1080, le jeu demande "
                                "plus de mémoire vidéo et de temps GPU. Une taille plus large (21:9) élargit le champ de la caméra et place "
                                "l'ATH dans les coins de l'écran ; une taille plus haute (16:10, Steam Deck) le place sur les bords supérieur "
                                "et inférieur.",
    [UI_MENU_RENDER_SCALE] = "Échelle de rendu 3D",
    [UI_MENU_RENDER_SCALE_DESC] = "Taille de la scène 3D par rapport à la résolution du jeu ; le FSR du jeu la met à l'échelle "
                                  "de cette taille. Au-dessus de 100 %, les bords crénelés sont lissés (supersampling), à un coût GPU élevé.",
    [UI_MENU_RENDER_SCALE_GAME] = "Jeu (83 %)",
    [UI_MENU_SCENE_RES] = "Résolution de la scène 3D",
    [UI_MENU_SCENE_RES_DESC] = "Auto laisse le jeu adapter sa scène 3D selon la charge, en général aux deux tiers de la résolution de rendu "
                               "sur chaque côté, puis l'agrandir. Complète dessine la scène 3D à la résolution de rendu entière : une "
                               "image plus nette pour un coût GPU plus élevé, sans upscaler ni DLSS. S'applique au prochain démarrage.",
    [UI_MENU_SCENE_RES_AUTO] = "Auto (jeu)", [UI_MENU_SCENE_RES_FULL] = "Complète",
    [UI_MENU_UPSCALER] = "Méthode d'upscaling",
    [UI_MENU_UPSCALER_DESC] = "Ce qui agrandit la scène 3D du jeu. Celui du jeu conserve l'upscaler d'origine. NVIDIA DLSS (version Windows ou Linux, GPU RTX, "
                              "son modèle à côté du jeu : nvngx_dlss.dll, ou libnvidia-ngx-dlss.so.<version> sous Linux), AMD FSR 3.1, AMD FSR 4 et Intel XeSS (libxess.dll à côté de dkb.exe) le remplacent ; DLSS s'applique au prochain démarrage. "
                              "L'adaptation de l'image finale à la fenêtre relève du filtre de mise à l'échelle de la fenêtre.",
    [UI_MENU_UPSCALER_GAME] = "Celui du jeu", [UI_MENU_UPSCALER_DLSS] = "NVIDIA DLSS",
    [UI_MENU_UPSCALER_FSR3] = "AMD FSR 3.1", [UI_MENU_UPSCALER_FSR4] = "AMD FSR 4", [UI_MENU_UPSCALER_XESS] = "Intel XeSS",
    [UI_MENU_DLSS_NOT_IN_BUILD] = "DLSS nécessite la version Windows ou Linux",
    [UI_MENU_PRESET] = "Préréglage de performances",
    [UI_MENU_PRESET_DESC] = "Définit la résolution de rendu, l'upscaler, la compression des textures et la génération d'images "
                            "pour une catégorie de PC. Recommandé choisit le niveau d'après votre mémoire GPU, votre RAM et le nombre de processeurs. "
                            "Les options réglées à la main priment sur le préréglage. S'applique au prochain démarrage.",
    [UI_MENU_PRESET_CUSTOM] = "Personnalisé", [UI_MENU_PRESET_RECOMMENDED] = "Recommandé", [UI_MENU_PRESET_MINIMUM] = "1 Minimum",
    [UI_MENU_PRESET_LOW] = "2 Bas", [UI_MENU_PRESET_MEDIUM] = "3 Moyen", [UI_MENU_PRESET_HIGH] = "4 Élevé",
    [UI_MENU_PRESET_ULTRA] = "5 Ultra",
    [UI_MENU_PRESET_DECK_ACTIVE] = "Profil portable actif",
    [UI_MENU_PRESET_DECK_DESC] = "Le profil portable (device_profile) fournit ses propres valeurs par défaut. Vous pouvez ajuster chaque réglage. "
                                 "Pour utiliser les préréglages de performances, réglez device_profile sur desktop et redémarrez.",
    [UI_MENU_DLSS_MODE] = "Mode de qualité de l'upscaler",
    [UI_MENU_DLSS_MODE_DESC] = "Dans quelle mesure DLSS, FSR 3.1 ou FSR 4 agrandit la scène 3D : DLAA la dessine à la taille de sortie, "
                               "Ultra performance au tiers de celle-ci. Utilisé lorsque la résolution de la scène 3D est sur Auto. S'applique au prochain démarrage.",
    [UI_MENU_DLSS_MODE_DLAA] = "DLAA (native)", [UI_MENU_DLSS_MODE_QUALITY] = "Qualité",
    [UI_MENU_DLSS_MODE_BALANCED] = "Équilibré", [UI_MENU_DLSS_MODE_PERFORMANCE] = "Performance",
    [UI_MENU_DLSS_MODE_ULTRA_PERF] = "Ultra performance",
    [UI_MENU_DLSS_PRESET] = "Modèle DLSS",
    [UI_MENU_DLSS_PRESET_DESC] = "Le modèle DLSS qui effectue l'upscaling. Automatique utilise le modèle transformer K, et L en Ultra performance. J et K sont les modèles transformer de DLSS 4, L et M ceux de DLSS 4.5 ; M est plus net mais coûte environ trois fois le temps GPU de K. S'applique au prochain upscaling.",
    [UI_MENU_DLSS_PRE_TONEMAP] = "DLSS avant tone mapping",
    [UI_MENU_DLSS_PRE_TONEMAP_DESC] = "Agrandit l'éclairage 3D brut avant le bloom, la lueur et l'étalonnage des couleurs, puis applique ces effets proprement à la résolution d'écran complète. "
                                      "Réduit le scintillement des reflets, les étincelles et les halos sombres en SDR comme en HDR, au prix d'un peu plus de GPU et de VRAM.",
    [UI_MENU_DLSS_PRE_TONEMAP_DOF] = "Flou d'arrière-plan (profondeur de champ)",
    [UI_MENU_DLSS_PRE_TONEMAP_DOF_DESC] = "Lorsque DLSS avant tone mapping est activé, choisit le moment où s'applique le flou d'arrière-plan habituel du jeu. "
                                          "Avant DLSS conserve l'ordre du jeu avec des bords d'avant-plan plus doux ; Après DLSS affine d'abord le monde 3D, puis floute l'arrière-plan à pleine résolution.",
    [UI_MENU_DLSS_PRE_TONEMAP_DOF_PRE] = "Avant DLSS",
    [UI_MENU_DLSS_PRE_TONEMAP_DOF_POST] = "Après DLSS",
    [UI_MENU_FILTER] = "Filtre de mise à l'échelle de la fenêtre",
    [UI_MENU_FILTER_DESC] = "Comment l'image finale est mise à l'échelle de la fenêtre, quelle que soit la méthode d'upscaling. AMD FSR 1, le choix par défaut, "
                            "agrandit avec l'upscaler adaptatif aux contours d'AMD lorsque la fenêtre est plus grande que l'image, comme avant. "
                            "Linéaire est le plus simple et le plus doux ; Catmull-Rom et Lanczos gardent des contours plus nets, Lanczos étant le plus net. "
                            "Ces trois filtres affinent aussi l'image avec Netteté, quelle que soit la taille de la fenêtre, et mettent à l'échelle l'image HDR d'origine du jeu. "
                            "Une fenêtre plus petite que l'image est filtrée sur les pixels que couvre chacun de ses pixels.",
    [UI_MENU_FILTER_LINEAR] = "Linéaire", [UI_MENU_FILTER_CATMULL_ROM] = "Catmull-Rom", [UI_MENU_FILTER_LANCZOS] = "Lanczos",
    [UI_MENU_FILTER_FSR1] = "AMD FSR 1",
    [UI_MENU_FILTER_SHARPNESS_ONLY] = "fenêtre = sortie : n'agit que sur la netteté",
    [UI_MENU_ASPECT] = "Mise à l'échelle de l'affichage",
    [UI_MENU_ASPECT_DESC] = "Par défaut conserve les proportions du jeu et ajoute des bandes noires si nécessaire.\n"
                            "Étirer pour remplir utilise toute la fenêtre ou tout l'écran. L'image n'est étirée que si les proportions diffèrent.",
    [UI_MENU_ASPECT_FIT] = "Par défaut", [UI_MENU_ASPECT_STRETCH] = "Étirer pour remplir",
    [UI_MENU_FOV] = "Champ de vision",
    [UI_MENU_FOV_DESC] = "Ajuste le champ de vision de la caméra en pourcentage de l'angle d'origine. 100 % utilise le champ de vision par défaut du jeu.",
    [UI_MENU_SHARPNESS] = "Netteté",
    [UI_MENU_SHARPNESS_DESC] = "Affine l'image finale lors de sa mise à l'échelle de la fenêtre : avec AMD FSR 1 là où il agrandit, et "
                               "avec Linéaire, Catmull-Rom ou Lanczos quelle que soit la taille de la fenêtre, y compris celle de la sortie. 0 désactive l'effet. "
                               "Une valeur trop élevée fait apparaître des halos autour des contours.",
    [UI_MENU_SHARPNESS_NO_EFFECT] = "sans effet avec ce filtre de mise à l'échelle ici : choisissez-en un autre",
    [UI_MENU_NO_UPSCALING] = "Nécessite une image de jeu plus petite",
    [UI_MENU_SMAA] = "Anticrénelage",
    [UI_MENU_SMAA_DESC] = "Lisse les bords crénelés de l'image du jeu et de l'ATH. Les niveaux élevés utilisent plus de temps GPU ; FXAA est le moins coûteux et le plus doux.",
    [UI_MENU_SMAA_LOW] = "Bas", [UI_MENU_SMAA_MEDIUM] = "Moyen", [UI_MENU_SMAA_HIGH] = "Élevé", [UI_MENU_SMAA_FXAA] = "FXAA (le plus rapide)",
    [UI_MENU_AO] = "Occlusion ambiante",
    [UI_MENU_AO_DESC] = "Ombres de contact douces dans les coins, sous les objets et dans les creux, calculées d'après la profondeur de la scène. Moyen travaille à demi-résolution ; Élevé coûte plus de temps GPU.",
    [UI_MENU_DRAW_DISTANCE] = "Distance des décors",
    [UI_MENU_DRAW_DISTANCE_DESC] = "Distance à laquelle l'herbe, les mauvaises herbes, les fleurs et les petits rochers sont dessinés. Une valeur plus basse allège le CPU et le GPU (à mi-distance, environ 40 % d'appels de dessin en moins), les décors apparaissant plus près ; une valeur plus haute les montre plus loin.\n\nS'applique après un redémarrage.",
    [UI_MENU_SHADOW_HIGH] = "Ombres haute résolution",
    [UI_MENU_SHADOW_HIGH_DESC] = "Dessine les ombres du soleil dans une carte d'ombres deux fois plus large et plus haute (quatre fois plus de détails) : des bords d'ombre plus nets et moins de scintillement, pour un peu de temps GPU et environ 50 Mo de mémoire vidéo en plus.\n\nS'applique après un redémarrage.",
    [UI_MENU_SHADOW_FAR] = "Ombres lointaines",
    [UI_MENU_SHADOW_FAR_DESC] = "Double la distance couverte par la carte d'ombres du soleil, de 350 à 700 mètres. La même carte d'ombres couvre alors une distance double, donc les ombres au-delà de 40 mètres deviennent plus floues : à associer aux ombres haute résolution.\n\nS'applique après un redémarrage.",
    [UI_MENU_HUD_MINIMAL] = "ATH minimal",
    [UI_MENU_HUD_MINIMAL_DESC] = "Masque les compteurs (or, jetons, objets, ballons de retour et fioles de vie) et conserve les cœurs, l'objectif et les indications, pour moins d'éléments à l'écran et moins de risque de brûlure d'écran sur les écrans OLED et plasma.\n\nS'applique après un redémarrage.",
    [UI_MENU_HUD_COUNTERS] = "Compteurs de l'ATH",
    [UI_MENU_HUD_COUNTERS_DESC] = "Dynamique fait disparaître les compteurs (or, jetons, objets, ballons de retour, fioles de vie et d'adrénaline, tonneaux-canons) et réaffiche chacun pendant 4 secondes quand son nombre change. Masqué les garde cachés.\n\nS'applique immédiatement.",
    [UI_MENU_HUD_OBJECTIVE] = "Objectif de l'ATH",
    [UI_MENU_HUD_OBJECTIVE_DESC] = "Dynamique fait disparaître la ligne d'objectif et la réaffiche pendant 8 secondes quand son texte change. Masqué la garde cachée.\n\nS'applique immédiatement.",
    [UI_MENU_HUD_HEARTS] = "Cœurs de l'ATH",
    [UI_MENU_HUD_HEARTS_DESC] = "Dynamique fait disparaître les cœurs et les réaffiche pendant 4 secondes après des dégâts, et tant que la santé est basse. Masqué les garde cachés.\n\nS'applique immédiatement.",
    [UI_MENU_HUD_SHOWN] = "Affiché",
    [UI_MENU_HUD_DYNAMIC] = "Dynamique",
    [UI_MENU_HUD_HIDDEN] = "Masqué",
    [UI_MENU_CRT] = "Filtre CRT",
    [UI_MENU_CRT_DESC] = "Donne à l'image finale, ATH du jeu compris, l'aspect d'un écran CRT. Ce menu et l'incrustation restent nets. "
                         "Le changement est immédiat.\n\n"
                         "Désactivé : aucun traitement ni mémoire supplémentaire. Lottes aperture grille : crt-lottes de Timothy Lottes, une grille d'ouverture plane "
                         "(un rendu proche d'un PVM, pas un modèle calibré). Lottes téléviseur grand public : le même shader, incurvé, avec un masque d'ombre et un halo "
                         "de faisceau. Hyllian Fast : crt-hyllian-fast de Hyllian, lignes de balayage et masque magenta et vert. zfast CRT : "
                         "zfast de Greg Hogan, lignes de balayage plus douces et masque d'ouverture monochrome.\n\n"
                         "Ce sont des filtres SDR : avec le HDR d'origine du jeu, ils sont ignorés, et le choix est conservé.",
    [UI_MENU_CRT_LOTTES_GRILLE] = "Lottes aperture grille", [UI_MENU_CRT_LOTTES_TV] = "Lottes téléviseur grand public",
    [UI_MENU_CRT_HYLLIAN] = "Hyllian Fast", [UI_MENU_CRT_ZFAST] = "zfast CRT",
    [UI_MENU_CRT_NATIVE_HDR] = "ignoré avec le HDR d'origine du jeu",
    [UI_MENU_CRT_LINES] = "Lignes CRT",
    [UI_MENU_CRT_LINES_DESC] = "Les lignes de l'écran CRT virtuel sur lequel l'image est dessinée, et non la résolution de rendu. Au plus la moitié "
                               "de la hauteur de la fenêtre ; la largeur suit les proportions de l'image. Une hauteur de fenêtre qui n'est pas un "
                               "multiple entier du nombre de lignes peut provoquer du moiré.",
    [UI_MENU_CRT_LINES_240] = "240", [UI_MENU_CRT_LINES_480] = "480", [UI_MENU_CRT_LINES_720] = "720",
    [UI_MENU_COLOR] = "Couleurs",
    [UI_MENU_COLOR_PRESET] = "Profil de couleurs",
    [UI_MENU_COLOR_PRESET_DESC] = "Défaut du jeu utilise les couleurs d'origine.\nÉclatant (OLED) renforce le contraste et les couleurs.\n"
                                  "Clarté rend l'image un peu plus lumineuse et plus éclatante.\n\n"
                                  "Le moindre réglage de curseur passe le profil sur Personnalisé.",
    [UI_MENU_COLOR_DEFAULT] = "Défaut du jeu", [UI_MENU_COLOR_VIVID] = "Éclatant (OLED)", [UI_MENU_COLOR_CLARITY] = "Clarté",
    [UI_MENU_COLOR_CUSTOM] = "Personnalisé",
    [UI_MENU_COLOR_BRIGHTNESS] = "Luminosité", [UI_MENU_COLOR_BRIGHTNESS_DESC] = "Éclaircit ou assombrit l'image. La valeur par défaut est 0 %.",
    [UI_MENU_COLOR_CONTRAST] = "Contraste",
    [UI_MENU_COLOR_CONTRAST_DESC] = "Des valeurs plus élevées assombrissent les zones sombres et éclaircissent les zones claires. La valeur par défaut est 100 %.",
    [UI_MENU_COLOR_SATURATION] = "Saturation",
    [UI_MENU_COLOR_SATURATION_DESC] = "Des valeurs plus élevées rendent les couleurs plus éclatantes. La valeur par défaut est 100 %.",
    [UI_MENU_COLOR_GAMMA] = "Gamma",
    [UI_MENU_COLOR_GAMMA_DESC] = "En dessous de 1,00, les ombres et les tons moyens sont éclaircis. Au-dessus de 1,00, ils sont assombris.",
    [UI_MENU_HDR_GROUP] = "HDR (expérimental)",
    [UI_MENU_HDR] = "Sortie HDR",
    [UI_MENU_HDR_DESC] = "Intensifie les hautes lumières de l'image SDR du jeu sur un écran HDR.\n\n"
                         "Activez d'abord le HDR dans les paramètres d'affichage de votre système.",
    [UI_MENU_HDR_NATIVE] = "HDR d'origine du jeu",
    [UI_MENU_HDR_NATIVE_DESC] = "Utilise le HDR d'origine du jeu avec la mise à jour 3.2.0. Les hautes lumières suivent la luminosité maximale jusqu'à 1400 nits. "
                                "Ce mode désactive FSR 1, SMAA et les réglages de couleurs.",
    [UI_MENU_HDR_PEAK] = "Luminosité maximale",
    [UI_MENU_HDR_PEAK_DESC] = "Réglez les hautes lumières les plus vives en fonction de la luminosité maximale de votre écran, en nits.",
    [UI_MENU_HDR_GAME] = "Luminosité du jeu",
    [UI_MENU_HDR_GAME_DESC] = "Définit la luminosité des blancs ordinaires dans le jeu et l'ATH. Augmentez-la si l'image paraît trop sombre.",
    [UI_MENU_HDR_UI] = "Luminosité du menu des paramètres",
    [UI_MENU_HDR_UI_DESC] = "Définit la luminosité des blancs dans ce menu des paramètres. L'ATH du jeu suit la luminosité du jeu.",

    [UI_MENU_FRAME_RATE_GROUP] = "Fréquence d'images",
    [UI_MENU_FPS_LIMIT] = "Limite d'images par seconde",
    [UI_MENU_DKB_FPS_LIMIT_DESC] = "Plafonne la fréquence d'images du jeu. Fréquence de l'écran utilise la fréquence de rafraîchissement actuelle de votre écran.",
    [UI_MENU_FPS_LIMIT_DESC] = "Le nombre maximal d'images par seconde que dessine le jeu. Au-delà de 60, c'est expérimental et cela nécessite que la vitesse du jeu "
                               "suive l'horloge. Illimitée est expérimental.",
    [UI_MENU_FPS_30] = "30 FPS", [UI_MENU_FPS_40] = "40 FPS", [UI_MENU_FPS_45] = "45 FPS",
    [UI_MENU_FPS_60] = "60 FPS", [UI_MENU_FPS_90] = "90 FPS", [UI_MENU_FPS_120] = "120 FPS", [UI_MENU_FPS_144] = "144 FPS",
    // the monitor's refresh rate; printf format with the rate in Hz when it is known
    [UI_MENU_FPS_DISPLAY] = "Fréquence de l'écran", [UI_MENU_FPS_DISPLAY_HZ] = "Fréquence de l'écran (%.0f Hz)",
    // the monitor's rate divided evenly (frame_rate.c match_hz); printf format with that frame rate when it is known
    [UI_MENU_FPS_MATCH] = "Adapter à l'écran", [UI_MENU_FPS_MATCH_HZ] = "Adapter à l'écran (%.0f FPS)",
    [UI_MENU_FPS_UNLIMITED] = "Illimitée",
    [UI_MENU_FPS_NEEDS_REALTIME] = "Activez « Autoriser des fréquences d'images plus élevées » et redémarrez",
    [UI_MENU_REALTIME] = "Vitesse du jeu liée à l'horloge",
    [UI_MENU_REALTIME_DESC] = "Fait avancer le jeu en temps réel : une image lente ne ralentit pas le jeu.",
    [UI_MENU_DKB_REALTIME] = "Autoriser des fréquences d'images plus élevées",
    [UI_MENU_DKB_REALTIME_DESC] = "Déverrouille le réglage de la limite d'images par seconde, y compris au-delà de 60 FPS. "
                                "Le rythme du jeu s'adapte aux variations des FPS. Ce mode est expérimental.",
    [UI_MENU_ANTILAG] = "AMD Anti-Lag 2 (expérimental)",
    [UI_MENU_ANTILAG_DESC] = "GPU AMD : chaque image démarre le plus tard possible, pour réduire le délai de réponse. Affiché uniquement lorsque "
                             "le pilote le prend en charge.",
    [UI_MENU_REFLEX] = "NVIDIA Reflex",
    [UI_MENU_REFLEX_DESC] = "GPU NVIDIA : chaque image démarre le plus tard possible, pour réduire le délai de réponse. Non utilisé avec la génération "
                            "d'images. Affiché uniquement lorsque le pilote le prend en charge.",
    [UI_MENU_REFLEX2] = "NVIDIA Reflex 2 (Frame Warp)",
    [UI_MENU_REFLEX2_DESC] = "GPU NVIDIA (nvngx_latewarp.dll) : déforme chaque image juste avant l'affichage selon le dernier mouvement de la souris. Exclut Reflex 1 ; non utilisé avec la génération d'images.",
    [UI_MENU_REFLEX_ON] = "Activé", [UI_MENU_REFLEX_BOOST] = "Activé + Boost",
    [UI_MENU_CLOTH_REALTIME] = "Tissus liés à l'horloge",
    [UI_MENU_CLOTH_REALTIME_DESC] = "Fait aussi avancer les tissus et les cheveux en temps réel.",
    [UI_MENU_HIGHFPS_FIX] = "Correctifs haute fréquence d'images",
    [UI_MENU_HIGHFPS_FIX_DESC] = "Corrige la physique qui se comporte mal au-delà de 30 images par seconde, ainsi que les objets qui restent transparents ou invisibles au-delà de 60.",
    [UI_MENU_GAME_LANG] = "Langue du jeu", [UI_MENU_GAME_LANG_DESC] = "Langue des textes et des voix du jeu.",
    [UI_MENU_GAME_LANG_AUTO] = "Automatique",
    [UI_MENU_OPERATION_MODE] = "Mode de la console",
    [UI_MENU_OPERATION_MODE_DESC] = "Choisissez le mode Switch utilisé par le jeu. Mode TV correspond au profil téléviseur. Mode portable utilise le profil portable.",
    [UI_MENU_MODE_DOCKED] = "Mode TV", [UI_MENU_MODE_HANDHELD] = "Mode portable",
    [UI_MENU_ASSUME_FOCUS] = "Continuer en arrière-plan",
    [UI_MENU_ASSUME_FOCUS_DESC] = "Laisse le jeu tourner pendant que vous utilisez une autre fenêtre. Désactivez cette option pour mettre en pause lorsque vous changez de fenêtre.\n\n"
                                  "Une pause pendant un chargement peut l'empêcher de se terminer.",

    [UI_MENU_AMIIBO_FOLDER] = "Dossier amiibo",
    [UI_MENU_AMIIBO_FOLDER_DESC] = "Le sous-dossier de votre dossier amiibo dont la liste ci-dessous affiche le contenu.",
    [UI_MENU_AMIIBO_TOP] = "Dossier racine",
    [UI_MENU_AMIIBO] = "Amiibo sur le lecteur",
    [UI_MENU_AMIIBO_DESC] = "L'amiibo que le jeu trouve quand il vous demande d'en scanner un. Sélectionnez-le, puis utilisez l'option amiibo "
                            "du jeu ou parlez à un personnage qui en demande un ; il est scanné à chaque fois que le jeu le cherche.\n\n"
                            "Aucun : le jeu est informé qu'il n'y a pas de lecteur NFC.",
    [UI_MENU_AMIIBO_NONE] = "Aucun",
    [UI_MENU_AMIIBO_EMPTY] = "Aucun fichier amiibo pour l'instant. Ouvrez le dossier amiibo ci-dessous et placez-y vos propres dumps de tags "
                             "(.bin ou .nfc Flipper), dans des sous-dossiers si vous le souhaitez. Ils apparaissent ici en quelques secondes.",
    [UI_MENU_AMIIBO_OPEN] = "Fichiers amiibo",
    [UI_MENU_AMIIBO_OPEN_DO] = "Ouvrir le dossier",
    [UI_MENU_AMIIBO_OPEN_DESC] = "Ouvre le dossier d'où sont lus vos fichiers amiibo, pour que vous puissiez en ajouter ou en retirer. "
                                 "L'écran d'accueil du programme d'installation peut aussi y copier des fichiers ou un dossier entier.\n\n"
                                 "amiibo_dir dans dkb.ini désigne un autre dossier.",

    [UI_MENU_VOLUME] = "Volume", [UI_MENU_VOLUME_DESC] = "Règle le volume général du jeu. Réglez-le sur 0 % pour couper le son du jeu.", [UI_MENU_MUSIC_VOLUME] = "Volume de la musique", [UI_MENU_MUSIC_VOLUME_DESC] = "La musique seule, en plus du volume ci-dessus. À 0, la musique est coupée ; les effets et les voix restent.",
    [UI_MENU_AUDIO_CHANNELS] = "Sortie audio",
    [UI_MENU_AUDIO_CHANNELS_DESC] = "Choisissez Stéréo ou Surround 5.1. Automatique utilise le 5.1 lorsque votre périphérique audio par défaut prend en charge au moins six canaux.",
    [UI_MENU_CHANNELS_AUTO] = "Automatique", [UI_MENU_CHANNELS_STEREO] = "Stéréo", [UI_MENU_CHANNELS_51] = "Surround 5.1",

    [UI_MENU_CONTROLLER] = "Manette", [UI_MENU_MOUSE_KEYBOARD] = "Souris et clavier",
    [UI_MENU_MOTION] = "Commandes gyroscopiques", [UI_MENU_MOTION_DESC] = "Visée avec le gyroscope de la manette.",
    [UI_MENU_GYRO_CALIBRATION] = "Calibrage du biais du gyroscope",
    [UI_MENU_GYRO_CALIBRATION_DESC] = "Soustrait la dérive au repos de la manette, mesurée avec la ligne de calibrage "
                                      "ci-dessous. Les valeurs mesurées restent enregistrées lorsque cette option est désactivée.",
    [UI_MENU_GYRO_CALIBRATE] = "Calibrer le gyroscope",
    [UI_MENU_GYRO_CALIBRATE_DESC] = "Mesure la dérive du gyroscope au repos et la supprime. Posez la manette ou "
                                    "tenez-la immobile pendant deux secondes.",
    [UI_MENU_GYRO_CALIBRATE_WAIT] = "Calibrage en cours...",
    [UI_MENU_GYRO_CALIBRATED] = "%s, calibré",
    [UI_MENU_GYRO_CALIBRATE_FAILED] = "Échec du calibrage",
    [UI_MENU_GYRO_CALIBRATE_MOVED] = "La manette a bougé : tenez-la immobile et réessayez",
    [UI_MENU_GYRO_AUTO_BIAS] = "Apprentissage de la dérive du gyroscope au repos",
    [UI_MENU_GYRO_AUTO_BIAS_DESC] = "Apprend la dérive résiduelle du gyroscope chaque fois que la manette reste immobile sur une "
                                    "table, et la soustrait. Pour une visée qui glisse lentement même après "
                                    "le calibrage. Aucun apprentissage n'a lieu lorsque la manette est tenue en main. Expérimental.",
    [UI_MENU_RUMBLE_STRENGTH] = "Intensité des vibrations",
    [UI_MENU_RUMBLE_STRENGTH_DESC] = "L'intensité des vibrations de la manette.",
    [UI_MENU_RUMBLE_CURVE] = "Courbe des vibrations",
    [UI_MENU_RUMBLE_CURVE_DESC] = "Des valeurs plus basses rendent les vibrations légères plus faciles à percevoir.",
    [UI_MENU_RUMBLE_TRIGGERS] = "Vibrations des gâchettes (Xbox)",
    [UI_MENU_RUMBLE_TRIGGERS_DESC] = "Active les vibrations des gâchettes sur les manettes Xbox compatibles.",
    [UI_MENU_RENHDRUM] = "Retour haptique détaillé (RenHDrum)",
    [UI_MENU_RENHDRUM_DESC] = "Restitue les vibrations HD du jeu avec RenHDrum sur les manettes DualSense, Switch Pro et Xbox. Automatique utilise la bibliothèque de RenHDrum lorsqu'elle se trouve à côté du jeu (l'installation la télécharge) ; Désactivé ne la charge jamais, par exemple si une manette Switch Pro tierce se comporte mal. S'applique au prochain démarrage.",
    [UI_MENU_RENHDRUM_SPEAKER] = "Volume du haut-parleur de la manette (DualSense)",
    [UI_MENU_RENHDRUM_SPEAKER_DESC] = "Volume du haut-parleur de la manette DualSense utilisé par le retour haptique détaillé de RenHDrum. Réglez-le sur 0 % pour couper le haut-parleur de la manette tout en gardant les vibrations haptiques et les gâchettes adaptatives.",
    [UI_MENU_SWITCH2] = "Manettes Switch 2 (Bluetooth)",
    [UI_MENU_SWITCH2_DESC] = "Joy-Con 2 et Pro Controller 2 en Bluetooth, avec vibrations HD. Pour en associer une, maintenez son bouton de synchronisation avec le jeu ouvert ; ensuite, n'importe quel bouton la reconnecte. En USB, elles fonctionnent sans ce réglage. S'applique au prochain démarrage.",
    [UI_MENU_PAD_LIBUSB] = "Manettes Switch 2 (USB / libusb)",
    [UI_MENU_PAD_LIBUSB_DESC] = "Contrôle le backend libusb de SDL, qui réveille les manettes Switch 2 et les adaptateurs Nintendo GameCube en USB sans Steam. Automatique l'active sous Windows uniquement lorsqu'une de ces manettes est déjà connectée au démarrage, ce qui évite les blocages avec certaines manettes XInput ; Activé le garde actif pour la connexion à chaud ; Désactivé ne charge jamais libusb. S'applique au prochain démarrage.",
    [UI_MENU_PAD_LAYOUT] = "Disposition des boutons",
    [UI_MENU_PAD_LAYOUT_DESC] = "Choisissez la disposition physique des boutons d'action. Automatique utilise la disposition Switch lorsque le bouton "
                                "de droite porte la lettre A, et inverse A/B et X/Y dans le cas contraire.\n\n"
                                "La disposition Switch place A à droite et X en haut. Inverser A/B et X/Y place A en bas "
                                "et X à gauche, tout en conservant les indications de lettres habituelles.\n\n"
                                "Disposition Switch + lettres inversées conserve les positions des boutons de la Switch et inverse A/B et X/Y "
                                "dans les indications de lettres après un redémarrage. Les symboles PlayStation suivent la disposition au démarrage.",
    [UI_MENU_PAD_LAYOUT_AUTO] = "Automatique", [UI_MENU_PAD_LAYOUT_NINTENDO] = "Disposition Switch",
    [UI_MENU_PAD_LAYOUT_XBOX] = "Inverser A/B et X/Y", [UI_MENU_PAD_LAYOUT_XBOX_PROMPTS] = "Disposition Switch + lettres inversées",
    [UI_MENU_PAD_LAYOUT_IN_USE] = "utilisée : %s",
    [UI_MENU_PAD_LAYOUT_PROMPTS_MISSING] = "fichiers d'indications manquants : relancez l'installation",
    [UI_MENU_PAD_LAYOUT_PROMPTS_RESTART] = "Les indications changent après un redémarrage",
    [UI_MENU_DKB_PAD_LAYOUT_RESTART_DETAIL] = "Redémarrez le jeu pour que les indications de boutons à l'écran correspondent à la disposition choisie.",
    [UI_MENU_PAD_PROMPTS] = "Style des indications de boutons",
    [UI_MENU_DKB_PAD_LAYOUT_DESC] = "La disposition Switch place A à droite et X en haut. "
                                    "Inverser A/B et X/Y place A en bas et X à gauche. Les commandes changent "
                                    "immédiatement. Les indications à l'écran sont mises à jour après un redémarrage.",
    [UI_MENU_PAD_PROMPTS_DESC] = "Choisissez les icônes de boutons affichées à l'écran. Nintendo et Xbox utilisent leurs lettres respectives. "
                                "PlayStation utilise des symboles. Automatique détecte les manettes PlayStation au démarrage. "
                                "Tous les styles d'indications s'appliquent après un redémarrage.",
    [UI_MENU_PAD_PROMPTS_NINTENDO] = "Nintendo", [UI_MENU_PAD_PROMPTS_XBOX] = "Xbox",
    [UI_MENU_PAD_PROMPTS_PLAYSTATION] = "PlayStation",
    [UI_MENU_PAD_PROMPTS_KEYBOARD] = "Clavier",
    [UI_MENU_PAD_PROMPTS_KEYBOARD_SETUP] = "Les indications du clavier nécessitent de relancer l'installation (ou tools/dkb_ps_prompts.py --keyboard)",
    [UI_MENU_STICK_DEADZONE] = "Zone morte des sticks",
    [UI_MENU_STICK_DEADZONE_DESC] = "Définit de combien un stick doit bouger avant d'être pris en compte. Augmentez-la si le personnage ou la caméra dérive.",
    [UI_MENU_TRIGGER_THRESHOLD] = "Seuil des gâchettes",
    [UI_MENU_TRIGGER_THRESHOLD_DESC] = "De combien ZL et ZR doivent être enfoncées pour être prises en compte. Une valeur plus basse réagit plus tôt.",
    [UI_MENU_PAD_BACKGROUND] = "Manette en arrière-plan",
    [UI_MENU_PAD_BACKGROUND_DESC] = "Activé : la manette continue de fonctionner lorsqu'une autre fenêtre est au premier plan.\n\n"
                                   "Désactivé : le jeu ignore la manette jusqu'à ce que sa fenêtre revienne au premier plan, comme pour le clavier. "
                                   "Les boutons maintenus au retour de la fenêtre ne comptent qu'une fois relâchés.",
    [UI_MENU_MOUSE_CAMERA] = "Caméra directe à la souris",
    [UI_MENU_MOUSE_CAMERA_DESC] = "Le mouvement de la souris fait tourner directement la caméra de suivi. Les autres modes de caméra interprètent le mouvement de la souris comme une entrée de stick.",
    [UI_MENU_MOUSE_SENS] = "Sensibilité de la souris",
    [UI_MENU_MOUSE_SENS_DESC] = "Définit de combien la caméra tourne quand vous déplacez la souris.",

    [UI_BINDS_HELP_KEYS] = "Cliquez sur une assignation ou appuyez sur Entrée, puis appuyez sur une touche ou un bouton de la souris. Suppr ou Retour arrière l'efface. "
                           "Une touche déjà utilisée passe à la nouvelle action.",
    [UI_BINDS_HELP_PAD] = "Appuyez sur A sur une assignation, puis sur un bouton de la manette. X l'efface. Les boutons déjà utilisés "
                          "sont échangés. Le stick gauche sert à se déplacer et le stick droit à contrôler la caméra.",
    [UI_BINDS_COL_KEY1] = "Principale", [UI_BINDS_COL_KEY2] = "Secondaire",
    [UI_BINDS_GROUP_BUTTONS] = "Boutons", [UI_BINDS_GROUP_MOVE] = "Déplacement", [UI_BINDS_GROUP_CAMERA] = "Caméra",
    [UI_BINDS_PRESS_KEY] = "Appuyez sur une touche ou un bouton de la souris pour %s",
    [UI_BINDS_PRESS_PAD] = "Appuyez sur un bouton de la manette pour %s",
    [UI_BINDS_CANCEL_HINT] = "Échap annule, ou patientez %d s",
    [UI_BINDS_TAKEN] = "%s a été retiré à %s", [UI_BINDS_SWAPPED] = "%s échangé avec %s",
    [UI_BINDS_SET] = "Assignations pour", [UI_BINDS_SET_PLAY] = "Jeu", [UI_BINDS_SET_MAP] = "Carte",
    [UI_BINDS_SET_DESC] = "Jeu est l'ensemble normal. Carte est un second ensemble qui ne s'applique que lorsque l'écran de la carte 3D est ouvert.",
    [UI_BINDS_HELP_MAP] = "Ces assignations ne s'appliquent que lorsque la carte est ouverte. Une ligne laissée sur « Comme en jeu » garde son assignation de jeu ; "
                          "Suppr ou Retour arrière y ramène une ligne. Une touche donnée à une ligne de la carte est retirée aux autres lignes de la carte.",
    [UI_BINDS_SAME] = "Comme en jeu",
    [UI_BINDS_RESET] = "Réinitialiser toutes les assignations",
    [UI_BINDS_RESET_DESC] = "Revient aux touches et aux boutons de manette par défaut. La disposition des boutons ci-dessus s'applique de nouveau : les boutons de manette réassignés restent où vous les avez placés jusqu'à cette réinitialisation.",
    [UI_BIND_A] = "A", [UI_BIND_B] = "B", [UI_BIND_X] = "X", [UI_BIND_Y] = "Y",
    [UI_BIND_LCLICK] = "Clic du stick gauche", [UI_BIND_RCLICK] = "Clic du stick droit", [UI_BIND_L] = "L",
    [UI_BIND_R] = "R", [UI_BIND_ZL] = "ZL", [UI_BIND_ZR] = "ZR", [UI_BIND_PLUS] = "Plus", [UI_BIND_MINUS] = "Moins",
    [UI_BIND_LEFT] = "Croix gauche", [UI_BIND_UP] = "Croix haut", [UI_BIND_RIGHT] = "Croix droite",
    [UI_BIND_DOWN] = "Croix bas",
    [UI_BIND_LSTICK_LEFT] = "Aller à gauche", [UI_BIND_LSTICK_UP] = "Avancer", [UI_BIND_LSTICK_RIGHT] = "Aller à droite",
    [UI_BIND_LSTICK_DOWN] = "Reculer",
    [UI_BIND_RSTICK_LEFT] = "Caméra à gauche", [UI_BIND_RSTICK_UP] = "Caméra en haut", [UI_BIND_RSTICK_RIGHT] = "Caméra à droite",
    [UI_BIND_RSTICK_DOWN] = "Caméra en bas",
    [UI_BIND_DESC_A] = "Interagir, ramasser, parler.", [UI_BIND_DESC_B] = "Courir, annuler, revenir en arrière.",
    [UI_BIND_DESC_X] = "Sauter.", [UI_BIND_DESC_Y] = "Attaquer.", [UI_BIND_DESC_LCLICK] = "S'accroupir.",
    [UI_BIND_DESC_RCLICK] = "Vue à la première personne.", [UI_BIND_DESC_L] = "Capacités.",
    [UI_BIND_DESC_R] = "Lancer une arme.", [UI_BIND_DESC_ZL] = "Bouclier, verrouillage.", [UI_BIND_DESC_ZR] = "Arc.",
    [UI_BIND_DESC_PLUS] = "Menu, inventaire.", [UI_BIND_DESC_MINUS] = "Carte.",
    [UI_BIND_DESC_DPAD] = "Sélection rapide.",
    [UI_BIND_DESC_MOVE] = "Déplace DK comme le stick gauche. Le stick gauche de la manette fonctionne toujours aussi.",
    [UI_BIND_DESC_CAMERA] = "Fait tourner la caméra comme le stick droit. La souris et le stick droit de la manette "
                            "fonctionnent toujours aussi.",
    [UI_DKB_BIND_A] = "Sauter. Valide les sélections dans les menus.",
    [UI_DKB_BIND_B] = "Frapper vers le bas. Revient en arrière dans les menus.",
    [UI_DKB_BIND_X] = "Frapper vers le haut.",
    [UI_DKB_BIND_Y] = "Frapper vers l'avant ou brandir le bloc que vous tenez.",
    [UI_DKB_BIND_LCLICK] = "Utilise l'action de clic du stick gauche assignée dans les commandes de Bananza.",
    [UI_DKB_BIND_RCLICK] = "Utilise l'action de clic du stick droit assignée dans les commandes de Bananza.",
    [UI_DKB_BIND_L] = "Maintenir pour siffler et révéler le chemin vers votre objectif.",
    [UI_DKB_BIND_R] = "Utilise la Claque pour ramasser les objets proches et révéler les objets cachés.",
    [UI_DKB_BIND_ZL] = "Rouler vers l'avant ou faire du surf sur terrain en tenant un bloc.",
    [UI_DKB_BIND_ZR] = "Saisir un bloc de terrain ou lancer le bloc que vous tenez.",
    [UI_DKB_BIND_PLUS] = "Ouvrir le menu pause.",
    [UI_DKB_BIND_MINUS] = "Ouvrir la carte.",
    [UI_DKB_BIND_LEFT] = "Passer à la forme Bananza débloquée précédente.",
    [UI_DKB_BIND_UP] = "Ouvrir le menu des compétences.",
    [UI_DKB_BIND_RIGHT] = "Passer à la forme Bananza débloquée suivante.",
    [UI_DKB_BIND_DOWN] = "Ouvrir le mode Photo lorsqu'il est disponible.",
    [UI_DKB_BIND_MOVE] = "Déplacer Donkey Kong dans cette direction.",
    [UI_DKB_BIND_CAMERA] = "Tourner la caméra dans cette direction.",
    [UI_KEY_SPACE] = "Espace", [UI_KEY_TAB] = "Tab", [UI_KEY_LSHIFT] = "Maj gauche", [UI_KEY_LCTRL] = "Ctrl gauche",
    [UI_KEY_UP] = "Flèche haut", [UI_KEY_DOWN] = "Flèche bas", [UI_KEY_LEFT] = "Flèche gauche",
    [UI_KEY_RIGHT] = "Flèche droite",
    [UI_KEY_MOUSE_L] = "Souris gauche", [UI_KEY_MOUSE_R] = "Souris droit", [UI_KEY_MOUSE_M] = "Souris milieu",
    [UI_KEY_MOUSE_X1] = "Souris 4", [UI_KEY_MOUSE_X2] = "Souris 5",
    [UI_KEY_ENTER] = "Entrée", [UI_KEY_BACKSPACE] = "Retour arrière", [UI_KEY_RSHIFT] = "Maj droite",
    [UI_KEY_RCTRL] = "Ctrl droite", [UI_KEY_LALT] = "Alt", [UI_KEY_CAPSLOCK] = "Verr. maj", [UI_KEY_INSERT] = "Inser",
    [UI_KEY_DELETE] = "Suppr", [UI_KEY_HOME] = "Origine", [UI_KEY_END] = "Fin", [UI_KEY_PAGEUP] = "Page préc.",
    [UI_KEY_PAGEDOWN] = "Page suiv.", [UI_KEY_NUM_FMT] = "Pavé num. %s",
    [UI_KEY_WHEEL_UP] = "Molette haut", [UI_KEY_WHEEL_DOWN] = "Molette bas",
    [UI_PAD_SOUTH] = "Bouton du bas", [UI_PAD_EAST] = "Bouton de droite", [UI_PAD_WEST] = "Bouton de gauche",
    [UI_PAD_NORTH] = "Bouton du haut", [UI_PAD_LSTICK] = "Stick gauche", [UI_PAD_RSTICK] = "Stick droit",
    [UI_PAD_L] = "Bumper gauche", [UI_PAD_R] = "Bumper droit", [UI_PAD_START] = "Start", [UI_PAD_BACK] = "Retour",
    [UI_PAD_DPAD_LEFT] = "Croix gauche", [UI_PAD_DPAD_UP] = "Croix haut", [UI_PAD_DPAD_RIGHT] = "Croix droite",
    [UI_PAD_DPAD_DOWN] = "Croix bas", [UI_PAD_ZL] = "Gâchette gauche", [UI_PAD_ZR] = "Gâchette droite",
    [UI_PAD_LPADDLE1] = "Bouton dorsal gauche", [UI_PAD_RPADDLE1] = "Bouton dorsal droit",
    [UI_PAD_LPADDLE2] = "Bouton dorsal gauche 2", [UI_PAD_RPADDLE2] = "Bouton dorsal droit 2", [UI_PAD_TOUCHPAD] = "Pavé tactile",
    [UI_PAD_CROSS] = "Croix", [UI_PAD_CIRCLE] = "Rond", [UI_PAD_SQUARE] = "Carré", [UI_PAD_TRIANGLE] = "Triangle",

    [UI_MENU_MENU_LANG] = "Langue des paramètres", [UI_MENU_MENU_LANG_DESC] = "Définit la langue du menu des paramètres et de l'incrustation de performances. Langue du système suit "
                             "la langue de votre système si le menu la propose, et l'anglais sinon.",
    [UI_MENU_MENU_LANG_AUTO] = "Langue du système",
    [UI_MENU_THEME] = "Thème du menu", [UI_MENU_THEME_DK] = "Donkey Kong", [UI_MENU_THEME_CLASSIC] = "Classique",
    [UI_MENU_THEME_DESC] = "Choisissez le thème Donkey Kong ou le thème classique vert et or.",
    [UI_MENU_HINT] = "Indication au démarrage", [UI_MENU_HINT_TEXT] = "F1 ou Moins + Plus : paramètres et Quitter le jeu",
    [UI_MENU_STALE_BUILD] = "Ce jeu a été compilé avec %s ; l'installation est en %s. Relancez l'installation pour mettre le jeu à jour.",
    [UI_MENU_HINT_DESC] = "Indique pendant quelques secondes comment ouvrir le menu des paramètres au lancement du jeu.",

    [UI_MENU_ADV_WARNING] = "Ces réglages servent aux tests et au dépannage. Ne les modifiez que si vous savez pourquoi.",
    [UI_MENU_GROUP_SCHED] = "Ordonnancement", [UI_MENU_GROUP_SHADERS] = "Shaders et pipelines",
    [UI_MENU_GROUP_TEXMEM] = "Textures et mémoire", [UI_MENU_GROUP_FIXES] = "Correctifs de rendu",
    [UI_MENU_GROUP_VULKAN] = "Vulkan", [UI_MENU_GROUP_DIAG] = "Diagnostic",
    [UI_MENU_ASYNC_PREEMPT] = "Préemption des cœurs virtuels",
    [UI_MENU_ASYNC_PREEMPT_DESC] = "Permet à un thread du jeu d'en interrompre un autre sur le même cœur virtuel.",
    [UI_MENU_PREEMPT_OFF] = "Désactivé", [UI_MENU_PREEMPT_ON] = "Activé", [UI_MENU_PREEMPT_INHERIT] = "Héritage uniquement",
    [UI_MENU_REPLAY_ASYNC] = "Préparation des images GPU sur son propre thread",
    [UI_MENU_REPLAY_ASYNC_DESC] = "Prépare les images pour le GPU sur un thread séparé au lieu du thread du jeu. Ajoute jusqu'à une image de latence.",
    [UI_MENU_REPLAY_THREADS] = "Threads d'enregistrement des grandes passes de rendu",
    [UI_MENU_REPLAY_THREADS_DESC] = "Enregistre les appels de dessin des grandes passes de rendu sur ce nombre de threads simultanément. Automatique utilise 6 threads à partir de 12 processeurs logiques et 4 pour 6 à 11 (sur AMD, uniquement les cartes dédiées, avec le pilote propriétaire ou RADV, où cela a été mesuré) ; Désactivé les enregistre sur un seul thread. Plus rapide dans les zones chargées sur les CPU à nombreux cœurs.",
    [UI_MENU_TIMER_1MS] = "Minuteur Windows de 1 ms",
    [UI_MENU_TIMER_1MS_DESC] = "Porte la résolution du minuteur système à 1 ms pour un rythme d'images plus stable.",
    [UI_MENU_PIPE_WAIT] = "Gestion des dessins en attente",
    [UI_MENU_PIPE_WAIT_DESC] = "Par défaut conserve l'ordonnancement actuel avec un worker réservé aux dessins en attente ; Ancien (draw) utilise l'ordonnancement précédent.",
    [UI_MENU_PIPE_WAIT_DEFAULT] = "Par défaut", [UI_MENU_PIPE_WAIT_DRAW] = "Ancien (draw)",
    [UI_MENU_PIPE_SKIP] = "Dessins ignorés pendant la création d'un pipeline",
    [UI_MENU_PIPE_SKIP_DESC] = "Quels dessins sont abandonnés au lieu d'attendre leur pipeline.",
    [UI_MENU_PIPE_SKIP_STRICT] = "Strict", [UI_MENU_PIPE_SKIP_ANY] = "Tous",
    [UI_MENU_PIPE_SKIP_FULLSCREEN] = "Passes plein écran",
    [UI_MENU_LIB_PREBUILD] = "Précompilation des bibliothèques d'étapes",
    [UI_MENU_LIB_PREBUILD_DESC] = "Crée à l'avance, en arrière-plan, les bibliothèques d'étapes de shaders.",
    [UI_MENU_LIB_PREBUILD_THREADS] = "Threads de précompilation des bibliothèques d'étapes",
    [UI_MENU_LIB_PREBUILD_THREADS_DESC] = "Threads utilisés pour la précompilation ; Automatique choisit un nombre d'après votre CPU.",
    [UI_MENU_PIPE_PREBUILD] = "Précompilation des pipelines",
    [UI_MENU_PIPE_PREBUILD_DESC] = "Crée à l'avance les pipelines connus.",
    [UI_MENU_PREWARM_XLATE] = "Préchauffage du traducteur",
    [UI_MENU_PREWARM_XLATE_DESC] = "Threads qui traduisent les shaders connus au démarrage ; Automatique prend la moitié des threads du CPU, 16 au maximum.",
    [UI_MENU_GPL] = "Bibliothèque de pipelines graphiques",
    [UI_MENU_GPL_DESC] = "Utilise l'extension de bibliothèque de pipelines Vulkan ; désactivez-la si votre pilote se comporte mal avec elle.",
    [UI_MENU_ASTC] = "Décodage des textures ASTC", [UI_MENU_ASTC_DESC] = "Où les textures compressées ASTC sont décodées.",
    [UI_MENU_ASTC_AUTO] = "Automatique", [UI_MENU_ASTC_GPU] = "Shader GPU", [UI_MENU_ASTC_NATIVE] = "Natif",
    [UI_MENU_ASTC_CPU] = "CPU",
    [UI_MENU_MEMORY] = "Mode de mémoire GPU", [UI_MENU_MEMORY_DESC] = "Comment la mémoire du jeu est partagée avec le GPU.",
    [UI_MENU_MEMORY_AUTO] = "Automatique", [UI_MENU_MEMORY_IMPORT] = "Import", [UI_MENU_MEMORY_MIRROR] = "Miroir",
    [UI_MENU_MEMORY_VERIFY] = "Vérification",
    [UI_MENU_TEX_ALIAS] = "Alias de textures", [UI_MENU_TEX_ALIAS_DESC] = "Une nouvelle texture créée sur la mémoire d'une texture active démarre avec ce contenu au lieu d'être vide.",
    [UI_MENU_TEX_VRAM_PRESSURE] = "Limite de mémoire des textures", [UI_MENU_TEX_VRAM_PRESSURE_DESC] = "Pourcentage de mémoire vidéo au-delà duquel les textures libérées par le jeu sont abandonnées (elles reviennent du stockage quand elles sont de nouveau utilisées). 0 les conserve.",
    [UI_MENU_ASTC_BC] = "Compresser l'ASTC en BC3", [UI_MENU_ASTC_BC_DESC] = "Avec le décodeur GPU : réencode les textures ASTC décodées en BC3, pour un quart de la mémoire vidéo. Pour les GPU de 4 Go ou moins ; les textures paraissent légèrement plus en blocs.",
    [UI_MENU_LOD_GUARD] = "Protection LOD", [UI_MENU_LOD_GUARD_DESC] = "Évite que des objets clignotent au mauvais endroit ou qu'un arrière-plan lointain soit plat pendant une image, en attendant que le jeu ait fini de réécrire les données de niveau de détail avant que le GPU ne les lise.",
    [UI_MENU_FIX_C0] = "Correctif du tampon de constantes",
    [UI_MENU_FIX_C0_DESC] = "Remplit la banque de constantes c0 réservée au pilote (tailles de stockage, taille de dispatch, taille de point, instance de base) au lieu de lire des zéros.",
    [UI_MENU_FIX_ZERO] = "Mettre à zéro la nouvelle mémoire GPU",
    [UI_MENU_FIX_ZERO_DESC] = "Les nouveaux pools de mémoire GPU démarrent remplis de zéros, comme la mémoire de la Switch.",
    [UI_MENU_LIST_RESTART] = "Redémarrage de primitive sur les listes",
    [UI_MENU_LIST_RESTART_DESC] = "Applique le redémarrage de primitive du jeu aux dessins en liste de triangles, comme le fait la Switch. Sans cela, les indices de redémarrage sont dessinés comme des sommets : de longs triangles étirés, par exemple sur la carte. Nécessite un GPU avec primitiveTopologyListRestart.",
    [UI_MENU_BIND_SKIP] = "Ignorer les liaisons répétées",
    [UI_MENU_BIND_SKIP_DESC] = "Optimisation : ignore les liaisons qui n'ont pas changé.",
    [UI_MENU_SHADER_MEMO] = "Mémo des shaders", [UI_MENU_SHADER_MEMO_DESC] = "Optimisation : mémorise les recherches de shaders.",
    [UI_MENU_PIPE_MEMO] = "Mémo des pipelines", [UI_MENU_PIPE_MEMO_DESC] = "Optimisation : réutilise le pipeline du dessin précédent lorsque son état se répète.",
    [UI_MENU_TEX_MEMO] = "Mémo des liaisons de textures", [UI_MENU_TEX_MEMO_DESC] = "Optimisation : mémorise les descripteurs de textures entre les dessins.",
    [UI_MENU_DESC_TEMPLATE] = "Modèles de descripteurs",
    [UI_MENU_DESC_TEMPLATE_DESC] = "Optimisation : met à jour les descripteurs par lots.",
    [UI_MENU_PUSH_SKIP] = "Ignorer les push constants répétées",
    [UI_MENU_PUSH_SKIP_DESC] = "Optimisation : ignore les push constants qui n'ont pas changé.",
    [UI_MENU_SPLIT_DRAWS] = "Soumission GPU anticipée",
    [UI_MENU_SPLIT_DRAWS_DESC] = "Soumet le travail GPU par parties tous les N dessins entre les passes pour que le GPU démarre plus tôt ; 0 désactive l'option.",
    [UI_MENU_VK_VALIDATION] = "Couche de validation",
    [UI_MENU_VK_VALIDATION_DESC] = "Vérifie chaque appel Vulkan et ralentit fortement le jeu.",
    [UI_MENU_VK_VALIDATION_MISSING] = "La couche de validation n'est pas installée.",
    [UI_MENU_VK_DYN_VERTEX] = "État de sommets dynamique",
    [UI_MENU_VK_DYN_VERTEX_DESC] = "Force l'activation ou la désactivation de l'entrée de sommets dynamique ; la valeur par défaut dépend du GPU.",
    [UI_MENU_VK_DYN_A2C] = "Alpha to coverage dynamique",
    [UI_MENU_VK_DYN_A2C_DESC] = "Force l'activation ou la désactivation de l'alpha to coverage dynamique. Par défaut : désactivé sur le pilote d'AMD pour RDNA 2 et "
                                "antérieurs, qui dessine les personnages en noir avec cette option, activé ailleurs.",
    [UI_MENU_VK_SUBGROUP_PIN] = "Fixer la taille de sous-groupe", [UI_MENU_VK_SUBGROUP_PIN_DESC] = "Fixe la taille de sous-groupe des shaders.",
    [UI_MENU_TRACE] = "Journal de performances", [UI_MENU_TRACE_DESC] = "Écrit les temps des images dans un fichier.",
    [UI_MENU_FLIGHT] = "Enregistreur de vol",
    [UI_MENU_FLIGHT_DESC] = "Conserve un court historique et l'enregistre lorsqu'une image se fige.",
    [UI_MENU_FLIGHT_SPIKE_MS] = "Seuil de blocage (ms)",
    [UI_MENU_FLIGHT_SPIKE_MS_DESC] = "Temps d'image à partir duquel on considère qu'il y a un blocage.",
    [UI_MENU_INPUT_RECORD] = "Enregistrement des entrées",
    [UI_MENU_INPUT_RECORD_DESC] = "Écrit vos entrées dans un fichier pour les rapports de bug.",
    [UI_MENU_OPEN_LOG] = "Ouvrir le dossier des journaux", [UI_MENU_OPEN_LOG_DESC] = "Affiche le dossier contenant les fichiers journaux.",
    [UI_MENU_COPY_INFO] = "Copier les infos système",
    [UI_MENU_COPY_INFO_DESC] = "Copie dans le presse-papiers le GPU, le pilote, le CPU, la RAM et les réglages modifiés.",
    [UI_MENU_SAVE_REPORT] = "Enregistrer un rapport de bug",
    [UI_MENU_SAVE_REPORT_DESC] = "Écrit un zip contenant les infos système, les journaux et les réglages dans le dossier reports à côté de dkb.exe et l'affiche. Joignez-le à un ticket GitHub.",
    [UI_MENU_SAVE_REPORT_DONE] = "Enregistré",
    [UI_MENU_COPY_INFO_DONE] = "Copié", [UI_MENU_ACTION_FAILED] = "échec",
    [UI_MENU_RESET] = "Rétablir tous les paramètres par défaut", [UI_MENU_RESET_DESC] = "S'applique à tous les onglets.",
    [UI_MENU_RESET_CONFIRM] = "Rétablir tous les paramètres par défaut ?", [UI_MENU_RESET_YES] = "Rétablir",
    [UI_MENU_RESET_NO] = "Annuler",
    [UI_MENU_TAB_MODS] = "Mods",
    [UI_MENU_MODS_NOTE] = "Les changements s'appliquent au prochain démarrage. Cliquez sur un mod ou appuyez sur A pour l'activer ou le désactiver ; gauche et droite le déplacent dans l'ordre, et le premier mod l'emporte lorsque deux mods partagent un fichier.",
    [UI_MENU_MODS_EMPTY] = "Aucun mod pour l'instant. Placez chaque mod dans son propre dossier à l'intérieur du dossier mods à côté de dkb.exe (Ouvrir le dossier des mods ci-dessous), puis redémarrez le jeu. Voir docs/mods.md.",
    [UI_MENU_MODS_OFF] = "Les mods sont désactivés (DKB_ROMFS_MODS=0).",
    [UI_MENU_MODS_OPEN] = "Ouvrir le dossier des mods",
    [UI_MENU_MODS_OPEN_DESC] = "Affiche le dossier des mods à côté de dkb.exe, et le crée s'il est absent.",
    [UI_MENU_MODS_LOOSE] = "Fichiers isolés",
    [UI_MENU_MODS_BY] = "par %s", [UI_MENU_MODS_FILES] = "%u fichiers",
    [UI_MENU_MODS_OVERRIDDEN] = "%u remplacés par des mods supérieurs",
    [UI_MENU_MODS_PATCHES] = "les patchs de code nécessitent l'installation",
    [UI_MENU_MODS_DETAIL] = "%u remplacés, %u ajoutés. Dossier : %s (disposition %s).",
    [UI_MENU_TAB_DEBUG] = "Débogage",
    [UI_MENU_DBG_NOTE] = "Pour les tests et les rapports de bug : affiché car debug_menu est activé dans dkb.ini (ou DKB_DEBUG_MENU=1). Modifier un réglage ici peut rendre le jeu plus lent ou instable.",
    [UI_MENU_DBG_GROUP_LIVE] = "Valeurs en direct",
    [UI_MENU_DBG_GROUP_SWITCHES] = "Options de débogage",
    [UI_MENU_DBG_GROUP_ACTIONS] = "Rapport",
    [UI_MENU_DBG_FPS] = "Fréquence d'images",
    [UI_MENU_DBG_FRAME] = "Temps d'image",
    [UI_MENU_DBG_REPLAY] = "Temps de relecture",
    [UI_MENU_DBG_DRAWS] = "Dessins par image",
    [UI_MENU_DBG_PIPES_BUILT] = "Pipelines créés",
    [UI_MENU_DBG_PIPES_QUEUED] = "Pipelines en file",
    [UI_MENU_DBG_PIPES_DESC] = "Pipelines graphiques créés depuis la première ouverture de cet onglet pendant cette session (les compteurs tournent tant que cet onglet ou l'incrustation complète est affiché).",
    [UI_MENU_DBG_COUNTER_DESC] = "Lecture seule ; actualisé tant que cet onglet est ouvert.",
    [UI_MENU_DBG_STALLS] = "Blocages",
    [UI_MENU_DBG_STALLS_DESC] = "Nombre de fois où le chien de garde de blocage n'a vu aucune image affichée pendant le délai du vidage de blocage ; chacun a un vidage dans le journal.",
    [UI_MENU_DBG_PROFILE] = "Profil de l'appareil",
    [UI_MENU_DBG_MODS] = "Mods actifs",
    [UI_MENU_DBG_BUILD] = "Version du jeu",
    [UI_MENU_DBG_FIX_VS_FAULT] = "Saut du light-quad",
    [UI_MENU_DBG_FIX_VS_FAULT_ALL] = "Tous les GPU",
    [UI_MENU_DBG_FIX_VS_FAULT_DESC] = "Le saut de l'étape de sommets qui fait planter les GPU NVIDIA dans la descente du Monde de neige (docs/dkb-testing.md). Tous les GPU l'exécute partout, pour comparer avec une perte de périphérique AMD.",
    [UI_MENU_DBG_STALL_DUMP] = "Délai du vidage de blocage",
    [UI_MENU_DBG_STALL_DUMP_DESC] = "Secondes sans image affichée avant que le journal reçoive le vidage de l'ordonnanceur. 0 désactive l'option.",

    [UI_MENU_OV_FPS] = "%.0f FPS", [UI_MENU_OV_FPS_FG] = "%.0f (%.0f) FG", [UI_MENU_OV_FRAME_MS] = "%.1f ms", [UI_MENU_OV_GAME_PCT] = "jeu %.0f%%",
    [UI_MENU_OV_MAX_MS] = "max %.1f ms",
    [UI_MENU_OV_GPU] = "GPU", [UI_MENU_OV_CPU] = "CPU", [UI_MENU_OV_RAM] = "RAM", [UI_MENU_OV_VRAM] = "VRAM",
    [UI_MENU_OV_TEMP] = "Température", [UI_MENU_OV_POWER] = "Puissance", [UI_MENU_OV_CLOCK] = "Fréquence",
    [UI_MENU_OV_NONE] = "-",
    [UI_MENU_OV_REPLAY] = "Préparation GPU", [UI_MENU_OV_GPU_TIME] = "GPU occupé par image",
    [UI_MENU_OV_PIPE_WAIT] = "Attentes de pipeline",
    [UI_MENU_OV_SHADER_WAIT] = "Attentes de shader", [UI_MENU_OV_TEX_UPLOADS] = "Envois de textures",
    [UI_MENU_OV_PART_GAME] = "Jeu", [UI_MENU_OV_PART_TEX] = "Attentes de texture", [UI_MENU_OV_PART_FENCE] = "Attentes GPU",
    [UI_MENU_OV_PART_PRESENT] = "Attentes d'affichage", [UI_MENU_OV_PART_PACE] = "Limite d'images",
    [UI_MENU_OV_FMT_PCT] = "%.0f%%", [UI_MENU_OV_FMT_TEMP] = "%.0f °C", [UI_MENU_OV_FMT_POWER] = "%.0f W",
    [UI_MENU_OV_FMT_MHZ] = "%.0f MHz", [UI_MENU_OV_FMT_GB] = "%.1f Go", [UI_MENU_OV_FMT_GB_OF] = "/ %.1f Go",
    [UI_MENU_OV_GAME_GB] = "jeu %.1f Go", [UI_MENU_OV_FMT_MS] = "%.2f ms", [UI_MENU_OV_PER_FRAME] = "%.1f par image",
    [UI_MENU_OV_WINDOW] = "Fenêtre", [UI_MENU_OV_OUTPUT] = "Image du jeu", [UI_MENU_OV_SCENE] = "Scène 3D",
    [UI_MENU_OV_SCALING] = "Mise à l'échelle", [UI_MENU_OV_LIMIT] = "Limite d'images", [UI_MENU_OV_PRESENT] = "Affichage",
    [UI_MENU_OV_GAME_TIMING] = "Cadence du jeu",
    [UI_MENU_OV_FMT_SIZE] = "%ux%u", [UI_MENU_OV_FMT_SCENE] = "%ux%u, %.0f%%",
    [UI_MENU_OV_FMT_UPSCALE] = "%ux%u -> %ux%u",
    [UI_MENU_OV_NO_UPSCALER] = "aucun upscaler",
    [UI_MENU_OV_FMT_SHARP] = "%s, netteté %d%%", [UI_MENU_OV_SCALE_NONE] = "aucune (1:1)",
    [UI_MENU_OV_SCALE_BILINEAR] = "bilinéaire",
};

// German menu text.
static const char *const text_de[UI_TEXT_COUNT] = {
    [UI_MENU_SPLASH_STARTING] = "WIRD GESTARTET", [UI_MENU_SPLASH_SHADERS] = "SHADER WERDEN VORBEREITET",
    [UI_MENU_SPLASH_PIPELINES] = "PIPELINES WERDEN ERSTELLT", [UI_MENU_SPLASH_GAME] = "SPIEL WIRD GESTARTET",
    [UI_MENU_SPLASH_COUNT_SHADERS] = "%s von %s Shadern", [UI_MENU_SPLASH_COUNT_PIPELINES] = "%s von %s Pipelines",
    [UI_MENU_SPLASH_LEFT_SECONDS] = "noch etwa %d s für diesen Schritt",
    [UI_MENU_SPLASH_LEFT_MINUTES] = "noch etwa %d min für diesen Schritt",
    [UI_MENU_SPLASH_VERSION] = "v%s  \xc2\xb7  Spiel %s",
    [UI_MENU_SPLASH_TIP_FULLSCREEN] = "Mit F11 wechselst du zwischen Fenster und Vollbild.",
    [UI_MENU_SPLASH_TIP_SETTINGS] = "Im Spiel öffnest du die Einstellungen mit F1 oder Esc, am Gamepad mit der Home-Taste.",
    [UI_MENU_SPLASH_TIP_OVERLAY] = "Im Spiel zeigt F10 die Leistungsanzeige.",
    [UI_MENU_SPLASH_TIP_GRAPHICS] = "Hochskalierung und HDR findest du in den Einstellungen unter „Grafik“.",
    [UI_MENU_SPLASH_TIP_FRAME_RATE] = "Bildratenlimit und Frame Generation findest du in den Einstellungen unter „Anzeige“.",
    [UI_MENU_SPLASH_TIP_REMAP] = "Tasten und Buttons kannst du in den Einstellungen unter „Steuerung“ neu belegen.",
    [UI_MENU_SPLASH_TIP_KEPT] = "Was jetzt vorbereitet wird, bleibt erhalten. Die nächsten Starts gehen schneller.",
    [UI_MENU_SPLASH_TIP_TABS] = "In den Einstellungen wechselst du mit Q und E zwischen den Reitern.",
    [UI_MENU_PAD_DEVICE] = "Controller", [UI_MENU_PAD_DEVICE_AUTO_FMT] = "Automatisch: %s",
    [UI_MENU_PAD_DEVICE_DESC] = "Wähle, welcher Controller verwendet wird. Änderungen gelten sofort.\n\n"
        "Bei ausgeschaltetem Koop-Modus können neu verbundene Controller Spieler 1 übernehmen. "
        "Wird der aktive Controller getrennt, übernimmt ein anderer verfügbarer Controller.\n\n"
        "Manuelle Auswahlen gelten sofort. Einzel- und Koop-Modus speichern getrennte Zuordnungen für Spieler 1. "
        "„Automatisch“ beginnt mit einem verfügbaren Controller.\n\n"
        "Tastatur und Maus bleiben verfügbar.",
    [UI_MENU_COOP] = "Koop",
    [UI_MENU_COOP_DESC] = "An: Ein zweiter verbundener Controller kann als Spieler 2 mitspielen.\n\n"
        "Aus: Ein neu verbundener Controller kann als Spieler 1 übernehmen. "
        "Verbinde einen bereits verbundenen Controller neu oder wähle ihn unter „Controller“ aus.",
    [UI_MENU_PAD2_DEVICE] = "Controller für Spieler 2",
    [UI_MENU_PAD2_DEVICE_DESC] = "„Automatisch“ nimmt einen verfügbaren Controller. Eine manuelle Zuordnung reserviert diesen "
        "Controller für Spieler 2, wenn ein anderer Controller als Spieler 1 spielen kann. "
        "Spieler 1 hat Vorrang, wenn beide Zuordnungen denselben Controller nennen.",
    [UI_MENU_PAD2_NEEDS_COOP] = "Benötigt Koop",
    [UI_MENU_PAD_SHORTCUTS] = "Controller-Kurzbefehle",
    [UI_MENU_PAD_SHORTCUTS_DESC] = "An: Plus + Minus oder Guide/Home öffnet die Einstellungen, L3 + R3 schaltet die "
        "Leistungsanzeige weiter.\n\n"
        "Aus: Der Controller hat keine Kurzbefehle und jede Taste geht ans Spiel (nützlich am Steam Deck, dessen eigene "
        "Kurzbefehle diese Tasten nutzen). F1 auf der Tastatur öffnet weiterhin die Einstellungen.",
    [UI_MENU_PAD_FULLSCREEN_HOLD] = "Kurzbefehl für Vollbild (halten)",
    [UI_MENU_PAD_FULLSCREEN_HOLD_DESC] = "Aus: Plus + Minus öffnet oder schließt die Einstellungen.\n\n"
        "An: Halte Plus + Minus 0,5 Sekunden gedrückt, um stattdessen den Vollbildmodus umzuschalten.\n\n"
        "Guide/Home und F1 auf der Tastatur funktionieren in beiden Modi weiterhin.",
    [UI_MENU_SHORTCUT_SETTINGS_COMBO_DESC] = "Drücke die angezeigten Belegungen für Plus und Minus gleichzeitig, "
        "um die Einstellungen zu öffnen oder zu schließen.\n\n"
        "Dieser Kurzbefehl folgt der aktuellen Tastenbelegung.\n\nTastaturäquivalent: F1.",
    [UI_MENU_SHORTCUTS] = "Kurzbefehle",
    [UI_MENU_SHORTCUT_READONLY] = "Kurzbefehle (nur lesbar)",
    [UI_MENU_SHORTCUT_SETTINGS] = "Einstellungsmenü öffnen",
    [UI_MENU_SHORTCUT_SETTINGS_DESC] = "Drücke die Guide- oder Home-Taste, um die Einstellungen zu öffnen oder zu schließen.\n\n"
        "Tastaturäquivalent: F1.\n\nDer Client oder das Betriebssystem muss diese Taste an das Spiel weitergeben.",
    [UI_MENU_SHORTCUT_FULLSCREEN] = "Vollbild umschalten",
    [UI_MENU_SHORTCUT_FULLSCREEN_DESC] = "Halte beide angezeigten Tasten 0,5 Sekunden gleichzeitig gedrückt, "
        "um den Vollbildmodus umzuschalten.\n\nLasse beide los, bevor du es wiederholst.\n\nTastaturäquivalent: F11.",
    [UI_MENU_SHORTCUT_PERFORMANCE] = "Leistungsdaten umschalten",
    [UI_MENU_SHORTCUT_PERFORMANCE_DESC] = "Drücke beide Stick-Klick-Belegungen gleichzeitig, um die Leistungsdaten "
        "durchzuschalten: Aus, FPS, Voll, dann Aufschlüsselung.\n\n"
        "Dieser Kurzbefehl folgt der aktuellen Belegung der Stick-Klicks.\n\nTastaturäquivalent: F10.",
    [UI_MENU_PAD_CONNECTED] = "Verbunden",
    [UI_MENU_PAD_WAITING] = "Verbinde einen Controller, um fortzufahren",
    [UI_MENU_PAD_NONE] = "Kein Controller verbunden",
    [UI_MENU_PAD_SAVED] = "Gespeicherter Controller",
    SWKBD("Texteingabe", "Gib einen Namen ein", "Pferd", "OK", "Abbrechen", "Controller: A = OK, B = Abbrechen"),

    [UI_MENU_TITLE] = "Einstellungen",
    [UI_MENU_TAB_DISPLAY] = "Anzeige", [UI_MENU_TAB_GRAPHICS] = "Grafik",
    [UI_MENU_TAB_GAME] = "Spiel", [UI_MENU_TAB_SOUND] = "Ton",
    [UI_MENU_TAB_CONTROLS] = "Steuerung", [UI_MENU_TAB_MENU] = "Menü", [UI_MENU_TAB_ADVANCED] = "Erweitert",
    [UI_MENU_TAB_AMIIBO] = "Amiibo",
    [UI_MENU_CONTINUE] = "Weiter", [UI_MENU_QUIT] = "Spiel beenden",
    [UI_MENU_ON] = "An", [UI_MENU_OFF] = "Aus", [UI_MENU_AUTO] = "Automatisch", [UI_MENU_IS_DEFAULT] = "Standard",
    [UI_MENU_AFTER_RESTART] = "Neustart erforderlich", [UI_MENU_SET_BY_ENV] = "Durch Umgebungsvariable festgelegt",
    [UI_MENU_SAVE_FAILED] = "Einstellungen konnten nicht gespeichert werden",
    [UI_MENU_VERSION] = "DKB Recomp %s, Spiel %s",
    [UI_MENU_SUPPORT] = "Unterstütze das Projekt: ko-fi.com/lucasblippng",

    [UI_MENU_FULLSCREEN] = "Vollbild", [UI_MENU_FULLSCREEN_DESC] = "Das Spiel füllt den Bildschirm. Mit F11 schaltest du um.",
    [UI_MENU_WINDOW_MODE] = "Fenstermodus",
    [UI_MENU_WINDOW_MODE_DESC] = "F11 wechselt zwischen „Fenster“ und dem zuletzt verwendeten Vollbildmodus.",
    [UI_MENU_WINDOW_MODE_WINDOWED] = "Fenster", [UI_MENU_WINDOW_MODE_BORDERLESS] = "Randlos",
    [UI_MENU_WINDOW_MODE_FULLSCREEN] = "Vollbild",
    [UI_MENU_WINDOW_SIZE] = "Fenstergröße", [UI_MENU_WINDOW_SIZE_DESC] = "Legt die Größe des Desktop-Fensters im Fenstermodus fest.",
    [UI_MENU_WINDOW_SIZE_CUSTOM] = "Benutzerdefiniert",
    [UI_MENU_WINDOWED_ONLY] = "Nur im Fenstermodus verfügbar",
    [UI_MENU_PRESENT] = "Bildsynchronisation", [UI_MENU_PRESENT_DESC] = "VSync wartet auf die Aktualisierung der Anzeige.\n"
                             "Mailbox zeigt bei jeder Aktualisierung das neueste fertige Bild, sofern unterstützt.\n"
                             "Immediate sendet Bilder, sobald sie fertig sind, und kann Tearing verursachen.",
    [UI_MENU_PRESENT_MAILBOX] = "Mailbox", [UI_MENU_PRESENT_VSYNC] = "VSync", [UI_MENU_PRESENT_IMMEDIATE] = "Immediate",
    [UI_MENU_PRESENT_IN_USE] = "aktiv: %s",
    [UI_MENU_FRAME_GEN] = "Frame Generation (experimentell)",
    [UI_MENU_FRAME_GEN_DESC] = "Zeigt zwischen je zwei Bildern des Spiels errechnete Bilder für flüssigere Bewegung, "
                               "auf Kosten einer leichten Eingabeverzögerung. "
                               "Schnelle Bewegungen und Kameraschnitte können Artefakte zeigen.\n\n"
                               "Aus: nur die eigenen Bilder des Spiels, keine zusätzliche Verzögerung. Automatisch: ein Bild für jede "
                               "Aktualisierung der Anzeige, ein Spielbild später gezeigt. 2x bis 8x: so viele Bilder pro Spielbild, "
                               "aber nicht mehr, als die Anzeige darstellen kann.\n\n"
                               "Dafür muss die Bildsynchronisation auf Mailbox oder Immediate stehen. "
                               "Errechnete Bilder entfallen nach einem Ruckler und wenn das nächste Spielbild schon bereitsteht.",
    [UI_MENU_FRAME_GEN_2X] = "2x", [UI_MENU_FRAME_GEN_3X] = "3x", [UI_MENU_FRAME_GEN_4X] = "4x", [UI_MENU_FRAME_GEN_5X] = "5x",
    [UI_MENU_FRAME_GEN_6X] = "6x", [UI_MENU_FRAME_GEN_7X] = "7x", [UI_MENU_FRAME_GEN_8X] = "8x",
    [UI_MENU_FRAME_GEN_VSYNC] = "mit VSync inaktiv",
    [UI_MENU_FRAME_GEN_BY] = "Frame Generation durch",
    [UI_MENU_FRAME_GEN_BY_DESC] = "„Integriert“ erzeugt die Bilder allein aus dem Bild. AMD FSR 3.1 nutzt zusätzlich Tiefe und "
                                  "Bewegung der Szene sowie einen optischen Fluss, was mehr GPU-Zeit kostet. NVIDIA DLSS nutzt "
                                  "dieselben Eingaben mit DLSS Frame Generation, auf einer RTX 40 oder neuer "
                                  "(NGX entscheidet; nur Windows). "
                                  "Beide erzeugen nur 2x-Bilder.\n\n"
                                  "Beide benötigen einen temporalen Upscaler (DLSS, FSR 3.1 oder FSR 4), bei dem das 3D-Bild "
                                  "kleiner als die Ausgabe gezeichnet wird; ein Bild, das sie nicht erzeugen können, "
                                  "wird durch das integrierte ersetzt.\n\n"
                                  "AMD FSR 4 (ML) erzeugt sie mit der Frame Generation auf Basis von maschinellem Lernen von AMD, "
                                  "aus einem Paket, das du aus deiner eigenen Kopie von AMDs Bibliothek erstellst "
                                  "(docs/dkb-framegen.md). Es benötigt denselben Upscaler und "
                                  "einen Neustart, nachdem es erstmals gewählt wurde.",
    [UI_MENU_FRAME_GEN_BUILTIN] = "Integriert", [UI_MENU_FRAME_GEN_FSR3] = "AMD FSR 3.1", [UI_MENU_FRAME_GEN_FSR4] = "AMD FSR 4 (ML)",
    [UI_MENU_FRAME_GEN_DLSS] = "NVIDIA DLSS",
    [UI_MENU_FRAME_GEN_BY_NEEDS] = "benötigt DLSS, FSR 3.1 oder FSR 4 mit 3D unterhalb der Ausgabegröße",
    [UI_MENU_MIRROR_BUDGET] = "Mirror-Speicherlimit",
    [UI_MENU_MIRROR_BUDGET_DESC] = "Eine Obergrenze für den Videospeicher, den die Kopien des Spielspeichers "
                                   "(GPU-Speichermodus: Mirror) zusammen belegen, damit auf einer kleinen Karte Platz für Texturen bleibt. "
                                   "„Automatisch“ erlaubt ein Viertel der Karte, höchstens 3 GiB, und ein Achtel bei Karten mit 4,5 GiB oder weniger. "
                                   "Speicher, dem eine Kopie verweigert wurde, liest die GPU stattdessen aus dem Systemspeicher. "
                                   "Probiere es aus, wenn das Spiel auf einer Karte mit 8 GB oder weniger nach einer Weile langsamer wird.",
    [UI_MENU_MIRROR_BUDGET_NONE] = "Kein Limit", [UI_MENU_FMT_MIB] = "%s MiB",
    [UI_MENU_LOD_BIAS] = "Texturdetails beim Hochskalieren (experimentell)",
    [UI_MENU_LOD_BIAS_AMD] = "AMD-Regel",
    [UI_MENU_LOD_BIAS_DESC] = "Bei FSR 3.1, FSR 4 oder DLSS und einer 3D-Szenenauflösung, die nicht „Voll“ ist, werden Texturen "
                              "für das kleine Bild gewählt und bleiben nach dem Hochskalieren weich.\n\n"
                              "Aus: die eigenen Texturdetails des Spiels. Automatisch: Texturen werden für die hochskalierte Größe gewählt, "
                              "daher sind Flächen und Text darauf schärfer; feine Muster können stärker flimmern. "
                              "AMD-Regel: eine Stufe schärfer als „Automatisch“, wie in AMDs FSR-Dokumentation empfohlen; "
                              "feine Muster können noch stärker flimmern. Wirkt nicht mit dem spieleigenen Upscaler.\n\n"
                              "Gilt nach einem Neustart.",
    [UI_MENU_GPU] = "Grafikkarte", [UI_MENU_GPU_DESC] = "Wähle, welche Grafikkarte das Spiel ausführt. "
                                                       "Nimm „Automatisch“, außer du brauchst eine bestimmte Karte.",
    [UI_MENU_GPU_AUTO] = "Automatisch",
    [UI_MENU_PERF_OVERLAY] = "Leistungsanzeige",
    [UI_MENU_PERF_OVERLAY_DESC] = "Zeigt oben rechts die FPS. „Zähler“ zeigt sie als große Zahl ohne Hintergrund. "
                                  "„Voll“ zeigt zusätzlich ein Frametime-Diagramm und Hardwaredaten. "
                                  "„Aufschlüsselung“ teilt jedes Bild im Diagramm in seine Teile auf: die eigene Arbeit des Spiels, "
                                  "die GPU-Bildvorbereitung, die Wartezeiten nach Ursache und das Bildratenlimit. "
                                  "Mit F10 schaltest du zwischen den Modi um.",
    [UI_MENU_PERF_OFF] = "Aus", [UI_MENU_PERF_FPS] = "FPS", [UI_MENU_PERF_FULL] = "Voll", [UI_MENU_PERF_BREAKDOWN] = "Aufschlüsselung",
    [UI_MENU_PERF_COUNTER] = "Zähler",
    // printf format of the overlay line in FPS mode: the frame rate
    [UI_PERF_LINE_FPS] = "%.0f fps",
    [UI_PERF_LINE_FPS_FG] = "%.0f fps (%.0f) FG",
    // the small label beside the number in Counter mode
    [UI_PERF_FPS_LABEL] = "FPS",
    [UI_MENU_RESOLUTION_GROUP] = "Auflösung",
    [UI_MENU_DISPLAY_OUTPUT] = "Bildausgabe",
    [UI_MENU_RENDER_OPTIONS] = "Render-Optionen",
    [UI_MENU_OUTPUT_RES] = "Renderauflösung",
    [UI_MENU_ULTRAWIDE] = "Ultrawide",
    [UI_MENU_ENABLE_ULTRAWIDE] = "Ultrawide aktivieren",
    [UI_MENU_ULTRAWIDE_DESC] = "Erweitert das Sichtfeld des Spiels für 21:9- und 32:9-Displays.",
    [UI_MENU_WIDE_RES] = "Renderauflösung",
    [UI_MENU_WIDE_RES_DESC] = "Legt die Auflösung des Spielbilds fest, bevor es auf dein Display skaliert wird. "
                             "Höhere Auflösungen können schärfer aussehen und brauchen mehr GPU-Leistung und Videospeicher.\n\n"
                             "Aktiviere Ultrawide für 21:9- und 32:9-Optionen.",
    [UI_MENU_HUD_POSITION] = "HUD-Position",
    [UI_MENU_HUD_POSITION_DESC] = "Setze die Anzeigen in den Ecken nahe an die Bildschirmränder oder halte sie in einem "
                                 "zentrierten 16:9-Bereich. Menüs und Zielmarkierungen bleiben zentriert.",
    [UI_MENU_HUD_EDGES] = "Bildschirmränder", [UI_MENU_HUD_CENTERED] = "Zentriert (16:9)",
    [UI_MENU_WIDE_DISABLED] = "Aktiviere zuerst Ultrawide",
    [UI_MENU_OUTPUT_RES_DESC] = "Die Größe, in der das Spiel Bild und Oberfläche zeichnet. Über 1920 x 1080 braucht das Spiel "
                                "mehr Videospeicher und GPU-Zeit. Eine breitere Größe (21:9) erweitert das Sichtfeld der Kamera "
                                "und rückt das HUD in die Ecken des Bildschirms; eine höhere (16:10, Steam Deck) rückt es an den "
                                "oberen und unteren Rand.",
    [UI_MENU_RENDER_SCALE] = "3D-Renderskalierung",
    [UI_MENU_RENDER_SCALE_DESC] = "Größe der 3D-Szene im Verhältnis zur Spielauflösung; das FSR des Spiels skaliert sie auf "
                                  "diese Größe. Über 100 % glättet gezackte Kanten (Supersampling) bei hohen GPU-Kosten.",
    [UI_MENU_RENDER_SCALE_GAME] = "Spiel (83 %)",
    [UI_MENU_SCENE_RES] = "3D-Szenenauflösung",
    [UI_MENU_SCENE_RES_DESC] = "„Auto“ lässt das Spiel seine 3D-Szene je nach Last skalieren, meist auf zwei Drittel der "
                               "Renderauflösung je Seite, und sie dann hochskalieren. „Voll“ zeichnet die 3D-Szene in der ganzen "
                               "Renderauflösung: ein schärferes Bild bei höheren GPU-Kosten, und Upscaler und DLSS werden nicht verwendet. "
                               "Gilt beim nächsten Start.",
    [UI_MENU_SCENE_RES_AUTO] = "Auto (Spiel)", [UI_MENU_SCENE_RES_FULL] = "Voll",
    [UI_MENU_UPSCALER] = "Skalierungsverfahren",
    [UI_MENU_UPSCALER_DESC] = "Was die 3D-Szene des Spiels hochskaliert. „Spieleigenes“ behält den Upscaler des Spiels. "
                              "NVIDIA DLSS (Windows- oder Linux-Build, RTX-GPU, dessen Modell neben dem Spiel: nvngx_dlss.dll "
                              "oder libnvidia-ngx-dlss.so.<version> unter Linux), AMD FSR 3.1, AMD FSR 4 und Intel XeSS "
                              "(libxess.dll neben dkb.exe) ersetzen ihn; DLSS gilt ab dem nächsten Start. "
                              "Wie das fertige Bild danach ins Fenster eingepasst wird, bestimmt der Fensterskalierungsfilter.",
    [UI_MENU_UPSCALER_GAME] = "Spieleigenes", [UI_MENU_UPSCALER_DLSS] = "NVIDIA DLSS",
    [UI_MENU_UPSCALER_FSR3] = "AMD FSR 3.1", [UI_MENU_UPSCALER_FSR4] = "AMD FSR 4", [UI_MENU_UPSCALER_XESS] = "Intel XeSS",
    [UI_MENU_DLSS_NOT_IN_BUILD] = "DLSS benötigt den Windows- oder Linux-Build",
    [UI_MENU_PRESET] = "Leistungsvorgabe",
    [UI_MENU_PRESET_DESC] = "Legt Renderauflösung, Upscaler, Texturkomprimierung und Frame Generation "
                            "für eine PC-Klasse fest. „Empfohlen“ wählt die Stufe nach Grafikspeicher, RAM und Prozessorkernen. "
                            "Von Hand gesetzte Optionen haben Vorrang vor der Vorgabe. Gilt beim nächsten Start.",
    [UI_MENU_PRESET_CUSTOM] = "Benutzerdefiniert", [UI_MENU_PRESET_RECOMMENDED] = "Empfohlen", [UI_MENU_PRESET_MINIMUM] = "1 Minimal",
    [UI_MENU_PRESET_LOW] = "2 Niedrig", [UI_MENU_PRESET_MEDIUM] = "3 Mittel", [UI_MENU_PRESET_HIGH] = "4 Hoch",
    [UI_MENU_PRESET_ULTRA] = "5 Ultra",
    [UI_MENU_PRESET_DECK_ACTIVE] = "Handheld-Profil aktiv",
    [UI_MENU_PRESET_DECK_DESC] = "Das Handheld-Profil (device_profile) bringt eigene Standardwerte mit. Du kannst einzelne "
                                 "Einstellungen anpassen. Um Leistungsvorgaben zu nutzen, setze device_profile auf desktop "
                                 "und starte neu.",
    [UI_MENU_DLSS_MODE] = "Qualitätsmodus des Upscalers",
    [UI_MENU_DLSS_MODE_DESC] = "Wie stark DLSS, FSR 3.1 oder FSR 4 die 3D-Szene hochskalieren: DLAA zeichnet sie in der "
                               "Ausgabegröße, Ultra Performance in einem Drittel davon. Gilt, solange die 3D-Szenenauflösung "
                               "„Auto“ ist. Gilt ab dem nächsten Start.",
    [UI_MENU_DLSS_MODE_DLAA] = "DLAA (nativ)", [UI_MENU_DLSS_MODE_QUALITY] = "Qualität",
    [UI_MENU_DLSS_MODE_BALANCED] = "Ausgewogen", [UI_MENU_DLSS_MODE_PERFORMANCE] = "Leistung",
    [UI_MENU_DLSS_MODE_ULTRA_PERF] = "Ultra Performance",
    [UI_MENU_DLSS_PRESET] = "DLSS-Modell",
    [UI_MENU_DLSS_PRESET_DESC] = "Welches DLSS-Modell hochskaliert. „Automatisch“ nimmt das Transformer-Modell K und bei "
                                 "Ultra Performance L. J und K sind die Transformer-Modelle von DLSS 4, L und M die von DLSS 4.5; "
                                 "M ist schärfer, braucht aber etwa dreimal so viel GPU-Zeit wie K. Gilt beim nächsten Hochskalieren.",
    [UI_MENU_DLSS_PRE_TONEMAP] = "Pre-Tonemap-DLSS",
    [UI_MENU_DLSS_PRE_TONEMAP_DESC] = "Skaliert die rohe 3D-Beleuchtung vor Bloom, Glühen und Farbkorrektur hoch und lässt diese "
                                      "Effekte dann sauber in voller Bildschirmauflösung laufen. "
                                      "Verringert flimmernde Lichter, Glitzern und dunkle Ränder in SDR und HDR, "
                                      "bei etwas mehr GPU- und VRAM-Bedarf.",
    [UI_MENU_DLSS_PRE_TONEMAP_DOF] = "Hintergrundunschärfe (DoF)",
    [UI_MENU_DLSS_PRE_TONEMAP_DOF_DESC] = "Wenn Pre-Tonemap-DLSS an ist, legt dies fest, wann die normale Hintergrundunschärfe "
                                          "des Spiels läuft. „Vor DLSS“ behält die Reihenfolge des Spiels mit weicheren Kanten im "
                                          "Vordergrund; „Nach DLSS“ schärft zuerst die 3D-Welt und macht den Hintergrund "
                                          "in voller Auflösung unscharf.",
    [UI_MENU_DLSS_PRE_TONEMAP_DOF_PRE] = "Vor DLSS",
    [UI_MENU_DLSS_PRE_TONEMAP_DOF_POST] = "Nach DLSS",
    [UI_MENU_FILTER] = "Fensterskalierungsfilter",
    [UI_MENU_FILTER_DESC] = "Wie das fertige Bild mit jedem Skalierungsverfahren auf das Fenster skaliert wird. "
                            "AMD FSR 1, der Standard, vergrößert wie bisher mit AMDs kantenadaptivem Upscaler, wo das Fenster "
                            "größer als das Bild ist. Linear ist am schlichtesten und weichsten; Catmull-Rom und Lanczos "
                            "halten Kanten schärfer, Lanczos am meisten. "
                            "Diese drei schärfen auch mit „Schärfe“ bei jeder Fenstergröße und skalieren das spieleigene HDR-Bild. "
                            "Ein Fenster, das kleiner als das Bild ist, wird über die Pixel gefiltert, die jeder Fensterpixel abdeckt.",
    [UI_MENU_FILTER_LINEAR] = "Linear", [UI_MENU_FILTER_CATMULL_ROM] = "Catmull-Rom", [UI_MENU_FILTER_LANCZOS] = "Lanczos",
    [UI_MENU_FILTER_FSR1] = "AMD FSR 1",
    [UI_MENU_FILTER_SHARPNESS_ONLY] = "Fenster = Ausgabe: wirkt nur auf die Schärfe",
    [UI_MENU_ASPECT] = "Anzeigeskalierung",
    [UI_MENU_ASPECT_DESC] = "„Standard“ behält das Seitenverhältnis des Spiels und fügt bei Bedarf schwarze Balken hinzu.\n"
                            "„Auf Fenstergröße strecken“ nutzt das ganze Fenster oder den ganzen Bildschirm. "
                            "Das Bild wird nur gestreckt, wenn die Seitenverhältnisse abweichen.",
    [UI_MENU_ASPECT_FIT] = "Standard", [UI_MENU_ASPECT_STRETCH] = "Auf Fenstergröße strecken",
    [UI_MENU_FOV] = "Sichtfeld",
    [UI_MENU_FOV_DESC] = "Passt das Sichtfeld der Kamera als Prozentsatz des ursprünglichen Winkels an. "
                         "100 % nutzt das Standardsichtfeld des Spiels.",
    [UI_MENU_SHARPNESS] = "Schärfe",
    [UI_MENU_SHARPNESS_DESC] = "Schärft das fertige Bild beim Skalieren auf das Fenster: mit AMD FSR 1, wo es vergrößert, und "
                               "mit Linear, Catmull-Rom oder Lanczos bei jeder Fenstergröße, auch in der Ausgabegröße. "
                               "0 schaltet es aus. Zu viel zeigt Lichthöfe an Kanten.",
    [UI_MENU_SHARPNESS_NO_EFFECT] = "ohne Wirkung bei diesem Skalierungsfilter: wähle einen anderen",
    [UI_MENU_NO_UPSCALING] = "Benötigt ein kleineres Spielbild",
    [UI_MENU_SMAA] = "Kantenglättung",
    [UI_MENU_SMAA_DESC] = "Glättet gezackte Kanten im Spielbild und im HUD. Höhere Stufen brauchen mehr GPU-Zeit; "
                          "FXAA ist am günstigsten und am weichsten.",
    [UI_MENU_SMAA_LOW] = "Niedrig", [UI_MENU_SMAA_MEDIUM] = "Mittel", [UI_MENU_SMAA_HIGH] = "Hoch", [UI_MENU_SMAA_FXAA] = "FXAA (am schnellsten)",
    [UI_MENU_AO] = "Ambient Occlusion",
    [UI_MENU_AO_DESC] = "Weiche Kontaktschatten in Ecken, unter Objekten und in Rillen, aus der Szenentiefe berechnet. "
                        "„Mittel“ läuft in halber Auflösung; „Hoch“ kostet mehr GPU-Zeit.",
    [UI_MENU_DRAW_DISTANCE] = "Dekorationsreichweite",
    [UI_MENU_DRAW_DISTANCE_DESC] = "Wie weit Gras, Unkraut, Blumen und kleine Steine gezeichnet werden. Niedriger schont CPU und GPU "
                                   "(bei halber Reichweite etwa 40 Prozent weniger Zeichenaufrufe), dafür erscheint die Dekoration "
                                   "näher; höher zeigt sie weiter entfernt.\n\nGilt nach einem Neustart.",
    [UI_MENU_SHADOW_HIGH] = "Hochauflösende Schatten",
    [UI_MENU_SHADOW_HIGH_DESC] = "Zeichnet die Sonnenschatten in eine doppelt so breite und hohe Shadow Map (vierfaches Detail): "
                                 "schärfere Schattenkanten und weniger Flimmern, für etwas GPU-Zeit und etwa 50 MB mehr Videospeicher."
                                 "\n\nGilt nach einem Neustart.",
    [UI_MENU_SHADOW_FAR] = "Ferne Schatten",
    [UI_MENU_SHADOW_FAR_DESC] = "Verdoppelt die Reichweite der Sonnen-Shadow-Map von 350 auf 700 Meter. Dieselbe Shadow Map deckt "
                                "dann die doppelte Entfernung ab, daher werden Schatten jenseits von 40 Metern weicher: "
                                "kombiniere es mit hochauflösenden Schatten.\n\nGilt nach einem Neustart.",
    [UI_MENU_HUD_MINIMAL] = "Minimales HUD",
    [UI_MENU_HUD_MINIMAL_DESC] = "Blendet die Zähler (Gold, Chips, Gegenstände, Rückkehrballons und Lebensflaschen) aus und behält "
                                 "die Herzen, das Ziel und die Hinweise: weniger auf dem Bildschirm und weniger Einbrennrisiko "
                                 "bei OLED- und Plasmabildschirmen.\n\nGilt nach einem Neustart.",
    [UI_MENU_HUD_COUNTERS] = "HUD-Zähler",
    [UI_MENU_HUD_COUNTERS_DESC] = "„Dynamisch“ blendet die Zähler (Gold, Chips, Gegenstände, Rückkehrballons, Leben- und "
                                  "Adrenalinflaschen, Kanonenfässer) aus und zeigt jeden für 4 Sekunden, wenn sich seine Zahl ändert. "
                                  "„Versteckt“ lässt sie aus.\n\nGilt sofort.",
    [UI_MENU_HUD_OBJECTIVE] = "HUD-Ziel",
    [UI_MENU_HUD_OBJECTIVE_DESC] = "„Dynamisch“ blendet die Zielzeile aus und zeigt sie für 8 Sekunden, wenn sich ihr Text ändert. "
                                   "„Versteckt“ lässt sie aus.\n\nGilt sofort.",
    [UI_MENU_HUD_HEARTS] = "HUD-Herzen",
    [UI_MENU_HUD_HEARTS_DESC] = "„Dynamisch“ blendet die Herzen aus und zeigt sie für 4 Sekunden nach Schaden und so lange, "
                                "wie die Gesundheit niedrig ist. „Versteckt“ lässt sie aus.\n\nGilt sofort.",
    [UI_MENU_HUD_SHOWN] = "Angezeigt",
    [UI_MENU_HUD_DYNAMIC] = "Dynamisch",
    [UI_MENU_HUD_HIDDEN] = "Versteckt",
    [UI_MENU_CRT] = "CRT-Filter",
    [UI_MENU_CRT_DESC] = "Gibt dem fertigen Bild, auch dem HUD des Spiels, den Look eines Röhrenbildschirms. "
                         "Dieses Menü und die Leistungsanzeige bleiben sauber. Wirkt sofort.\n\n"
                         "Aus: keine zusätzlichen Durchläufe und kein zusätzlicher Speicher. Lottes aperture grille: Timothy Lottes' "
                         "crt-lottes, ein flaches Streifengitter (PVM-ähnlicher Look, kein kalibriertes Modell). "
                         "Lottes consumer TV: derselbe Shader, gewölbt, mit Schattenmaske und Strahl-Bloom. "
                         "Hyllian Fast: Hyllians crt-hyllian-fast, Scanlines und eine Magenta-Grün-Maske. "
                         "zfast CRT: Greg Hogans zfast, weichere Scanlines und eine einfarbige Streifenmaske.\n\n"
                         "Das sind SDR-Filter: Beim spieleigenen HDR werden sie umgangen, die Wahl bleibt erhalten.",
    [UI_MENU_CRT_LOTTES_GRILLE] = "Lottes aperture grille", [UI_MENU_CRT_LOTTES_TV] = "Lottes consumer TV",
    [UI_MENU_CRT_HYLLIAN] = "Hyllian Fast", [UI_MENU_CRT_ZFAST] = "zfast CRT",
    [UI_MENU_CRT_NATIVE_HDR] = "wird beim spieleigenen HDR umgangen",
    [UI_MENU_CRT_LINES] = "CRT-Zeilen",
    [UI_MENU_CRT_LINES_DESC] = "Die Zeilen des virtuellen Röhrenbildschirms, auf den das Bild gezeichnet wird, nicht die "
                               "Renderauflösung. Höchstens die halbe Fensterhöhe; die Breite folgt dem Seitenverhältnis des Bildes. "
                               "Eine Fensterhöhe, die kein ganzes Vielfaches der Zeilen ist, kann Moiré zeigen.",
    [UI_MENU_CRT_LINES_240] = "240", [UI_MENU_CRT_LINES_480] = "480", [UI_MENU_CRT_LINES_720] = "720",
    [UI_MENU_COLOR] = "Farbe",
    [UI_MENU_COLOR_PRESET] = "Farbprofil",
    [UI_MENU_COLOR_PRESET_DESC] = "„Spielstandard“ nutzt die Originalfarben.\n„Lebhaft (OLED)“ verstärkt Kontrast und Farbe.\n"
                                  "„Klarheit“ macht das Bild etwas heller und lebhafter.\n\n"
                                  "Sobald du einen Regler änderst, wechselt das Profil zu „Benutzerdefiniert“.",
    [UI_MENU_COLOR_DEFAULT] = "Spielstandard", [UI_MENU_COLOR_VIVID] = "Lebhaft (OLED)", [UI_MENU_COLOR_CLARITY] = "Klarheit",
    [UI_MENU_COLOR_CUSTOM] = "Benutzerdefiniert",
    [UI_MENU_COLOR_BRIGHTNESS] = "Helligkeit", [UI_MENU_COLOR_BRIGHTNESS_DESC] = "Macht das Bild heller oder dunkler. Standard ist 0 %.",
    [UI_MENU_COLOR_CONTRAST] = "Kontrast",
    [UI_MENU_COLOR_CONTRAST_DESC] = "Höhere Werte machen dunkle Bereiche dunkler und helle Bereiche heller. Standard ist 100 %.",
    [UI_MENU_COLOR_SATURATION] = "Sättigung",
    [UI_MENU_COLOR_SATURATION_DESC] = "Höhere Werte machen Farben lebhafter. Standard ist 100 %.",
    [UI_MENU_COLOR_GAMMA] = "Gamma",
    [UI_MENU_COLOR_GAMMA_DESC] = "Unter 1,00 werden Schatten und Mitteltöne heller. Über 1,00 werden sie dunkler.",
    [UI_MENU_HDR_GROUP] = "HDR (experimentell)",
    [UI_MENU_HDR] = "HDR-Ausgabe",
    [UI_MENU_HDR_DESC] = "Hellt Lichter im SDR-Bild des Spiels auf einem HDR-Display auf.\n\n"
                         "Aktiviere zuerst HDR in den Anzeigeeinstellungen deines Systems.",
    [UI_MENU_HDR_NATIVE] = "Spieleigenes HDR",
    [UI_MENU_HDR_NATIVE_DESC] = "Nutzt das eigene HDR des Spiels mit Update 3.2.0. Lichter folgen der Spitzenhelligkeit bis zu "
                                "1400 Nits. Dieser Modus deaktiviert FSR 1, SMAA und Farbanpassungen.",
    [UI_MENU_HDR_PEAK] = "Spitzenhelligkeit",
    [UI_MENU_HDR_PEAK_DESC] = "Stelle die hellsten Lichter passend zur Spitzenhelligkeit deines Displays in Nits ein.",
    [UI_MENU_HDR_GAME] = "Spielhelligkeit",
    [UI_MENU_HDR_GAME_DESC] = "Legt die Helligkeit gewöhnlicher Weißtöne in Spiel und HUD fest. "
                              "Erhöhe sie, wenn das Bild zu dunkel wirkt.",
    [UI_MENU_HDR_UI] = "Helligkeit des Einstellungsmenüs",
    [UI_MENU_HDR_UI_DESC] = "Legt die Helligkeit der Weißtöne in diesem Einstellungsmenü fest. Das HUD des Spiels folgt der Spielhelligkeit.",

    [UI_MENU_FRAME_RATE_GROUP] = "Bildrate",
    [UI_MENU_FPS_LIMIT] = "Bildratenlimit",
    [UI_MENU_DKB_FPS_LIMIT_DESC] = "Begrenzt die Bildrate des Spiels. „Monitor-Bildwiederholrate“ nutzt die aktuelle "
                                   "Bildwiederholrate deines Displays.",
    [UI_MENU_FPS_LIMIT_DESC] = "Die höchste Zahl an Bildern pro Sekunde, die das Spiel zeichnet. Über 60 ist experimentell und "
                               "erfordert „Spieltempo folgt der Uhr“. „Unbegrenzt“ ist experimentell.",
    [UI_MENU_FPS_30] = "30 FPS", [UI_MENU_FPS_40] = "40 FPS", [UI_MENU_FPS_45] = "45 FPS",
    [UI_MENU_FPS_60] = "60 FPS", [UI_MENU_FPS_90] = "90 FPS", [UI_MENU_FPS_120] = "120 FPS", [UI_MENU_FPS_144] = "144 FPS",
    // the monitor's refresh rate; printf format with the rate in Hz when it is known
    [UI_MENU_FPS_DISPLAY] = "Monitor-Bildwiederholrate", [UI_MENU_FPS_DISPLAY_HZ] = "Monitor-Bildwiederholrate (%.0f Hz)",
    // the monitor's rate divided evenly (frame_rate.c match_hz); printf format with that frame rate when it is known
    [UI_MENU_FPS_MATCH] = "An Monitor anpassen", [UI_MENU_FPS_MATCH_HZ] = "An Monitor anpassen (%.0f FPS)",
    [UI_MENU_FPS_UNLIMITED] = "Unbegrenzt",
    [UI_MENU_FPS_NEEDS_REALTIME] = "Aktiviere „Höhere Bildraten zulassen“ und starte neu",
    [UI_MENU_REALTIME] = "Spieltempo folgt der Uhr",
    [UI_MENU_REALTIME_DESC] = "Schaltet das Spiel nach Echtzeit weiter, sodass ein langsames Bild das Spiel nicht verlangsamt.",
    [UI_MENU_DKB_REALTIME] = "Höhere Bildraten zulassen",
    [UI_MENU_DKB_REALTIME_DESC] = "Schaltet die Einstellung „Bildratenlimit“ frei, auch für Raten über 60 FPS. "
                                  "Das Spieltempo passt sich an, wenn sich die FPS ändern. Dieser Modus ist experimentell.",
    [UI_MENU_ANTILAG] = "AMD Anti-Lag 2 (experimentell)",
    [UI_MENU_ANTILAG_DESC] = "AMD-GPUs: Jedes Bild beginnt so spät wie möglich, für weniger Eingabeverzögerung. "
                             "Wird nur angezeigt, wo der Treiber es unterstützt.",
    [UI_MENU_REFLEX] = "NVIDIA Reflex",
    [UI_MENU_REFLEX_DESC] = "NVIDIA-GPUs: Jedes Bild beginnt so spät wie möglich, für weniger Eingabeverzögerung. "
                            "Wird nicht zusammen mit Frame Generation verwendet. Wird nur angezeigt, wo der Treiber es unterstützt.",
    [UI_MENU_REFLEX2] = "NVIDIA Reflex 2 (Frame Warp)",
    [UI_MENU_REFLEX2_DESC] = "NVIDIA-GPUs (nvngx_latewarp.dll): verzerrt jedes Bild kurz vor der Anzeige nach der neuesten Mausdrehung. Schließt Reflex 1 aus; nicht mit Bildgenerierung.",
    [UI_MENU_REFLEX_ON] = "An", [UI_MENU_REFLEX_BOOST] = "An + Boost",
    [UI_MENU_CLOTH_REALTIME] = "Stoff nach der Uhr",
    [UI_MENU_CLOTH_REALTIME_DESC] = "Schaltet auch Stoff und Haare nach Echtzeit weiter.",
    [UI_MENU_HIGHFPS_FIX] = "Korrekturen für hohe Bildraten",
    [UI_MENU_HIGHFPS_FIX_DESC] = "Behebt Physik, die sich über 30 Bildern pro Sekunde falsch verhält, und Objekte, die über 60 "
                                 "durchsichtig oder unsichtbar bleiben.",
    [UI_MENU_GAME_LANG] = "Spielsprache", [UI_MENU_GAME_LANG_DESC] = "Sprache der Texte und Stimmen des Spiels.",
    [UI_MENU_GAME_LANG_AUTO] = "Automatisch",
    [UI_MENU_OPERATION_MODE] = "Konsolenmodus",
    [UI_MENU_OPERATION_MODE_DESC] = "Wähle, welchen Switch-Modus das Spiel verwendet. „TV-Modus“ ist das Profil für den Fernseher. "
                                    "„Handheld-Modus“ nutzt das tragbare Profil.",
    [UI_MENU_MODE_DOCKED] = "TV-Modus", [UI_MENU_MODE_HANDHELD] = "Handheld-Modus",
    [UI_MENU_ASSUME_FOCUS] = "Im Hintergrund weiterlaufen",
    [UI_MENU_ASSUME_FOCUS_DESC] = "Hält das Spiel am Laufen, während du ein anderes Fenster benutzt. "
                                  "Schalte es aus, um beim Wechseln zu pausieren.\n\n"
                                  "Eine Pause während eines Ladevorgangs kann dessen Abschluss verhindern.",

    [UI_MENU_AMIIBO_FOLDER] = "Amiibo-Ordner",
    [UI_MENU_AMIIBO_FOLDER_DESC] = "Welchen Unterordner deines Amiibo-Ordners die Liste unten zeigt.",
    [UI_MENU_AMIIBO_TOP] = "Hauptordner",
    [UI_MENU_AMIIBO] = "Amiibo am Lesegerät",
    [UI_MENU_AMIIBO_DESC] = "Das Amiibo, das das Spiel findet, wenn es dich zum Scannen auffordert. Wähle es aus und nutze dann "
                            "die Amiibo-Option des Spiels oder sprich mit einer Figur, die danach fragt; "
                            "es wird bei jeder Abfrage des Spiels gescannt.\n\n"
                            "Keins: Dem Spiel wird gemeldet, dass kein NFC-Lesegerät vorhanden ist.",
    [UI_MENU_AMIIBO_NONE] = "Keins",
    [UI_MENU_AMIIBO_EMPTY] = "Noch keine Amiibo-Dateien. Öffne unten den Amiibo-Ordner und lege deine eigenen Tag-Dumps "
                             "(.bin oder Flipper-.nfc) hinein, gern auch in Unterordnern. Sie erscheinen hier nach wenigen Sekunden.",
    [UI_MENU_AMIIBO_OPEN] = "Amiibo-Dateien",
    [UI_MENU_AMIIBO_OPEN_DO] = "Ordner öffnen",
    [UI_MENU_AMIIBO_OPEN_DESC] = "Öffnet den Ordner, aus dem deine Amiibo-Dateien gelesen werden, damit du sie hinzufügen oder "
                                 "entfernen kannst. Auch der Startbildschirm des Setup-Programms kann Dateien oder einen ganzen "
                                 "Ordner hineinkopieren.\n\n"
                                 "Mit amiibo_dir in dkb.ini legst du einen anderen Ordner fest.",

    [UI_MENU_VOLUME] = "Lautstärke", [UI_MENU_VOLUME_DESC] = "Regelt die Gesamtlautstärke des Spiels. Bei 0 % ist das Spiel stumm.",
    [UI_MENU_MUSIC_VOLUME] = "Musiklautstärke",
    [UI_MENU_MUSIC_VOLUME_DESC] = "Nur die Musik, unterhalb der Lautstärke oben. Bei 0 ist die Musik aus, Effekte und Stimmen bleiben.",
    [UI_MENU_AUDIO_CHANNELS] = "Tonausgabe",
    [UI_MENU_AUDIO_CHANNELS_DESC] = "Wähle Stereo oder 5.1-Surround. „Automatisch“ nutzt 5.1, wenn dein Standard-Audiogerät "
                                    "mindestens sechs Kanäle unterstützt.",
    [UI_MENU_CHANNELS_AUTO] = "Automatisch", [UI_MENU_CHANNELS_STEREO] = "Stereo", [UI_MENU_CHANNELS_51] = "5.1-Surround",

    [UI_MENU_CONTROLLER] = "Controller", [UI_MENU_MOUSE_KEYBOARD] = "Maus & Tastatur",
    [UI_MENU_MOTION] = "Bewegungssteuerung", [UI_MENU_MOTION_DESC] = "Zielen mit dem Gyrosensor des Controllers.",
    [UI_MENU_GYRO_CALIBRATION] = "Gyro-Abweichung kalibrieren",
    [UI_MENU_GYRO_CALIBRATION_DESC] = "Zieht die Ruheabweichung des Controllers ab, gemessen mit der Zeile „Gyro kalibrieren“ "
                                      "darunter. Die gemessenen Werte bleiben gespeichert, wenn dies aus ist.",
    [UI_MENU_GYRO_CALIBRATE] = "Gyro kalibrieren",
    [UI_MENU_GYRO_CALIBRATE_DESC] = "Misst die Ruheabweichung des Gyrosensors und entfernt sie. Lege den Controller ab "
                                    "oder halte ihn zwei Sekunden lang ruhig.",
    [UI_MENU_GYRO_CALIBRATE_WAIT] = "Kalibrierung läuft ...",
    [UI_MENU_GYRO_CALIBRATED] = "%s, kalibriert",
    [UI_MENU_GYRO_CALIBRATE_FAILED] = "Kalibrierung fehlgeschlagen",
    [UI_MENU_GYRO_CALIBRATE_MOVED] = "Controller bewegt: halte ihn ruhig und versuche es erneut",
    [UI_MENU_GYRO_AUTO_BIAS] = "Gyro-Abweichung in Ruhe lernen",
    [UI_MENU_GYRO_AUTO_BIAS_DESC] = "Lernt die verbleibende Abweichung des Gyrosensors, wenn der Controller ruhig auf einem "
                                    "Tisch liegt, und zieht sie ab. Für ein Ziel, das auch nach der Kalibrierung langsam "
                                    "wegdriftet. Ein Controller in der Hand wird nicht zum Lernen genutzt. Experimentell.",
    [UI_MENU_RUMBLE_STRENGTH] = "Vibrationsstärke",
    [UI_MENU_RUMBLE_STRENGTH_DESC] = "Wie stark der Controller vibriert.",
    [UI_MENU_RUMBLE_CURVE] = "Vibrationskurve",
    [UI_MENU_RUMBLE_CURVE_DESC] = "Niedrigere Werte machen schwache Vibration leichter spürbar.",
    [UI_MENU_RUMBLE_TRIGGERS] = "Trigger-Vibration (Xbox)",
    [UI_MENU_RUMBLE_TRIGGERS_DESC] = "Aktiviert die Vibration in den Triggern bei unterstützten Xbox-Controllern.",
    [UI_MENU_RENHDRUM] = "Detailliertes Haptik-Feedback (RenHDrum)",
    [UI_MENU_RENHDRUM_DESC] = "Gibt die HD-Vibration des Spiels über RenHDrum auf DualSense-, Switch-Pro- und Xbox-Controllern "
                              "wieder. „Automatisch“ nutzt die Bibliothek von RenHDrum, wenn sie neben dem Spiel liegt "
                              "(das Setup lädt sie herunter); „Aus“ lädt sie nie, zum Beispiel wenn ein Switch-Pro-Controller "
                              "eines Drittanbieters Probleme macht. Gilt ab dem nächsten Start.",
    [UI_MENU_RENHDRUM_SPEAKER] = "Lautstärke des Controller-Lautsprechers (DualSense)",
    [UI_MENU_RENHDRUM_SPEAKER_DESC] = "Lautstärke des DualSense-Lautsprechers, den das detaillierte Haptik-Feedback von RenHDrum "
                                      "nutzt. Bei 0 % ist der Controller-Lautsprecher stumm, Haptik-Vibration und adaptive "
                                      "Trigger bleiben aktiv.",
    [UI_MENU_SWITCH2] = "Switch-2-Controller (Bluetooth)",
    [UI_MENU_SWITCH2_DESC] = "Joy-Con 2 und Pro Controller 2 über Bluetooth, mit HD-Vibration. Zum Koppeln halte bei geöffnetem "
                             "Spiel die Sync-Taste gedrückt; danach verbindet jede Taste ihn wieder. Über USB funktionieren "
                             "sie ohne diese Einstellung. Gilt ab dem nächsten Start.",
    [UI_MENU_PAD_LIBUSB] = "Switch-2-Controller (USB / libusb)",
    [UI_MENU_PAD_LIBUSB_DESC] = "Steuert das libusb-Backend von SDL, das Switch-2-Controller und Nintendo-GameCube-Adapter über "
                                "USB ohne Steam aktiviert. „Automatisch“ aktiviert es unter Windows nur, wenn beim Start bereits "
                                "einer angeschlossen ist, um Aussetzer mit manchen XInput-Controllern zu vermeiden; „An“ lässt es "
                                "für Hot-Plugging aktiv; „Aus“ lädt libusb nie. Gilt ab dem nächsten Start.",
    [UI_MENU_PAD_LAYOUT] = "Tastenlayout",
    [UI_MENU_PAD_LAYOUT_DESC] = "Wähle das physische Layout der Aktionstasten. „Automatisch“ nutzt das Switch-Layout, wenn die "
                                "rechte Taste mit A beschriftet ist, und tauscht sonst A/B und X/Y.\n\n"
                                "„Switch-Layout“ legt A nach rechts und X nach oben. „A/B und X/Y tauschen“ legt A nach unten "
                                "und X nach links, mit den gewohnten Buchstaben in den Hinweisen.\n\n"
                                "„Switch-Layout + getauschte Buchstaben“ behält die Switch-Tastenpositionen und tauscht A/B und X/Y "
                                "in den Buchstabenhinweisen nach einem Neustart. PlayStation-Symbole folgen dem Layout beim Start.",
    [UI_MENU_PAD_LAYOUT_AUTO] = "Automatisch", [UI_MENU_PAD_LAYOUT_NINTENDO] = "Switch-Layout",
    [UI_MENU_PAD_LAYOUT_XBOX] = "A/B und X/Y tauschen", [UI_MENU_PAD_LAYOUT_XBOX_PROMPTS] = "Switch-Layout + getauschte Buchstaben",
    [UI_MENU_PAD_LAYOUT_IN_USE] = "aktiv: %s",
    [UI_MENU_PAD_LAYOUT_PROMPTS_MISSING] = "Hinweisdateien fehlen: führe das Setup erneut aus",
    [UI_MENU_PAD_LAYOUT_PROMPTS_RESTART] = "Hinweise ändern sich nach dem Neustart",
    [UI_MENU_DKB_PAD_LAYOUT_RESTART_DETAIL] = "Starte das Spiel neu, damit die Tastenhinweise auf dem Bildschirm zum "
                                              "gewählten Layout passen.",
    [UI_MENU_PAD_PROMPTS] = "Stil der Tastenhinweise",
    [UI_MENU_DKB_PAD_LAYOUT_DESC] = "„Switch-Layout“ legt A nach rechts und X nach oben. "
                                    "„A/B und X/Y tauschen“ legt A nach unten und X nach links. Die Steuerung ändert sich "
                                    "sofort. Die Hinweise auf dem Bildschirm werden nach einem Neustart aktualisiert.",
    [UI_MENU_PAD_PROMPTS_DESC] = "Wähle die Tastensymbole auf dem Bildschirm. Nintendo und Xbox nutzen ihre jeweiligen Buchstaben. "
                                 "PlayStation nutzt Symbole. „Automatisch“ erkennt PlayStation-Controller beim Start. "
                                 "Alle Hinweisstile gelten nach einem Neustart.",
    [UI_MENU_PAD_PROMPTS_NINTENDO] = "Nintendo", [UI_MENU_PAD_PROMPTS_XBOX] = "Xbox",
    [UI_MENU_PAD_PROMPTS_PLAYSTATION] = "PlayStation",
    [UI_MENU_PAD_PROMPTS_KEYBOARD] = "Tastatur",
    [UI_MENU_PAD_PROMPTS_KEYBOARD_SETUP] = "Tastaturhinweise erfordern, dass das Setup erneut ausgeführt wird "
                                           "(oder tools/dkb_ps_prompts.py --keyboard)",
    [UI_MENU_STICK_DEADZONE] = "Stick-Totzone",
    [UI_MENU_STICK_DEADZONE_DESC] = "Legt fest, wie weit ein Stick bewegt werden muss, bevor er erkannt wird. "
                                    "Erhöhe den Wert, wenn die Figur oder die Kamera driftet.",
    [UI_MENU_TRIGGER_THRESHOLD] = "Trigger-Schwelle",
    [UI_MENU_TRIGGER_THRESHOLD_DESC] = "Wie weit ZL und ZR gedrückt werden müssen, um als gedrückt zu gelten. "
                                       "Niedriger reagiert früher.",
    [UI_MENU_PAD_BACKGROUND] = "Controller-Eingabe im Hintergrund",
    [UI_MENU_PAD_BACKGROUND_DESC] = "An: Der Controller spielt weiter, während ein anderes Fenster vorne ist.\n\n"
                                    "Aus: Das Spiel ignoriert den Controller, bis sein Fenster wieder vorne ist, wie bei der "
                                    "Tastatur. Tasten, die beim Zurückkehren des Fensters gehalten werden, zählen nach dem Loslassen.",
    [UI_MENU_MOUSE_CAMERA] = "Direkte Maussteuerung der Kamera",
    [UI_MENU_MOUSE_CAMERA_DESC] = "Mausbewegungen drehen die Folgekamera direkt. Andere Kameramodi deuten Mausbewegungen "
                                  "als Stick-Eingabe.",
    [UI_MENU_MOUSE_SENS] = "Mausempfindlichkeit",
    [UI_MENU_MOUSE_SENS_DESC] = "Legt fest, wie weit sich die Kamera dreht, wenn du die Maus bewegst.",

    [UI_BINDS_HELP_KEYS] = "Klicke auf eine Belegung oder drücke die Eingabetaste und drücke dann eine Taste oder Maustaste. "
                           "Entf oder Rücktaste löscht sie. Eine bereits verwendete Taste wechselt zur neuen Aktion.",
    [UI_BINDS_HELP_PAD] = "Drücke A auf einer Belegung und dann eine Controller-Taste. X löscht sie. Bereits verwendete Tasten "
                          "werden getauscht. Der linke Stick bewegt und der rechte Stick steuert die Kamera.",
    [UI_BINDS_COL_KEY1] = "Primär", [UI_BINDS_COL_KEY2] = "Sekundär",
    [UI_BINDS_GROUP_BUTTONS] = "Tasten", [UI_BINDS_GROUP_MOVE] = "Bewegung", [UI_BINDS_GROUP_CAMERA] = "Kamera",
    [UI_BINDS_PRESS_KEY] = "Drücke eine Taste oder Maustaste für %s",
    [UI_BINDS_PRESS_PAD] = "Drücke eine Controller-Taste für %s",
    [UI_BINDS_CANCEL_HINT] = "Esc bricht ab, oder warte %d s",
    [UI_BINDS_TAKEN] = "%s wurde von %s übernommen", [UI_BINDS_SWAPPED] = "%s mit %s getauscht",
    [UI_BINDS_SET] = "Belegungen für", [UI_BINDS_SET_PLAY] = "Spiel", [UI_BINDS_SET_MAP] = "Karte",
    [UI_BINDS_SET_DESC] = "„Spiel“ ist der normale Satz. „Karte“ ist ein zweiter Satz, der nur gilt, solange die 3D-Kartenansicht "
                          "geöffnet ist.",
    [UI_BINDS_HELP_MAP] = "Diese gelten nur, solange die Karte geöffnet ist. Eine Zeile mit „Wie im Spiel“ behält ihre Belegung "
                          "aus dem Spiel; Entf oder Rücktaste setzt eine Zeile darauf zurück. Eine Taste, die einer Kartenzeile "
                          "zugewiesen wird, wird den anderen Zeilen dort weggenommen.",
    [UI_BINDS_SAME] = "Wie im Spiel",
    [UI_BINDS_RESET] = "Alle Belegungen zurücksetzen",
    [UI_BINDS_RESET_DESC] = "Zurück zu den Standardtasten und Controller-Tasten. Das Tastenlayout oben gilt wieder: neu belegte "
                            "Controller-Tasten bleiben, wo du sie hingelegt hast, bis du dies zurücksetzt.",
    [UI_BIND_A] = "A", [UI_BIND_B] = "B", [UI_BIND_X] = "X", [UI_BIND_Y] = "Y",
    [UI_BIND_LCLICK] = "Linker Stick drücken", [UI_BIND_RCLICK] = "Rechter Stick drücken", [UI_BIND_L] = "L",
    [UI_BIND_R] = "R", [UI_BIND_ZL] = "ZL", [UI_BIND_ZR] = "ZR", [UI_BIND_PLUS] = "Plus", [UI_BIND_MINUS] = "Minus",
    [UI_BIND_LEFT] = "Steuerkreuz links", [UI_BIND_UP] = "Steuerkreuz oben", [UI_BIND_RIGHT] = "Steuerkreuz rechts",
    [UI_BIND_DOWN] = "Steuerkreuz unten",
    [UI_BIND_LSTICK_LEFT] = "Nach links", [UI_BIND_LSTICK_UP] = "Nach vorn", [UI_BIND_LSTICK_RIGHT] = "Nach rechts",
    [UI_BIND_LSTICK_DOWN] = "Zurück",
    [UI_BIND_RSTICK_LEFT] = "Kamera links", [UI_BIND_RSTICK_UP] = "Kamera hoch", [UI_BIND_RSTICK_RIGHT] = "Kamera rechts",
    [UI_BIND_RSTICK_DOWN] = "Kamera runter",
    [UI_BIND_DESC_A] = "Interagieren, aufheben, sprechen.", [UI_BIND_DESC_B] = "Rennen, abbrechen, zurück.",
    [UI_BIND_DESC_X] = "Springen.", [UI_BIND_DESC_Y] = "Angreifen.", [UI_BIND_DESC_LCLICK] = "Ducken.",
    [UI_BIND_DESC_RCLICK] = "Ego-Perspektive.", [UI_BIND_DESC_L] = "Fähigkeiten.",
    [UI_BIND_DESC_R] = "Waffe werfen.", [UI_BIND_DESC_ZL] = "Schild, anvisieren.", [UI_BIND_DESC_ZR] = "Bogen.",
    [UI_BIND_DESC_PLUS] = "Menü, Inventar.", [UI_BIND_DESC_MINUS] = "Karte.",
    [UI_BIND_DESC_DPAD] = "Schnellauswahl.",
    [UI_BIND_DESC_MOVE] = "Bewegt DK wie der linke Stick. Der linke Stick des Controllers funktioniert immer auch.",
    [UI_BIND_DESC_CAMERA] = "Dreht die Kamera wie der rechte Stick. Die Maus und der rechte Stick des Controllers "
                            "funktionieren immer auch.",
    [UI_DKB_BIND_A] = "Springen. Bestätigt Auswahlen in Menüs.",
    [UI_DKB_BIND_B] = "Nach unten schlagen. Geht in Menüs zurück.",
    [UI_DKB_BIND_X] = "Nach oben schlagen.",
    [UI_DKB_BIND_Y] = "Nach vorn schlagen oder den Brocken schwingen, den du hältst.",
    [UI_DKB_BIND_LCLICK] = "Nutzt die Aktion für das Drücken des linken Sticks aus der Steuerung von Bananza.",
    [UI_DKB_BIND_RCLICK] = "Nutzt die Aktion für das Drücken des rechten Sticks aus der Steuerung von Bananza.",
    [UI_DKB_BIND_L] = "Gedrückt halten, um zu pfeifen und den Weg zu deinem Ziel zu zeigen.",
    [UI_DKB_BIND_R] = "Handklatscher, um Gegenstände in der Nähe einzusammeln und versteckte Objekte aufzudecken.",
    [UI_DKB_BIND_ZL] = "Vorwärtsrolle oder Erdsurfen, während du einen Brocken hältst.",
    [UI_DKB_BIND_ZR] = "Einen Geländebrocken greifen oder den Brocken werfen, den du hältst.",
    [UI_DKB_BIND_PLUS] = "Das Pausenmenü öffnen.",
    [UI_DKB_BIND_MINUS] = "Die Karte öffnen.",
    [UI_DKB_BIND_LEFT] = "Zur vorherigen freigeschalteten Bananza-Form wechseln.",
    [UI_DKB_BIND_UP] = "Das Fähigkeiten-Menü öffnen.",
    [UI_DKB_BIND_RIGHT] = "Zur nächsten freigeschalteten Bananza-Form wechseln.",
    [UI_DKB_BIND_DOWN] = "Den Fotomodus öffnen, wenn verfügbar.",
    [UI_DKB_BIND_MOVE] = "Donkey Kong in diese Richtung bewegen.",
    [UI_DKB_BIND_CAMERA] = "Die Kamera in diese Richtung drehen.",
    [UI_KEY_SPACE] = "Leertaste", [UI_KEY_TAB] = "Tab", [UI_KEY_LSHIFT] = "Linke Umschalt", [UI_KEY_LCTRL] = "Linke Strg",
    [UI_KEY_UP] = "Pfeil hoch", [UI_KEY_DOWN] = "Pfeil runter", [UI_KEY_LEFT] = "Pfeil links",
    [UI_KEY_RIGHT] = "Pfeil rechts",
    [UI_KEY_MOUSE_L] = "Linke Maustaste", [UI_KEY_MOUSE_R] = "Rechte Maustaste", [UI_KEY_MOUSE_M] = "Mittlere Maustaste",
    [UI_KEY_MOUSE_X1] = "Maus 4", [UI_KEY_MOUSE_X2] = "Maus 5",
    [UI_KEY_ENTER] = "Eingabe", [UI_KEY_BACKSPACE] = "Rücktaste", [UI_KEY_RSHIFT] = "Rechte Umschalt",
    [UI_KEY_RCTRL] = "Rechte Strg", [UI_KEY_LALT] = "Alt", [UI_KEY_CAPSLOCK] = "Feststell", [UI_KEY_INSERT] = "Einfg",
    [UI_KEY_DELETE] = "Entf", [UI_KEY_HOME] = "Pos1", [UI_KEY_END] = "Ende", [UI_KEY_PAGEUP] = "Bild auf",
    [UI_KEY_PAGEDOWN] = "Bild ab", [UI_KEY_NUM_FMT] = "Num %s",
    [UI_KEY_WHEEL_UP] = "Mausrad hoch", [UI_KEY_WHEEL_DOWN] = "Mausrad runter",
    [UI_PAD_SOUTH] = "Untere Taste", [UI_PAD_EAST] = "Rechte Taste", [UI_PAD_WEST] = "Linke Taste",
    [UI_PAD_NORTH] = "Obere Taste", [UI_PAD_LSTICK] = "Linker Stick", [UI_PAD_RSTICK] = "Rechter Stick",
    [UI_PAD_L] = "Linke Schultertaste", [UI_PAD_R] = "Rechte Schultertaste", [UI_PAD_START] = "Start", [UI_PAD_BACK] = "Zurück",
    [UI_PAD_DPAD_LEFT] = "Steuerkreuz links", [UI_PAD_DPAD_UP] = "Steuerkreuz oben", [UI_PAD_DPAD_RIGHT] = "Steuerkreuz rechts",
    [UI_PAD_DPAD_DOWN] = "Steuerkreuz unten", [UI_PAD_ZL] = "Linker Trigger", [UI_PAD_ZR] = "Rechter Trigger",
    [UI_PAD_LPADDLE1] = "Linke Rückseitentaste", [UI_PAD_RPADDLE1] = "Rechte Rückseitentaste",
    [UI_PAD_LPADDLE2] = "Linke Rückseitentaste 2", [UI_PAD_RPADDLE2] = "Rechte Rückseitentaste 2", [UI_PAD_TOUCHPAD] = "Touchpad",
    [UI_PAD_CROSS] = "Kreuz", [UI_PAD_CIRCLE] = "Kreis", [UI_PAD_SQUARE] = "Quadrat", [UI_PAD_TRIANGLE] = "Dreieck",

    [UI_MENU_MENU_LANG] = "Menüsprache", [UI_MENU_MENU_LANG_DESC] = "Legt die Sprache des Einstellungsmenüs und der "
                             "Leistungsanzeige fest. „Systemstandard“ folgt deiner Systemsprache, wenn das Menü sie hat, "
                             "sonst Englisch.",
    [UI_MENU_MENU_LANG_AUTO] = "Systemstandard",
    [UI_MENU_THEME] = "Menüdesign", [UI_MENU_THEME_DK] = "Donkey Kong", [UI_MENU_THEME_CLASSIC] = "Klassisch",
    [UI_MENU_THEME_DESC] = "Wähle das Donkey-Kong-Design oder das klassische Design in Grün und Gold.",
    [UI_MENU_HINT] = "Starthinweis", [UI_MENU_HINT_TEXT] = "F1 oder Minus + Plus: Einstellungen und Spiel beenden",
    [UI_MENU_STALE_BUILD] = "Dieses Spiel wurde mit %s erstellt; das Setup ist %s. Führe das Setup erneut aus, "
                            "um das Spiel zu aktualisieren.",
    [UI_MENU_HINT_DESC] = "Zeigt beim Start des Spiels einige Sekunden lang, wie du das Einstellungsmenü öffnest.",

    [UI_MENU_ADV_WARNING] = "Diese Einstellungen sind für Tests und Fehlersuche gedacht. Ändere sie nur, wenn du weißt, warum.",
    [UI_MENU_GROUP_SCHED] = "Ablaufplanung", [UI_MENU_GROUP_SHADERS] = "Shader und Pipelines",
    [UI_MENU_GROUP_TEXMEM] = "Texturen und Speicher", [UI_MENU_GROUP_FIXES] = "Render-Korrekturen",
    [UI_MENU_GROUP_VULKAN] = "Vulkan", [UI_MENU_GROUP_DIAG] = "Diagnose",
    [UI_MENU_ASYNC_PREEMPT] = "Unterbrechung virtueller Kerne",
    [UI_MENU_ASYNC_PREEMPT_DESC] = "Lässt einen Spiel-Thread einen anderen auf demselben virtuellen Kern unterbrechen.",
    [UI_MENU_PREEMPT_OFF] = "Aus", [UI_MENU_PREEMPT_ON] = "An", [UI_MENU_PREEMPT_INHERIT] = "Nur Vererbung",
    [UI_MENU_REPLAY_ASYNC] = "GPU-Bildvorbereitung in eigenem Thread",
    [UI_MENU_REPLAY_ASYNC_DESC] = "Bereitet Bilder für die GPU in einem eigenen Thread statt im Spiel-Thread vor. "
                                  "Fügt bis zu ein Bild Latenz hinzu.",
    [UI_MENU_REPLAY_THREADS] = "Threads für große Render-Durchläufe",
    [UI_MENU_REPLAY_THREADS_DESC] = "Zeichnet die Draws großer Render-Durchläufe auf so vielen Threads gleichzeitig auf. "
                                    "„Automatisch“ nutzt 6 Threads bei 12 oder mehr logischen Prozessoren und 4 bei 6 bis 11 "
                                    "(bei AMD nur dedizierte Karten, mit dem proprietären Treiber oder RADV, wo es gemessen wurde); "
                                    "„Aus“ zeichnet sie auf einem Thread auf. Schneller in belebten Bereichen auf CPUs mit vielen Kernen.",
    [UI_MENU_TIMER_1MS] = "1-ms-Windows-Timer",
    [UI_MENU_TIMER_1MS_DESC] = "Erhöht die Auflösung des Systemtimers auf 1 ms für gleichmäßigere Bildabfolge.",
    [UI_MENU_PIPE_WAIT] = "Umgang mit wartenden Draws",
    [UI_MENU_PIPE_WAIT_DESC] = "„Standard“ behält die aktuelle Ablaufplanung mit einem reservierten Worker für wartende Draws; "
                               "„Alt (Draw)“ nutzt die frühere Ablaufplanung.",
    [UI_MENU_PIPE_WAIT_DEFAULT] = "Standard", [UI_MENU_PIPE_WAIT_DRAW] = "Alt (Draw)",
    [UI_MENU_PIPE_SKIP] = "Übersprungene Draws beim Pipeline-Aufbau",
    [UI_MENU_PIPE_SKIP_DESC] = "Welche Draws verworfen werden, statt auf ihre Pipeline zu warten.",
    [UI_MENU_PIPE_SKIP_STRICT] = "Streng", [UI_MENU_PIPE_SKIP_ANY] = "Alle",
    [UI_MENU_PIPE_SKIP_FULLSCREEN] = "Vollbild-Durchläufe",
    [UI_MENU_LIB_PREBUILD] = "Stage-Bibliotheken vorab erstellen",
    [UI_MENU_LIB_PREBUILD_DESC] = "Erstellt Shader-Stage-Bibliotheken vorab im Hintergrund.",
    [UI_MENU_LIB_PREBUILD_THREADS] = "Threads für Stage-Bibliotheken",
    [UI_MENU_LIB_PREBUILD_THREADS_DESC] = "Threads für das Voraberstellen; „Automatisch“ wählt eine Zahl passend zu deiner CPU.",
    [UI_MENU_PIPE_PREBUILD] = "Pipelines vorab erstellen",
    [UI_MENU_PIPE_PREBUILD_DESC] = "Erstellt bekannte Pipelines vorab.",
    [UI_MENU_PREWARM_XLATE] = "Übersetzer vorwärmen",
    [UI_MENU_PREWARM_XLATE_DESC] = "Threads, die bekannte Shader beim Start übersetzen; „Automatisch“ nimmt die Hälfte der "
                                   "CPU-Threads, höchstens 16.",
    [UI_MENU_GPL] = "Graphics Pipeline Library",
    [UI_MENU_GPL_DESC] = "Nutzt die Vulkan-Erweiterung für Pipeline-Bibliotheken; schalte sie aus, wenn dein Treiber damit Probleme hat.",
    [UI_MENU_ASTC] = "ASTC-Texturdekodierung", [UI_MENU_ASTC_DESC] = "Wo komprimierte ASTC-Texturen dekodiert werden.",
    [UI_MENU_ASTC_AUTO] = "Automatisch", [UI_MENU_ASTC_GPU] = "GPU-Shader", [UI_MENU_ASTC_NATIVE] = "Nativ",
    [UI_MENU_ASTC_CPU] = "CPU",
    [UI_MENU_MEMORY] = "GPU-Speichermodus", [UI_MENU_MEMORY_DESC] = "Wie der Spielspeicher mit der GPU geteilt wird.",
    [UI_MENU_MEMORY_AUTO] = "Automatisch", [UI_MENU_MEMORY_IMPORT] = "Import", [UI_MENU_MEMORY_MIRROR] = "Mirror",
    [UI_MENU_MEMORY_VERIFY] = "Verify",
    [UI_MENU_TEX_ALIAS] = "Textur-Aliasing",
    [UI_MENU_TEX_ALIAS_DESC] = "Eine neue Textur, die über dem Speicher einer aktiven Textur angelegt wird, beginnt mit deren "
                               "Inhalt statt leer.",
    [UI_MENU_TEX_VRAM_PRESSURE] = "Texturspeicherlimit",
    [UI_MENU_TEX_VRAM_PRESSURE_DESC] = "Prozent des Videospeichers, ab denen vom Spiel freigegebene Texturen verworfen werden "
                                       "(sie kommen vom Datenträger zurück, wenn sie wieder gebraucht werden). 0 behält sie.",
    [UI_MENU_ASTC_BC] = "ASTC zu BC3 komprimieren",
    [UI_MENU_ASTC_BC_DESC] = "Mit dem GPU-Decoder: kodiert dekodierte ASTC-Texturen als BC3 neu, ein Viertel des Videospeichers. "
                             "Für GPUs mit 4 GB oder weniger; Texturen wirken etwas blockiger.",
    [UI_MENU_LOD_GUARD] = "LOD-Schutz",
    [UI_MENU_LOD_GUARD_DESC] = "Verhindert, dass Objekte für ein Bild am falschen Ort aufblitzen oder die Ferne flach wirkt, "
                               "indem er wartet, bis das Spiel die Detailstufen-Daten fertig überschrieben hat, bevor die GPU sie liest.",
    [UI_MENU_FIX_C0] = "Konstantenpuffer-Korrektur",
    [UI_MENU_FIX_C0_DESC] = "Füllt die vom Treiber reservierte Konstantenbank c0 (Speichergrößen, Dispatch-Größe, Punktgröße, "
                            "Basis-Instanz), statt Nullen zu lesen.",
    [UI_MENU_FIX_ZERO] = "Neuen GPU-Speicher nullen",
    [UI_MENU_FIX_ZERO_DESC] = "Neue GPU-Speicherpools beginnen mit Nullen gefüllt, wie der Speicher der Switch.",
    [UI_MENU_LIST_RESTART] = "Primitive Restart bei Listen",
    [UI_MENU_LIST_RESTART_DESC] = "Wendet den Primitive Restart des Spiels auf Draws mit Dreieckslisten an, wie die Switch. "
                                  "Ohne ihn werden die Restart-Indizes als Eckpunkte gezeichnet: lange, gestreckte Dreiecke, "
                                  "zum Beispiel auf der Karte. Benötigt eine GPU mit primitiveTopologyListRestart.",
    [UI_MENU_BIND_SKIP] = "Wiederholte Bindungen überspringen",
    [UI_MENU_BIND_SKIP_DESC] = "Optimierung: überspringt Bindungen, die sich nicht geändert haben.",
    [UI_MENU_SHADER_MEMO] = "Shader-Memo", [UI_MENU_SHADER_MEMO_DESC] = "Optimierung: merkt sich Shader-Abfragen.",
    [UI_MENU_PIPE_MEMO] = "Pipeline-Memo",
    [UI_MENU_PIPE_MEMO_DESC] = "Optimierung: nutzt die Pipeline des vorigen Draws wieder, wenn sich sein Zustand wiederholt.",
    [UI_MENU_TEX_MEMO] = "Texturbindungs-Memo",
    [UI_MENU_TEX_MEMO_DESC] = "Optimierung: merkt sich Textur-Deskriptoren zwischen Draws.",
    [UI_MENU_DESC_TEMPLATE] = "Deskriptor-Templates",
    [UI_MENU_DESC_TEMPLATE_DESC] = "Optimierung: aktualisiert Deskriptoren gebündelt.",
    [UI_MENU_PUSH_SKIP] = "Wiederholte Push-Konstanten überspringen",
    [UI_MENU_PUSH_SKIP_DESC] = "Optimierung: überspringt Push-Konstanten, die sich nicht geändert haben.",
    [UI_MENU_SPLIT_DRAWS] = "Frühe GPU-Übergabe",
    [UI_MENU_SPLIT_DRAWS_DESC] = "Übergibt GPU-Arbeit in Teilen alle N Draws zwischen Durchläufen, damit die GPU früher "
                                 "startet; 0 schaltet es aus.",
    [UI_MENU_VK_VALIDATION] = "Validierungsebene",
    [UI_MENU_VK_VALIDATION_DESC] = "Prüft jeden Vulkan-Aufruf und verlangsamt das Spiel stark.",
    [UI_MENU_VK_VALIDATION_MISSING] = "Die Validierungsebene ist nicht installiert.",
    [UI_MENU_VK_DYN_VERTEX] = "Dynamischer Vertex-Zustand",
    [UI_MENU_VK_DYN_VERTEX_DESC] = "Erzwingt dynamische Vertex-Eingabe an oder aus; der Standard hängt von der GPU ab.",
    [UI_MENU_VK_DYN_A2C] = "Dynamisches Alpha to Coverage",
    [UI_MENU_VK_DYN_A2C_DESC] = "Erzwingt dynamisches Alpha to Coverage an oder aus. Standard: aus beim AMD-Treiber für RDNA 2 "
                                "und älter, der damit Figuren schwarz zeichnet, sonst an.",
    [UI_MENU_VK_SUBGROUP_PIN] = "Subgroup-Größe festlegen", [UI_MENU_VK_SUBGROUP_PIN_DESC] = "Legt die Shader-Subgroup-Größe fest.",
    [UI_MENU_TRACE] = "Leistungsprotokoll", [UI_MENU_TRACE_DESC] = "Schreibt Frame-Zeiten in eine Datei.",
    [UI_MENU_FLIGHT] = "Flugschreiber",
    [UI_MENU_FLIGHT_DESC] = "Führt einen kurzen Verlauf und speichert ihn, wenn ein Bild einfriert.",
    [UI_MENU_FLIGHT_SPIKE_MS] = "Einfrier-Schwelle (ms)",
    [UI_MENU_FLIGHT_SPIKE_MS_DESC] = "Frame-Zeit, die als Einfrieren gilt.",
    [UI_MENU_INPUT_RECORD] = "Eingabeaufzeichnung",
    [UI_MENU_INPUT_RECORD_DESC] = "Schreibt deine Eingaben für Fehlerberichte in eine Datei.",
    [UI_MENU_OPEN_LOG] = "Log-Ordner öffnen", [UI_MENU_OPEN_LOG_DESC] = "Zeigt den Ordner mit den Log-Dateien.",
    [UI_MENU_COPY_INFO] = "Systeminfo kopieren",
    [UI_MENU_COPY_INFO_DESC] = "Kopiert GPU, Treiber, CPU, RAM und geänderte Einstellungen in die Zwischenablage.",
    [UI_MENU_SAVE_REPORT] = "Fehlerbericht speichern",
    [UI_MENU_SAVE_REPORT_DESC] = "Schreibt ein Zip mit Systeminfo, Logs und Einstellungen in den Ordner „reports“ neben dkb.exe "
                                 "und zeigt es an. Hänge es an ein GitHub-Issue an.",
    [UI_MENU_SAVE_REPORT_DONE] = "Gespeichert",
    [UI_MENU_COPY_INFO_DONE] = "Kopiert", [UI_MENU_ACTION_FAILED] = "hat nicht funktioniert",
    [UI_MENU_RESET] = "Alle Einstellungen auf Standard zurücksetzen", [UI_MENU_RESET_DESC] = "Gilt für alle Reiter.",
    [UI_MENU_RESET_CONFIRM] = "Alle Einstellungen auf Standard zurücksetzen?", [UI_MENU_RESET_YES] = "Zurücksetzen",
    [UI_MENU_RESET_NO] = "Abbrechen",
    [UI_MENU_TAB_MODS] = "Mods",
    [UI_MENU_MODS_NOTE] = "Änderungen gelten ab dem nächsten Start. Klicke auf einen Mod oder drücke A, um ihn ein- oder "
                          "auszuschalten; links und rechts verschiebt ihn in der Reihenfolge, und der erste Mod gewinnt, "
                          "wo sich zwei eine Datei teilen.",
    [UI_MENU_MODS_EMPTY] = "Noch keine Mods. Lege jeden Mod in einen eigenen Ordner im Ordner „mods“ neben dkb.exe "
                           "(unten „Mods-Ordner öffnen“) und starte das Spiel neu. Siehe docs/mods.md.",
    [UI_MENU_MODS_OFF] = "Mods sind aus (DKB_ROMFS_MODS=0).",
    [UI_MENU_MODS_OPEN] = "Mods-Ordner öffnen",
    [UI_MENU_MODS_OPEN_DESC] = "Zeigt den Ordner „mods“ neben dkb.exe und legt ihn an, wenn er fehlt.",
    [UI_MENU_MODS_LOOSE] = "Lose Dateien",
    [UI_MENU_MODS_BY] = "von %s", [UI_MENU_MODS_FILES] = "%u Dateien",
    [UI_MENU_MODS_OVERRIDDEN] = "%u von höheren Mods überschrieben",
    [UI_MENU_MODS_PATCHES] = "Code-Patches benötigen das Setup",
    [UI_MENU_MODS_DETAIL] = "%u ersetzen, %u hinzufügen. Ordner: %s (Aufbau: %s).",
    [UI_MENU_TAB_DEBUG] = "Debug",
    [UI_MENU_DBG_NOTE] = "Für Tests und Fehlerberichte: wird angezeigt, weil debug_menu in dkb.ini an ist "
                         "(oder DKB_DEBUG_MENU=1). Ein Schalter hier kann das Spiel langsamer oder instabil machen.",
    [UI_MENU_DBG_GROUP_LIVE] = "Live-Werte",
    [UI_MENU_DBG_GROUP_SWITCHES] = "Debug-Schalter",
    [UI_MENU_DBG_GROUP_ACTIONS] = "Bericht",
    [UI_MENU_DBG_FPS] = "Bildrate",
    [UI_MENU_DBG_FRAME] = "Frame-Zeit",
    [UI_MENU_DBG_REPLAY] = "Replay-Zeit",
    [UI_MENU_DBG_DRAWS] = "Draws pro Bild",
    [UI_MENU_DBG_PIPES_BUILT] = "Pipelines erstellt",
    [UI_MENU_DBG_PIPES_QUEUED] = "Pipelines in Warteschlange",
    [UI_MENU_DBG_PIPES_DESC] = "Grafik-Pipelines, die seit dem ersten Öffnen des Reiters in dieser Sitzung erstellt wurden "
                               "(die Zähler laufen, solange dieser Reiter oder die volle Leistungsanzeige zu sehen ist).",
    [UI_MENU_DBG_COUNTER_DESC] = "Nur lesbar; wird aktualisiert, solange dieser Reiter offen ist.",
    [UI_MENU_DBG_STALLS] = "Stalls",
    [UI_MENU_DBG_STALLS_DESC] = "Wie oft der Stall-Watchdog kein dargestelltes Bild für die Stall-Dump-Zeit fand; "
                                "zu jedem gibt es einen Dump im Log.",
    [UI_MENU_DBG_PROFILE] = "Geräteprofil",
    [UI_MENU_DBG_MODS] = "Aktive Mods",
    [UI_MENU_DBG_BUILD] = "Spielversion",
    [UI_MENU_DBG_FIX_VS_FAULT] = "Light-Quad überspringen",
    [UI_MENU_DBG_FIX_VS_FAULT_ALL] = "Alle GPUs",
    [UI_MENU_DBG_FIX_VS_FAULT_DESC] = "Das Überspringen der Vertex-Stufe, die NVIDIA-GPUs beim Abstieg in die Schneewelt "
                                      "zum Absturz bringt (docs/dkb-testing.md). „Alle GPUs“ führt es überall aus, "
                                      "um einen AMD-Geräteverlust zu vergleichen.",
    [UI_MENU_DBG_STALL_DUMP] = "Stall-Dump-Zeit",
    [UI_MENU_DBG_STALL_DUMP_DESC] = "Sekunden ohne dargestelltes Bild, bevor das Log den Scheduler-Dump erhält. 0 schaltet es aus.",

    [UI_MENU_OV_FPS] = "%.0f FPS", [UI_MENU_OV_FPS_FG] = "%.0f (%.0f) FG", [UI_MENU_OV_FRAME_MS] = "%.1f ms", [UI_MENU_OV_GAME_PCT] = "Spiel %.0f%%",
    [UI_MENU_OV_MAX_MS] = "max. %.1f ms",
    [UI_MENU_OV_GPU] = "GPU", [UI_MENU_OV_CPU] = "CPU", [UI_MENU_OV_RAM] = "RAM", [UI_MENU_OV_VRAM] = "VRAM",
    [UI_MENU_OV_TEMP] = "Temperatur", [UI_MENU_OV_POWER] = "Leistung", [UI_MENU_OV_CLOCK] = "Takt",
    [UI_MENU_OV_NONE] = "-",
    [UI_MENU_OV_REPLAY] = "GPU-Bildvorbereitung", [UI_MENU_OV_GPU_TIME] = "GPU-Auslastung pro Bild",
    [UI_MENU_OV_PIPE_WAIT] = "Pipeline-Wartezeiten",
    [UI_MENU_OV_SHADER_WAIT] = "Shader-Wartezeiten", [UI_MENU_OV_TEX_UPLOADS] = "Textur-Uploads",
    [UI_MENU_OV_PART_GAME] = "Spiel", [UI_MENU_OV_PART_TEX] = "Textur-Wartezeiten", [UI_MENU_OV_PART_FENCE] = "GPU-Wartezeiten",
    [UI_MENU_OV_PART_PRESENT] = "Present-Wartezeiten", [UI_MENU_OV_PART_PACE] = "Bildlimit",
    [UI_MENU_OV_FMT_PCT] = "%.0f%%", [UI_MENU_OV_FMT_TEMP] = "%.0f °C", [UI_MENU_OV_FMT_POWER] = "%.0f W",
    [UI_MENU_OV_FMT_MHZ] = "%.0f MHz", [UI_MENU_OV_FMT_GB] = "%.1f GB", [UI_MENU_OV_FMT_GB_OF] = "/ %.1f GB",
    [UI_MENU_OV_GAME_GB] = "Spiel %.1f GB", [UI_MENU_OV_FMT_MS] = "%.2f ms", [UI_MENU_OV_PER_FRAME] = "%.1f pro Bild",
    [UI_MENU_OV_WINDOW] = "Fenster", [UI_MENU_OV_OUTPUT] = "Spielbild", [UI_MENU_OV_SCENE] = "3D-Szene",
    [UI_MENU_OV_SCALING] = "Skalierung", [UI_MENU_OV_LIMIT] = "Bildlimit", [UI_MENU_OV_PRESENT] = "Darstellung",
    [UI_MENU_OV_GAME_TIMING] = "Spieltempo",
    [UI_MENU_OV_FMT_SIZE] = "%ux%u", [UI_MENU_OV_FMT_SCENE] = "%ux%u, %.0f%%",
    [UI_MENU_OV_FMT_UPSCALE] = "%ux%u -> %ux%u",
    [UI_MENU_OV_NO_UPSCALER] = "kein Upscaler",
    [UI_MENU_OV_FMT_SHARP] = "%s, Schärfe %d%%", [UI_MENU_OV_SCALE_NONE] = "keine (1:1)",
    [UI_MENU_OV_SCALE_BILINEAR] = "bilinear",
};

// Spanish menu text.
static const char *const text_es[UI_TEXT_COUNT] = {
    [UI_MENU_SPLASH_STARTING] = "INICIANDO", [UI_MENU_SPLASH_SHADERS] = "PREPARANDO SHADERS",
    [UI_MENU_SPLASH_PIPELINES] = "CREANDO PIPELINES", [UI_MENU_SPLASH_GAME] = "INICIANDO EL JUEGO",
    [UI_MENU_SPLASH_COUNT_SHADERS] = "%s de %s shaders", [UI_MENU_SPLASH_COUNT_PIPELINES] = "%s de %s pipelines",
    [UI_MENU_SPLASH_LEFT_SECONDS] = "quedan unos %d s para este paso",
    [UI_MENU_SPLASH_LEFT_MINUTES] = "quedan unos %d min para este paso",
    [UI_MENU_SPLASH_VERSION] = "v%s  \xc2\xb7  juego %s",
    [UI_MENU_SPLASH_TIP_FULLSCREEN] = "F11 alterna entre ventana y pantalla completa.",
    [UI_MENU_SPLASH_TIP_SETTINGS] = "En el juego, F1 o Esc abren los ajustes, igual que el botón Home de un mando.",
    [UI_MENU_SPLASH_TIP_OVERLAY] = "En el juego, F10 muestra el indicador de rendimiento.",
    [UI_MENU_SPLASH_TIP_GRAPHICS] = "El escalador y el HDR están en la pestaña Gráficos de los ajustes.",
    [UI_MENU_SPLASH_TIP_FRAME_RATE] = "El límite de fotogramas y la generación de fotogramas están en la pestaña Pantalla de los ajustes.",
    [UI_MENU_SPLASH_TIP_REMAP] = "Los botones y las teclas se pueden reasignar en la pestaña Controles de los ajustes.",
    [UI_MENU_SPLASH_TIP_KEPT] = "Lo que se prepara ahora se conserva, así que los próximos inicios serán más rápidos.",
    [UI_MENU_SPLASH_TIP_TABS] = "En los ajustes, Q y E cambian de pestaña.",
    [UI_MENU_PAD_DEVICE] = "Mando", [UI_MENU_PAD_DEVICE_AUTO_FMT] = "Automático: %s",
    [UI_MENU_PAD_DEVICE_DESC] = "Elige qué mando usar. Los cambios se aplican al instante.\n\n"
        "Con el modo cooperativo desactivado, los mandos recién conectados pueden pasar a ser el del Jugador 1. "
        "Si el mando activo se desconecta, lo sustituye otro mando disponible.\n\n"
        "Las elecciones manuales se aplican al instante. El modo de un jugador y el cooperativo guardan asignaciones "
        "del Jugador 1 por separado. Automático empieza con un mando disponible.\n\n"
        "El teclado y el ratón siguen disponibles.",
    [UI_MENU_COOP] = "Modo cooperativo",
    [UI_MENU_COOP_DESC] = "Activado: un segundo mando conectado puede jugar como Jugador 2.\n\n"
        "Desactivado: un mando recién conectado puede pasar a ser el Jugador 1. Vuelve a conectar un mando que ya esté conectado o selecciónalo en Mando.",
    [UI_MENU_PAD2_DEVICE] = "Mando del Jugador 2",
    [UI_MENU_PAD2_DEVICE_DESC] = "Automático usa un mando disponible. Una asignación manual reserva ese mando para el Jugador 2 "
        "cuando otro mando puede jugar como Jugador 1. El Jugador 1 tiene prioridad si ambas asignaciones indican el mismo mando.",
    [UI_MENU_PAD2_NEEDS_COOP] = "Requiere el modo cooperativo",
    [UI_MENU_PAD_SHORTCUTS] = "Atajos del mando",
    [UI_MENU_PAD_SHORTCUTS_DESC] = "Activado: Plus + Minus o Guía/Home abre los ajustes, y L3 + R3 cambia el indicador de rendimiento.\n\n"
        "Desactivado: el mando no tiene atajos y todos los botones van al juego (útil en Steam Deck, cuyos atajos propios usan estos botones). "
        "La tecla F1 del teclado sigue abriendo los ajustes.",
    [UI_MENU_PAD_FULLSCREEN_HOLD] = "Atajo de pantalla completa mantenido",
    [UI_MENU_PAD_FULLSCREEN_HOLD_DESC] = "Desactivado: Plus + Minus abre o cierra los ajustes.\n\n"
        "Activado: mantén Plus + Minus durante 0,5 segundos para alternar la pantalla completa.\n\n"
        "Guía/Home y la tecla F1 del teclado siguen disponibles en ambos modos.",
    [UI_MENU_SHORTCUT_SETTINGS_COMBO_DESC] = "Pulsa a la vez los botones Plus y Minus que se muestran para abrir o cerrar los ajustes.\n\n"
        "Este atajo sigue la asignación actual de botones.\n\nEquivalente en teclado: F1.",
    [UI_MENU_SHORTCUTS] = "Atajos",
    [UI_MENU_SHORTCUT_READONLY] = "Atajos de solo lectura",
    [UI_MENU_SHORTCUT_SETTINGS] = "Abrir el menú de ajustes",
    [UI_MENU_SHORTCUT_SETTINGS_DESC] = "Pulsa el botón Guía o Home para abrir o cerrar los ajustes.\n\nEquivalente en teclado: F1.\n\n"
        "El cliente o el sistema operativo deben pasar este botón al juego.",
    [UI_MENU_SHORTCUT_FULLSCREEN] = "Alternar pantalla completa",
    [UI_MENU_SHORTCUT_FULLSCREEN_DESC] = "Mantén pulsados a la vez los dos botones que se muestran durante 0,5 segundos para alternar la pantalla completa.\n\n"
        "Suelta ambos antes de repetir.\n\nEquivalente en teclado: F11.",
    [UI_MENU_SHORTCUT_PERFORMANCE] = "Alternar datos de rendimiento",
    [UI_MENU_SHORTCUT_PERFORMANCE_DESC] = "Pulsa a la vez los dos botones de clic de palanca para recorrer los datos de rendimiento: "
        "Desactivado, FPS, Completo y Desglose.\n\nEste atajo sigue la asignación actual de los clics de palanca.\n\nEquivalente en teclado: F10.",
    [UI_MENU_PAD_CONNECTED] = "Conectado",
    [UI_MENU_PAD_WAITING] = "Conecta un mando para continuar",
    [UI_MENU_PAD_NONE] = "Ningún mando conectado",
    [UI_MENU_PAD_SAVED] = "Mando guardado",
    SWKBD("Introducir texto", "Introduce un nombre", "Caballo", "Aceptar", "Cancelar", "Mando: A = Aceptar, B = Cancelar"),

    [UI_MENU_TITLE] = "Ajustes",
    [UI_MENU_TAB_DISPLAY] = "Pantalla", [UI_MENU_TAB_GRAPHICS] = "Gráficos",
    [UI_MENU_TAB_GAME] = "Juego", [UI_MENU_TAB_SOUND] = "Sonido",
    [UI_MENU_TAB_CONTROLS] = "Controles", [UI_MENU_TAB_MENU] = "Menú", [UI_MENU_TAB_ADVANCED] = "Avanzado",
    [UI_MENU_TAB_AMIIBO] = "Amiibo",
    [UI_MENU_CONTINUE] = "Continuar", [UI_MENU_QUIT] = "Salir del juego",
    [UI_MENU_ON] = "Sí", [UI_MENU_OFF] = "No", [UI_MENU_AUTO] = "Automático", [UI_MENU_IS_DEFAULT] = "Predeterminado",
    [UI_MENU_AFTER_RESTART] = "Requiere reiniciar", [UI_MENU_SET_BY_ENV] = "Bloqueado por una variable de entorno",
    [UI_MENU_SAVE_FAILED] = "no se pudieron guardar los ajustes",
    [UI_MENU_VERSION] = "DKB Recomp %s, juego %s",
    [UI_MENU_SUPPORT] = "Apoya el proyecto: ko-fi.com/lucasblippng",

    [UI_MENU_FULLSCREEN] = "Pantalla completa", [UI_MENU_FULLSCREEN_DESC] = "Ocupa toda la pantalla con el juego; F11 lo alterna.",
    [UI_MENU_WINDOW_MODE] = "Modo de ventana",
    [UI_MENU_WINDOW_MODE_DESC] = "F11 alterna entre Ventana y el último modo de pantalla completa que usaste.",
    [UI_MENU_WINDOW_MODE_WINDOWED] = "Ventana", [UI_MENU_WINDOW_MODE_BORDERLESS] = "Ventana sin bordes",
    [UI_MENU_WINDOW_MODE_FULLSCREEN] = "Pantalla completa",
    [UI_MENU_WINDOW_SIZE] = "Tamaño de la ventana", [UI_MENU_WINDOW_SIZE_DESC] = "Define el tamaño de la ventana en el modo Ventana.",
    [UI_MENU_WINDOW_SIZE_CUSTOM] = "Personalizado",
    [UI_MENU_WINDOWED_ONLY] = "Solo disponible en modo ventana",
    [UI_MENU_PRESENT] = "Sincronización de fotogramas", [UI_MENU_PRESENT_DESC] = "VSync espera a que la pantalla se actualice.\n"
                             "Mailbox muestra el último fotograma terminado en cada actualización, si es compatible.\n"
                             "Immediate envía los fotogramas en cuanto están listos y puede causar desgarros de imagen.",
    [UI_MENU_PRESENT_MAILBOX] = "Mailbox", [UI_MENU_PRESENT_VSYNC] = "VSync", [UI_MENU_PRESENT_IMMEDIATE] = "Immediate",
    [UI_MENU_PRESENT_IN_USE] = "en uso: %s",
    [UI_MENU_FRAME_GEN] = "Generación de fotogramas (experimental)",
    [UI_MENU_FRAME_GEN_DESC] = "Muestra fotogramas generados entre cada dos fotogramas del juego para un movimiento más fluido, a costa de algo más de retardo de entrada. "
                               "Los movimientos rápidos y los cortes de cámara pueden mostrar artefactos.\n\n"
                               "Desactivado: solo los fotogramas del propio juego, sin retardo añadido. Automático: un fotograma por cada actualización de la pantalla, "
                               "mostrado un fotograma del juego más tarde. De 2x a 8x: esa cantidad de fotogramas por cada uno del juego, sin pasar de lo que la pantalla puede mostrar.\n\n"
                               "Necesita que la sincronización de fotogramas sea Mailbox o Immediate. "
                               "Los fotogramas generados se omiten tras un tirón y cuando el siguiente fotograma del juego ya está esperando.",
    [UI_MENU_FRAME_GEN_2X] = "2x", [UI_MENU_FRAME_GEN_3X] = "3x", [UI_MENU_FRAME_GEN_4X] = "4x", [UI_MENU_FRAME_GEN_5X] = "5x",
    [UI_MENU_FRAME_GEN_6X] = "6x", [UI_MENU_FRAME_GEN_7X] = "7x", [UI_MENU_FRAME_GEN_8X] = "8x",
    [UI_MENU_FRAME_GEN_VSYNC] = "inactiva con VSync",
    [UI_MENU_FRAME_GEN_BY] = "Generación de fotogramas mediante",
    [UI_MENU_FRAME_GEN_BY_DESC] = "Integrada crea los fotogramas solo a partir de la imagen. AMD FSR 3.1 usa además la profundidad y el movimiento de la escena "
                                  "y un flujo óptico, lo que requiere más tiempo de GPU. NVIDIA DLSS usa los mismos datos con DLSS Frame Generation, "
                                  "en una RTX serie 40 o posterior (lo decide NGX; solo en Windows). "
                                  "Ambas generan únicamente fotogramas 2x.\n\n"
                                  "Ambas necesitan un escalador temporal (DLSS, FSR 3.1 o FSR 4) con el 3D dibujado por debajo del tamaño de salida; "
                                  "un fotograma que no puedan generar recibe el de la opción integrada.\n\n"
                                  "AMD FSR 4 (ML) los genera con la generación de fotogramas por aprendizaje automático de AMD, a partir de un paquete que creas "
                                  "con tu propia copia de la biblioteca de AMD (docs/dkb-framegen.md). Necesita el mismo escalador y "
                                  "un reinicio después de elegirla por primera vez.",
    [UI_MENU_FRAME_GEN_BUILTIN] = "Integrada", [UI_MENU_FRAME_GEN_FSR3] = "AMD FSR 3.1", [UI_MENU_FRAME_GEN_FSR4] = "AMD FSR 4 (ML)",
    [UI_MENU_FRAME_GEN_DLSS] = "NVIDIA DLSS",
    [UI_MENU_FRAME_GEN_BY_NEEDS] = "necesita DLSS, FSR 3.1 o FSR 4 con el 3D por debajo del tamaño de salida",
    [UI_MENU_MIRROR_BUDGET] = "Límite de memoria de espejo",
    [UI_MENU_MIRROR_BUDGET_DESC] = "Un tope para la memoria de vídeo que ocupan en conjunto las copias de la memoria del juego (modo de memoria de GPU: Espejo), "
                                   "para que quede espacio para texturas en una tarjeta pequeña. "
                                   "Automático permite una cuarta parte de la tarjeta, como máximo 3 GiB, y una octava parte en una tarjeta de 4,5 GiB o menos. "
                                   "Si se rechaza una copia, la GPU la lee de la memoria del sistema. Pruébalo cuando el juego vaya más lento tras un rato en una tarjeta de 8 GB o menos.",
    [UI_MENU_MIRROR_BUDGET_NONE] = "Sin límite", [UI_MENU_FMT_MIB] = "%s MiB",
    [UI_MENU_LOD_BIAS] = "Detalle de texturas con escalado (experimental)",
    [UI_MENU_LOD_BIAS_AMD] = "Regla de AMD",
    [UI_MENU_LOD_BIAS_DESC] = "Con FSR 3.1, FSR 4 o DLSS y una resolución de escena 3D distinta de Completa, las texturas se eligen para la imagen pequeña y se ven borrosas tras el escalado.\n\n"
                              "Desactivado: el detalle de texturas del propio juego. Automático: las texturas se eligen para el tamaño escalado, así que las superficies y el texto sobre ellas se ven más nítidos; "
                              "los patrones finos pueden parpadear más. Regla de AMD: un nivel más nítido que Automático, como recomienda la documentación de FSR de AMD; "
                              "los patrones finos pueden parpadear aún más. No tiene efecto con el escalador del propio juego.\n\nSe aplica tras reiniciar.",
    [UI_MENU_GPU] = "Tarjeta gráfica", [UI_MENU_GPU_DESC] = "Elige qué tarjeta gráfica ejecuta el juego. Usa Automático salvo que necesites seleccionar una tarjeta concreta.",
    [UI_MENU_GPU_AUTO] = "Automático",
    [UI_MENU_PERF_OVERLAY] = "Indicador de rendimiento",
    [UI_MENU_PERF_OVERLAY_DESC] = "Muestra los FPS arriba a la derecha. Contador los muestra como un número grande sin fondo. Completo muestra además un gráfico del tiempo de fotograma y estadísticas del hardware. "
                                  "Desglose divide cada fotograma del gráfico en sus partes: el trabajo del propio juego, la preparación de fotogramas de la GPU, "
                                  "las esperas según aquello que se esperaba y el límite de fotogramas. Pulsa F10 para recorrer los modos.",
    [UI_MENU_PERF_OFF] = "Desactivado", [UI_MENU_PERF_FPS] = "FPS", [UI_MENU_PERF_FULL] = "Completo", [UI_MENU_PERF_BREAKDOWN] = "Desglose",
    [UI_MENU_PERF_COUNTER] = "Contador",
    // printf format of the overlay line in FPS mode: the frame rate
    [UI_PERF_LINE_FPS] = "%.0f fps",
    [UI_PERF_LINE_FPS_FG] = "%.0f fps (%.0f) FG",
    // the small label beside the number in Counter mode
    [UI_PERF_FPS_LABEL] = "FPS",
    [UI_MENU_RESOLUTION_GROUP] = "Resolución",
    [UI_MENU_DISPLAY_OUTPUT] = "Salida de pantalla",
    [UI_MENU_RENDER_OPTIONS] = "Opciones de renderizado",
    [UI_MENU_OUTPUT_RES] = "Resolución de renderizado",
    [UI_MENU_ULTRAWIDE] = "Ultrapanorámico",
    [UI_MENU_ENABLE_ULTRAWIDE] = "Activar ultrapanorámico",
    [UI_MENU_ULTRAWIDE_DESC] = "Amplía la vista del juego para pantallas 21:9 y 32:9.",
    [UI_MENU_WIDE_RES] = "Resolución de renderizado",
    [UI_MENU_WIDE_RES_DESC] = "Define la resolución de la imagen del juego antes de escalarla a tu pantalla. "
                             "Las resoluciones altas pueden verse más nítidas y usan más potencia de GPU y memoria de vídeo.\n\n"
                             "Activa Ultrapanorámico para ver las opciones 21:9 y 32:9.",
    [UI_MENU_HUD_POSITION] = "Posición del HUD",
    [UI_MENU_HUD_POSITION_DESC] = "Coloca los indicadores de las esquinas cerca de los bordes de la pantalla o los mantiene dentro de un área "
                                 "16:9 centrada. Los menús y las marcas de apuntado siguen centrados.",
    [UI_MENU_HUD_EDGES] = "Bordes de la pantalla", [UI_MENU_HUD_CENTERED] = "Centrado (16:9)",
    [UI_MENU_WIDE_DISABLED] = "Activa antes Ultrapanorámico",
    [UI_MENU_OUTPUT_RES_DESC] = "El tamaño en el que el juego dibuja su imagen y su interfaz. Por encima de 1920 x 1080 el juego necesita "
                                "más memoria de vídeo y tiempo de GPU. Un tamaño más ancho (21:9) amplía la vista de la cámara y lleva "
                                "el HUD a las esquinas de la pantalla; uno más alto (16:10, Steam Deck) lo lleva a los bordes superior "
                                "e inferior.",
    [UI_MENU_RENDER_SCALE] = "Escala de renderizado 3D",
    [UI_MENU_RENDER_SCALE_DESC] = "Tamaño de la escena 3D respecto a la resolución del juego; el FSR del juego la escala a "
                                  "ese tamaño. Por encima del 100 % suaviza los bordes dentados (supermuestreo) con un alto coste de GPU.",
    [UI_MENU_RENDER_SCALE_GAME] = "Juego (83 %)",
    [UI_MENU_SCENE_RES] = "Resolución de la escena 3D",
    [UI_MENU_SCENE_RES_DESC] = "Auto deja que el juego escale su escena 3D según la carga, normalmente a dos tercios de la resolución de renderizado "
                               "por lado, y luego la amplíe. Completa dibuja la escena 3D a toda la resolución de renderizado: una "
                               "imagen más nítida con mayor coste de GPU, y no se usan el escalador ni DLSS. Se aplica en el próximo inicio.",
    [UI_MENU_SCENE_RES_AUTO] = "Auto (juego)", [UI_MENU_SCENE_RES_FULL] = "Completa",
    [UI_MENU_UPSCALER] = "Método de escalado",
    [UI_MENU_UPSCALER_DESC] = "Lo que amplía la escena 3D del juego. Propio del juego mantiene el escalador del juego. NVIDIA DLSS (compilación para Windows o Linux, GPU RTX, "
                              "con su modelo junto al juego: nvngx_dlss.dll, o libnvidia-ngx-dlss.so.<versión> en Linux), AMD FSR 3.1, AMD FSR 4 e Intel XeSS (libxess.dll junto a dkb.exe) lo sustituyen; DLSS se aplica en el próximo inicio. "
                              "Cómo se ajusta después la imagen terminada a la ventana lo decide el filtro de escalado de la ventana.",
    [UI_MENU_UPSCALER_GAME] = "Propio del juego", [UI_MENU_UPSCALER_DLSS] = "NVIDIA DLSS",
    [UI_MENU_UPSCALER_FSR3] = "AMD FSR 3.1", [UI_MENU_UPSCALER_FSR4] = "AMD FSR 4", [UI_MENU_UPSCALER_XESS] = "Intel XeSS",
    [UI_MENU_DLSS_NOT_IN_BUILD] = "DLSS requiere la compilación para Windows o Linux",
    [UI_MENU_PRESET] = "Preajuste de rendimiento",
    [UI_MENU_PRESET_DESC] = "Define la resolución de renderizado, el escalador, la compresión de texturas y la generación de fotogramas "
                            "para una clase de PC. Recomendado elige el nivel según la memoria de tu GPU, la RAM y el número de procesadores. "
                            "Las opciones que ajustes a mano prevalecen sobre el preajuste. Se aplica en el próximo inicio.",
    [UI_MENU_PRESET_CUSTOM] = "Personalizado", [UI_MENU_PRESET_RECOMMENDED] = "Recomendado", [UI_MENU_PRESET_MINIMUM] = "1 Mínimo",
    [UI_MENU_PRESET_LOW] = "2 Bajo", [UI_MENU_PRESET_MEDIUM] = "3 Medio", [UI_MENU_PRESET_HIGH] = "4 Alto",
    [UI_MENU_PRESET_ULTRA] = "5 Ultra",
    [UI_MENU_PRESET_DECK_ACTIVE] = "Perfil portátil activo",
    [UI_MENU_PRESET_DECK_DESC] = "El perfil portátil (device_profile) aporta sus propios valores predeterminados. Puedes ajustar cada opción por separado. "
                                 "Para usar los preajustes de rendimiento, establece device_profile en desktop y reinicia.",
    [UI_MENU_DLSS_MODE] = "Modo de calidad del escalador",
    [UI_MENU_DLSS_MODE_DESC] = "Cuánto amplían DLSS, FSR 3.1 o FSR 4 la escena 3D: DLAA la dibuja al tamaño de salida, "
                               "Ultra Rendimiento a un tercio de este. Se usa mientras la resolución de la escena 3D sea Auto. Se aplica en el próximo inicio.",
    [UI_MENU_DLSS_MODE_DLAA] = "DLAA (nativo)", [UI_MENU_DLSS_MODE_QUALITY] = "Calidad",
    [UI_MENU_DLSS_MODE_BALANCED] = "Equilibrado", [UI_MENU_DLSS_MODE_PERFORMANCE] = "Rendimiento",
    [UI_MENU_DLSS_MODE_ULTRA_PERF] = "Ultra Rendimiento",
    [UI_MENU_DLSS_PRESET] = "Modelo de DLSS",
    [UI_MENU_DLSS_PRESET_DESC] = "Qué modelo de DLSS realiza el escalado. Automático usa el modelo transformer K, y L en Ultra Rendimiento. J y K son los modelos transformer de DLSS 4; L y M, los de DLSS 4.5. M es más nítido, pero cuesta unas tres veces el tiempo de GPU de K. Se aplica en el próximo escalado.",
    [UI_MENU_DLSS_PRE_TONEMAP] = "DLSS antes del tone mapping",
    [UI_MENU_DLSS_PRE_TONEMAP_DESC] = "Escala la iluminación 3D sin procesar antes del bloom, el resplandor y la gradación de color, y luego aplica esos efectos limpiamente a la resolución completa de la pantalla. "
                                      "Reduce los brillos parpadeantes, los destellos y los halos oscuros tanto en SDR como en HDR, con un uso algo mayor de GPU y VRAM.",
    [UI_MENU_DLSS_PRE_TONEMAP_DOF] = "Desenfoque de fondo (DoF)",
    [UI_MENU_DLSS_PRE_TONEMAP_DOF_DESC] = "Con DLSS antes del tone mapping activado, elige cuándo se aplica el desenfoque de fondo habitual del juego. "
                                          "Antes de DLSS mantiene el orden del juego con bordes más suaves en primer plano; Después de DLSS afina primero el mundo 3D y desenfoca el fondo a resolución completa.",
    [UI_MENU_DLSS_PRE_TONEMAP_DOF_PRE] = "Antes de DLSS",
    [UI_MENU_DLSS_PRE_TONEMAP_DOF_POST] = "Después de DLSS",
    [UI_MENU_FILTER] = "Filtro de escalado de la ventana",
    [UI_MENU_FILTER_DESC] = "Cómo se escala la imagen terminada a la ventana, con cualquier método de escalado. AMD FSR 1, el predeterminado, "
                            "amplía con el escalador adaptativo a los bordes de AMD cuando la ventana es mayor que la imagen, como antes. "
                            "Lineal es el más simple y suave; Catmull-Rom y Lanczos mantienen los bordes más nítidos, y Lanczos es el que más. "
                            "Estos tres también afinan con Nitidez a cualquier tamaño de ventana y escalan la imagen HDR propia del juego. "
                            "Una ventana más pequeña que la imagen se filtra sobre los píxeles que cubre cada píxel de la ventana.",
    [UI_MENU_FILTER_LINEAR] = "Lineal", [UI_MENU_FILTER_CATMULL_ROM] = "Catmull-Rom", [UI_MENU_FILTER_LANCZOS] = "Lanczos",
    [UI_MENU_FILTER_FSR1] = "AMD FSR 1",
    [UI_MENU_FILTER_SHARPNESS_ONLY] = "ventana = salida: solo importa para Nitidez",
    [UI_MENU_ASPECT] = "Escalado de la imagen",
    [UI_MENU_ASPECT_DESC] = "Predeterminado mantiene la proporción del juego y añade barras negras si hace falta.\n"
                            "Estirar para rellenar usa toda la ventana o pantalla. La imagen solo se estira si las proporciones difieren.",
    [UI_MENU_ASPECT_FIT] = "Predeterminado", [UI_MENU_ASPECT_STRETCH] = "Estirar para rellenar",
    [UI_MENU_FOV] = "Campo de visión",
    [UI_MENU_FOV_DESC] = "Ajusta la vista de la cámara como porcentaje del ángulo original. 100% usa la vista predeterminada del juego.",
    [UI_MENU_SHARPNESS] = "Nitidez",
    [UI_MENU_SHARPNESS_DESC] = "Afina la imagen terminada al escalarla a la ventana: con AMD FSR 1 donde amplía, y "
                               "con Lineal, Catmull-Rom o Lanczos a cualquier tamaño de ventana, incluido el de la salida. 0 lo desactiva. "
                               "Demasiada nitidez muestra halos alrededor de los bordes.",
    [UI_MENU_SHARPNESS_NO_EFFECT] = "sin efecto con este filtro de escalado aquí: elige otro",
    [UI_MENU_NO_UPSCALING] = "Requiere una imagen de juego más pequeña",
    [UI_MENU_SMAA] = "Antialiasing",
    [UI_MENU_SMAA_DESC] = "Suaviza los bordes dentados de la imagen del juego y del HUD. Los niveles altos usan más tiempo de GPU; FXAA es el más económico y el más suave.",
    [UI_MENU_SMAA_LOW] = "Bajo", [UI_MENU_SMAA_MEDIUM] = "Medio", [UI_MENU_SMAA_HIGH] = "Alto", [UI_MENU_SMAA_FXAA] = "FXAA (el más rápido)",
    [UI_MENU_AO] = "Oclusión ambiental",
    [UI_MENU_AO_DESC] = "Sombras suaves de contacto en las esquinas, bajo los objetos y en las ranuras, a partir de la profundidad de la escena. Medio funciona a media resolución; Alto cuesta más tiempo de GPU.",
    [UI_MENU_DRAW_DISTANCE] = "Distancia de la decoración",
    [UI_MENU_DRAW_DISTANCE_DESC] = "A qué distancia se dibujan la hierba, las malas hierbas, las flores y las piedras pequeñas. Un valor menor es más ligero para la CPU y la GPU (a la mitad de distancia, unas 40 por ciento menos de dibujados), y la decoración aparece más cerca; uno mayor la muestra más lejos.\n\nSe aplica tras reiniciar.",
    [UI_MENU_SHADOW_HIGH] = "Sombras de alta resolución",
    [UI_MENU_SHADOW_HIGH_DESC] = "Dibuja las sombras del sol en un mapa de sombras del doble de ancho y alto (cuatro veces el detalle): bordes de sombra más nítidos y menos parpadeo, a cambio de un poco de tiempo de GPU y unos 50 MB más de memoria de vídeo.\n\nSe aplica tras reiniciar.",
    [UI_MENU_SHADOW_FAR] = "Sombras lejanas",
    [UI_MENU_SHADOW_FAR_DESC] = "Duplica la distancia que cubre el mapa de sombras del sol, de 350 a 700 metros. El mismo mapa de sombras cubre entonces el doble de distancia, así que las sombras más allá de 40 metros se suavizan: combínalo con las sombras de alta resolución.\n\nSe aplica tras reiniciar.",
    [UI_MENU_HUD_MINIMAL] = "HUD mínimo",
    [UI_MENU_HUD_MINIMAL_DESC] = "Oculta los contadores (oro, fichas, objetos, globos de regreso y botellas de vida) y mantiene los corazones, el objetivo y las indicaciones, para tener menos elementos en pantalla y menos riesgo de quemado en pantallas OLED y de plasma.\n\nSe aplica tras reiniciar.",
    [UI_MENU_HUD_COUNTERS] = "Contadores del HUD",
    [UI_MENU_HUD_COUNTERS_DESC] = "Dinámico hace desaparecer los contadores (oro, fichas, objetos, globos de regreso, botellas de vida y de adrenalina, barriles cañón) y muestra cada uno durante 4 segundos cuando cambia su número. Oculto los mantiene desactivados.\n\nSe aplica al instante.",
    [UI_MENU_HUD_OBJECTIVE] = "Objetivo del HUD",
    [UI_MENU_HUD_OBJECTIVE_DESC] = "Dinámico hace desaparecer la línea del objetivo y la muestra durante 8 segundos cuando cambia su texto. Oculto la mantiene desactivada.\n\nSe aplica al instante.",
    [UI_MENU_HUD_HEARTS] = "Corazones del HUD",
    [UI_MENU_HUD_HEARTS_DESC] = "Dinámico hace desaparecer los corazones y los muestra durante 4 segundos tras recibir daño, y mientras la salud sea baja. Oculto los mantiene desactivados.\n\nSe aplica al instante.",
    [UI_MENU_HUD_SHOWN] = "Visible",
    [UI_MENU_HUD_DYNAMIC] = "Dinámico",
    [UI_MENU_HUD_HIDDEN] = "Oculto",
    [UI_MENU_CRT] = "Filtro CRT",
    [UI_MENU_CRT_DESC] = "Da a la imagen terminada, incluido el HUD del juego, el aspecto de una pantalla CRT. Este menú y el indicador se mantienen limpios. "
                         "Cambia al instante.\n\n"
                         "Desactivado: sin pasadas adicionales ni memoria extra. Rejilla de apertura Lottes: el crt-lottes de Timothy Lottes, una rejilla de apertura plana "
                         "(un aspecto similar a PVM, no un modelo calibrado). TV doméstica Lottes: el mismo shader, curvado, con máscara de sombra y resplandor "
                         "del haz. Hyllian Fast: el crt-hyllian-fast de Hyllian, con líneas de barrido y una máscara magenta y verde. zfast CRT: el "
                         "zfast de Greg Hogan, con líneas de barrido más suaves y una máscara de apertura monocroma.\n\n"
                         "Son filtros SDR: con el HDR propio del juego se omiten, y la elección se conserva.",
    [UI_MENU_CRT_LOTTES_GRILLE] = "Rejilla de apertura Lottes", [UI_MENU_CRT_LOTTES_TV] = "TV doméstica Lottes",
    [UI_MENU_CRT_HYLLIAN] = "Hyllian Fast", [UI_MENU_CRT_ZFAST] = "zfast CRT",
    [UI_MENU_CRT_NATIVE_HDR] = "omitido con el HDR propio del juego",
    [UI_MENU_CRT_LINES] = "Líneas CRT",
    [UI_MENU_CRT_LINES_DESC] = "Las líneas de la pantalla CRT virtual en la que se dibuja la imagen, no la resolución de renderizado. Como máximo la mitad "
                               "de la altura de la ventana; el ancho sigue la proporción de la imagen. Una altura de ventana que no sea un "
                               "múltiplo exacto de las líneas puede mostrar efecto moiré.",
    [UI_MENU_CRT_LINES_240] = "240", [UI_MENU_CRT_LINES_480] = "480", [UI_MENU_CRT_LINES_720] = "720",
    [UI_MENU_COLOR] = "Color",
    [UI_MENU_COLOR_PRESET] = "Perfil de color",
    [UI_MENU_COLOR_PRESET_DESC] = "Predeterminado del juego usa los colores originales.\nVívido (OLED) aumenta el contraste y el color.\n"
                                  "Claridad hace la imagen algo más brillante y vívida.\n\n"
                                  "Si ajustas cualquier control deslizante, el perfil pasa a Personalizado.",
    [UI_MENU_COLOR_DEFAULT] = "Predeterminado del juego", [UI_MENU_COLOR_VIVID] = "Vívido (OLED)", [UI_MENU_COLOR_CLARITY] = "Claridad",
    [UI_MENU_COLOR_CUSTOM] = "Personalizado",
    [UI_MENU_COLOR_BRIGHTNESS] = "Brillo", [UI_MENU_COLOR_BRIGHTNESS_DESC] = "Hace la imagen más clara u oscura. El valor predeterminado es 0%.",
    [UI_MENU_COLOR_CONTRAST] = "Contraste",
    [UI_MENU_COLOR_CONTRAST_DESC] = "Los valores altos oscurecen las zonas oscuras y aclaran las claras. El valor predeterminado es 100%.",
    [UI_MENU_COLOR_SATURATION] = "Saturación",
    [UI_MENU_COLOR_SATURATION_DESC] = "Los valores altos hacen los colores más vivos. El valor predeterminado es 100%.",
    [UI_MENU_COLOR_GAMMA] = "Gamma",
    [UI_MENU_COLOR_GAMMA_DESC] = "Por debajo de 1,00 aclara las sombras y los tonos medios. Por encima de 1,00 los oscurece.",
    [UI_MENU_HDR_GROUP] = "HDR (experimental)",
    [UI_MENU_HDR] = "Salida HDR",
    [UI_MENU_HDR_DESC] = "Intensifica las luces altas de la imagen SDR del juego en una pantalla HDR.\n\n"
                         "Activa antes el HDR en los ajustes de pantalla del sistema.",
    [UI_MENU_HDR_NATIVE] = "HDR propio del juego",
    [UI_MENU_HDR_NATIVE_DESC] = "Usa el HDR propio del juego en la actualización 3.2.0. Las luces altas siguen el Brillo máximo hasta 1400 nits. "
                                "Este modo desactiva FSR 1, SMAA y los ajustes de color.",
    [UI_MENU_HDR_PEAK] = "Brillo máximo",
    [UI_MENU_HDR_PEAK_DESC] = "Ajusta las luces más altas al brillo máximo de tu pantalla en nits.",
    [UI_MENU_HDR_GAME] = "Brillo del juego",
    [UI_MENU_HDR_GAME_DESC] = "Define el brillo de los blancos normales del juego y del HUD. Súbelo si la imagen se ve demasiado oscura.",
    [UI_MENU_HDR_UI] = "Brillo del menú de ajustes",
    [UI_MENU_HDR_UI_DESC] = "Define el brillo de los blancos de este menú de ajustes. El HUD del juego sigue el Brillo del juego.",

    [UI_MENU_FRAME_RATE_GROUP] = "Fotogramas por segundo",
    [UI_MENU_FPS_LIMIT] = "Límite de fotogramas",
    [UI_MENU_DKB_FPS_LIMIT_DESC] = "Limita la tasa de fotogramas del juego. Frecuencia del monitor usa la frecuencia de actualización actual de tu pantalla.",
    [UI_MENU_FPS_LIMIT_DESC] = "El máximo de fotogramas por segundo que dibuja el juego. Por encima de 60 es experimental y necesita que la velocidad del juego "
                               "siga al reloj. Ilimitado es experimental.",
    [UI_MENU_FPS_30] = "30 FPS", [UI_MENU_FPS_40] = "40 FPS", [UI_MENU_FPS_45] = "45 FPS",
    [UI_MENU_FPS_60] = "60 FPS", [UI_MENU_FPS_90] = "90 FPS", [UI_MENU_FPS_120] = "120 FPS", [UI_MENU_FPS_144] = "144 FPS",
    // the monitor's refresh rate; printf format with the rate in Hz when it is known
    [UI_MENU_FPS_DISPLAY] = "Frecuencia del monitor", [UI_MENU_FPS_DISPLAY_HZ] = "Frecuencia del monitor (%.0f Hz)",
    // the monitor's rate divided evenly (frame_rate.c match_hz); printf format with that frame rate when it is known
    [UI_MENU_FPS_MATCH] = "Ajustar al monitor", [UI_MENU_FPS_MATCH_HZ] = "Ajustar al monitor (%.0f FPS)",
    [UI_MENU_FPS_UNLIMITED] = "Ilimitado",
    [UI_MENU_FPS_NEEDS_REALTIME] = "Activa \"Permitir más fotogramas por segundo\" y reinicia",
    [UI_MENU_REALTIME] = "La velocidad del juego sigue al reloj",
    [UI_MENU_REALTIME_DESC] = "Avanza el juego según el tiempo real, de modo que un fotograma lento no ralentiza el juego.",
    [UI_MENU_DKB_REALTIME] = "Permitir más fotogramas por segundo",
    [UI_MENU_DKB_REALTIME_DESC] = "Desbloquea el ajuste Límite de fotogramas, incluidas las tasas superiores a 60 FPS. "
                                "El ritmo del juego se adapta a los cambios de FPS. Este modo es experimental.",
    [UI_MENU_ANTILAG] = "AMD Anti-Lag 2 (experimental)",
    [UI_MENU_ANTILAG_DESC] = "GPU de AMD: cada fotograma empieza lo más tarde posible, para reducir el retardo de entrada. Solo se muestra donde el "
                             "controlador lo admite.",
    [UI_MENU_REFLEX] = "NVIDIA Reflex",
    [UI_MENU_REFLEX_DESC] = "GPU de NVIDIA: cada fotograma empieza lo más tarde posible, para reducir el retardo de entrada. No se usa con la generación de "
                            "fotogramas. Solo se muestra donde el controlador lo admite.",
    [UI_MENU_REFLEX2] = "NVIDIA Reflex 2 (Frame Warp)",
    [UI_MENU_REFLEX2_DESC] = "GPU de NVIDIA (nvngx_latewarp.dll): deforma cada fotograma justo antes de mostrarlo con el último giro del ratón. Excluye Reflex 1; no se usa con la generación de fotogramas.",
    [UI_MENU_REFLEX_ON] = "Sí", [UI_MENU_REFLEX_BOOST] = "Sí + Boost",
    [UI_MENU_CLOTH_REALTIME] = "Telas según el reloj",
    [UI_MENU_CLOTH_REALTIME_DESC] = "Avanza también las telas y el pelo según el tiempo real.",
    [UI_MENU_HIGHFPS_FIX] = "Correcciones para fotogramas altos",
    [UI_MENU_HIGHFPS_FIX_DESC] = "Corrige la física que falla por encima de 30 fotogramas por segundo y los objetos que se quedan translúcidos o invisibles por encima de 60.",
    [UI_MENU_GAME_LANG] = "Idioma del juego", [UI_MENU_GAME_LANG_DESC] = "Idioma de los textos y las voces del juego.",
    [UI_MENU_GAME_LANG_AUTO] = "Automático",
    [UI_MENU_OPERATION_MODE] = "Modo de consola",
    [UI_MENU_OPERATION_MODE_DESC] = "Elige qué modo de Switch usa el juego. Sobremesa es el perfil de TV. Portátil usa el perfil portátil.",
    [UI_MENU_MODE_DOCKED] = "Sobremesa", [UI_MENU_MODE_HANDHELD] = "Portátil",
    [UI_MENU_ASSUME_FOCUS] = "Seguir ejecutándose en segundo plano",
    [UI_MENU_ASSUME_FOCUS_DESC] = "Mantiene el juego en marcha mientras usas otra ventana. Desactívalo para pausarlo al cambiar de ventana.\n\n"
                                  "Pausar durante una carga puede impedir que termine.",

    [UI_MENU_AMIIBO_FOLDER] = "Carpeta de amiibo",
    [UI_MENU_AMIIBO_FOLDER_DESC] = "Qué subcarpeta de tu carpeta de amiibo muestra la lista de abajo.",
    [UI_MENU_AMIIBO_TOP] = "Carpeta principal",
    [UI_MENU_AMIIBO] = "Amiibo en el lector",
    [UI_MENU_AMIIBO_DESC] = "El amiibo que encuentra el juego cuando te pide escanear uno. Elígelo y luego usa la opción de amiibo "
                            "del juego o habla con un personaje que te pida uno; se escanea cada vez que el juego lo busca.\n\n"
                            "Ninguno: al juego se le indica que no hay lector NFC.",
    [UI_MENU_AMIIBO_NONE] = "Ninguno",
    [UI_MENU_AMIIBO_EMPTY] = "Aún no hay archivos de amiibo. Abre la carpeta de amiibo de abajo y coloca en ella tus propios volcados de etiquetas "
                             "(.bin o .nfc de Flipper), en subcarpetas si quieres. Aparecerán aquí en unos segundos.",
    [UI_MENU_AMIIBO_OPEN] = "Archivos de amiibo",
    [UI_MENU_AMIIBO_OPEN_DO] = "Abrir carpeta",
    [UI_MENU_AMIIBO_OPEN_DESC] = "Abre la carpeta de la que se leen tus archivos de amiibo, para que puedas añadirlos o quitarlos. "
                                 "La pantalla de inicio del programa de instalación también puede copiar en ella archivos o una carpeta entera.\n\n"
                                 "amiibo_dir en dkb.ini indica otra carpeta.",

    [UI_MENU_VOLUME] = "Volumen", [UI_MENU_VOLUME_DESC] = "Ajusta el volumen general del juego. Ponlo al 0% para silenciar el juego.", [UI_MENU_MUSIC_VOLUME] = "Volumen de la música", [UI_MENU_MUSIC_VOLUME_DESC] = "Solo la música, por debajo del volumen anterior. En 0 la música se apaga y los efectos y las voces se mantienen.",
    [UI_MENU_AUDIO_CHANNELS] = "Salida de audio",
    [UI_MENU_AUDIO_CHANNELS_DESC] = "Elige Estéreo o sonido envolvente 5.1. Automático usa 5.1 cuando tu dispositivo de audio predeterminado admite al menos seis canales.",
    [UI_MENU_CHANNELS_AUTO] = "Automático", [UI_MENU_CHANNELS_STEREO] = "Estéreo", [UI_MENU_CHANNELS_51] = "Envolvente 5.1",

    [UI_MENU_CONTROLLER] = "Mando", [UI_MENU_MOUSE_KEYBOARD] = "Ratón y teclado",
    [UI_MENU_MOTION] = "Controles por movimiento", [UI_MENU_MOTION_DESC] = "Apuntar con el giroscopio del mando.",
    [UI_MENU_GYRO_CALIBRATION] = "Calibración del sesgo del giroscopio",
    [UI_MENU_GYRO_CALIBRATION_DESC] = "Resta la deriva en reposo del mando, medida con la fila de calibración "
                                      "de abajo. Los valores medidos se conservan aunque esto esté desactivado.",
    [UI_MENU_GYRO_CALIBRATE] = "Calibrar giroscopio",
    [UI_MENU_GYRO_CALIBRATE_DESC] = "Mide la deriva en reposo del giroscopio y la elimina. Deja el mando sobre una superficie o "
                                    "sujétalo sin moverlo durante dos segundos.",
    [UI_MENU_GYRO_CALIBRATE_WAIT] = "Calibrando...",
    [UI_MENU_GYRO_CALIBRATED] = "%s, calibrado",
    [UI_MENU_GYRO_CALIBRATE_FAILED] = "Error de calibración",
    [UI_MENU_GYRO_CALIBRATE_MOVED] = "El mando se movió: sujétalo sin moverlo e inténtalo de nuevo",
    [UI_MENU_GYRO_AUTO_BIAS] = "Aprendizaje de la deriva del giroscopio en reposo",
    [UI_MENU_GYRO_AUTO_BIAS_DESC] = "Aprende la deriva que queda en el giroscopio cuando el mando está quieto sobre una "
                                    "mesa y la resta. Sirve para una puntería que se desliza lentamente incluso tras "
                                    "calibrar. No se aprende de un mando sujeto en la mano. Experimental.",
    [UI_MENU_RUMBLE_STRENGTH] = "Intensidad de la vibración",
    [UI_MENU_RUMBLE_STRENGTH_DESC] = "Con qué fuerza vibra el mando.",
    [UI_MENU_RUMBLE_CURVE] = "Curva de vibración",
    [UI_MENU_RUMBLE_CURVE_DESC] = "Los valores bajos hacen más fácil notar las vibraciones suaves.",
    [UI_MENU_RUMBLE_TRIGGERS] = "Vibración de los gatillos (Xbox)",
    [UI_MENU_RUMBLE_TRIGGERS_DESC] = "Activa la vibración en los gatillos de los mandos Xbox compatibles.",
    [UI_MENU_RENHDRUM] = "Vibración detallada (RenHDrum)",
    [UI_MENU_RENHDRUM_DESC] = "Reproduce la vibración HD del juego mediante RenHDrum en mandos DualSense, Switch Pro y Xbox. Automático usa la biblioteca de RenHDrum cuando está junto al juego (la instalación la descarga); Desactivado no la carga nunca, por ejemplo si un mando Switch Pro de terceros falla. Se aplica en el próximo inicio.",
    [UI_MENU_RENHDRUM_SPEAKER] = "Volumen del altavoz del mando (DualSense)",
    [UI_MENU_RENHDRUM_SPEAKER_DESC] = "Volumen del altavoz del mando DualSense que usa la vibración detallada de RenHDrum. Ponlo al 0% para silenciar el altavoz del mando conservando la vibración háptica y los gatillos adaptativos.",
    [UI_MENU_SWITCH2] = "Mandos de Switch 2 (Bluetooth)",
    [UI_MENU_SWITCH2_DESC] = "Joy-Con 2 y Pro Controller 2 por Bluetooth, con vibración HD. Para emparejar uno, mantén pulsado su botón Sync con el juego abierto; después, cualquier botón lo reconecta. Por USB funcionan sin este ajuste. Se aplica en el próximo inicio.",
    [UI_MENU_PAD_LIBUSB] = "Mandos de Switch 2 (USB / libusb)",
    [UI_MENU_PAD_LIBUSB_DESC] = "Controla el backend libusb de SDL, que activa los mandos de Switch 2 y los adaptadores de Nintendo GameCube por USB sin Steam. Automático lo activa en Windows solo cuando ya hay uno conectado al iniciar, para evitar bloqueos con algunos mandos XInput; Sí lo mantiene activado para conectar en caliente; No no carga libusb nunca. Se aplica en el próximo inicio.",
    [UI_MENU_PAD_LAYOUT] = "Disposición de botones",
    [UI_MENU_PAD_LAYOUT_DESC] = "Elige la disposición física de los botones frontales. Automático usa la disposición de Switch cuando el "
                                "botón derecho se llama A, y en caso contrario intercambia A/B y X/Y.\n\n"
                                "La disposición de Switch pone A a la derecha y X arriba. Intercambiar A/B y X/Y pone A abajo "
                                "y X a la izquierda, manteniendo las indicaciones de letras habituales.\n\n"
                                "Disposición de Switch + letras intercambiadas mantiene las posiciones de los botones de Switch e intercambia A/B y X/Y "
                                "en las indicaciones de letras tras reiniciar. Los símbolos de PlayStation siguen la disposición al iniciar.",
    [UI_MENU_PAD_LAYOUT_AUTO] = "Automático", [UI_MENU_PAD_LAYOUT_NINTENDO] = "Disposición de Switch",
    [UI_MENU_PAD_LAYOUT_XBOX] = "Intercambiar A/B y X/Y", [UI_MENU_PAD_LAYOUT_XBOX_PROMPTS] = "Disposición de Switch + letras intercambiadas",
    [UI_MENU_PAD_LAYOUT_IN_USE] = "en uso: %s",
    [UI_MENU_PAD_LAYOUT_PROMPTS_MISSING] = "faltan los archivos de indicaciones: vuelve a ejecutar la instalación",
    [UI_MENU_PAD_LAYOUT_PROMPTS_RESTART] = "Las indicaciones cambian tras reiniciar",
    [UI_MENU_DKB_PAD_LAYOUT_RESTART_DETAIL] = "Reinicia el juego para que las indicaciones de botones en pantalla coincidan con la disposición elegida.",
    [UI_MENU_PAD_PROMPTS] = "Estilo de indicaciones de botones",
    [UI_MENU_DKB_PAD_LAYOUT_DESC] = "La disposición de Switch pone A a la derecha y X arriba. "
                                    "Intercambiar A/B y X/Y pone A abajo y X a la izquierda. Los controles cambian "
                                    "al instante. Las indicaciones en pantalla se actualizan tras reiniciar.",
    [UI_MENU_PAD_PROMPTS_DESC] = "Elige los iconos de botones en pantalla. Nintendo y Xbox usan sus respectivas letras. "
                                "PlayStation usa símbolos. Automático detecta los mandos de PlayStation al iniciar. "
                                "Todos los estilos de indicaciones se aplican tras reiniciar.",
    [UI_MENU_PAD_PROMPTS_NINTENDO] = "Nintendo", [UI_MENU_PAD_PROMPTS_XBOX] = "Xbox",
    [UI_MENU_PAD_PROMPTS_PLAYSTATION] = "PlayStation",
    [UI_MENU_PAD_PROMPTS_KEYBOARD] = "Teclado",
    [UI_MENU_PAD_PROMPTS_KEYBOARD_SETUP] = "Las indicaciones de teclado necesitan volver a ejecutar la instalación (o tools/dkb_ps_prompts.py --keyboard)",
    [UI_MENU_STICK_DEADZONE] = "Zona muerta de las palancas",
    [UI_MENU_STICK_DEADZONE_DESC] = "Define cuánto debe moverse una palanca para que se registre. Súbela si el personaje o la cámara se desplazan solos.",
    [UI_MENU_TRIGGER_THRESHOLD] = "Umbral de los gatillos",
    [UI_MENU_TRIGGER_THRESHOLD_DESC] = "Cuánto hay que pulsar ZL y ZR para que cuenten como pulsados. Un valor bajo reacciona antes.",
    [UI_MENU_PAD_BACKGROUND] = "Entrada del mando en segundo plano",
    [UI_MENU_PAD_BACKGROUND_DESC] = "Activado: el mando sigue funcionando mientras otra ventana está delante.\n\n"
                                   "Desactivado: el juego ignora el mando hasta que su ventana vuelva a estar delante, igual que con el teclado. "
                                   "Los botones mantenidos al volver la ventana cuentan una vez soltados.",
    [UI_MENU_MOUSE_CAMERA] = "Cámara directa con el ratón",
    [UI_MENU_MOUSE_CAMERA_DESC] = "El movimiento del ratón gira directamente la cámara de seguimiento. En otros modos de cámara, el movimiento del ratón se interpreta como entrada de palanca.",
    [UI_MENU_MOUSE_SENS] = "Sensibilidad del ratón",
    [UI_MENU_MOUSE_SENS_DESC] = "Define cuánto gira la cámara al mover el ratón.",

    [UI_BINDS_HELP_KEYS] = "Haz clic en una asignación o pulsa Intro y luego pulsa una tecla o un botón del ratón. Supr o Retroceso la borra. "
                           "Una tecla que ya está en uso pasa a la nueva acción.",
    [UI_BINDS_HELP_PAD] = "Pulsa A en una asignación y luego pulsa un botón del mando. X la borra. Los botones que ya están en uso "
                          "se intercambian. La palanca izquierda mueve y la derecha controla la cámara.",
    [UI_BINDS_COL_KEY1] = "Principal", [UI_BINDS_COL_KEY2] = "Secundaria",
    [UI_BINDS_GROUP_BUTTONS] = "Botones", [UI_BINDS_GROUP_MOVE] = "Movimiento", [UI_BINDS_GROUP_CAMERA] = "Cámara",
    [UI_BINDS_PRESS_KEY] = "Pulsa una tecla o un botón del ratón para %s",
    [UI_BINDS_PRESS_PAD] = "Pulsa un botón del mando para %s",
    [UI_BINDS_CANCEL_HINT] = "Esc cancela, o espera %d s",
    [UI_BINDS_TAKEN] = "%s se quitó de %s", [UI_BINDS_SWAPPED] = "%s intercambiado con %s",
    [UI_BINDS_SET] = "Asignaciones para", [UI_BINDS_SET_PLAY] = "Juego", [UI_BINDS_SET_MAP] = "Mapa",
    [UI_BINDS_SET_DESC] = "Juego es el conjunto normal. Mapa es un segundo conjunto que se aplica solo mientras la pantalla del mapa 3D está abierta.",
    [UI_BINDS_HELP_MAP] = "Estas solo se aplican mientras el mapa está abierto. Una fila que quede como \"Igual que en juego\" conserva su asignación de juego; "
                          "Supr o Retroceso devuelve una fila a ese valor. Una tecla asignada a una fila del mapa se quita de las demás filas del mapa.",
    [UI_BINDS_SAME] = "Igual que en juego",
    [UI_BINDS_RESET] = "Restablecer todas las asignaciones",
    [UI_BINDS_RESET_DESC] = "Vuelve a las teclas y botones del mando predeterminados. La disposición de botones de arriba se aplica de nuevo: los botones del mando reasignados se quedan donde los pusiste hasta este restablecimiento.",
    [UI_BIND_A] = "A", [UI_BIND_B] = "B", [UI_BIND_X] = "X", [UI_BIND_Y] = "Y",
    [UI_BIND_LCLICK] = "Clic de la palanca izquierda", [UI_BIND_RCLICK] = "Clic de la palanca derecha", [UI_BIND_L] = "L",
    [UI_BIND_R] = "R", [UI_BIND_ZL] = "ZL", [UI_BIND_ZR] = "ZR", [UI_BIND_PLUS] = "Plus", [UI_BIND_MINUS] = "Minus",
    [UI_BIND_LEFT] = "Cruceta izquierda", [UI_BIND_UP] = "Cruceta arriba", [UI_BIND_RIGHT] = "Cruceta derecha",
    [UI_BIND_DOWN] = "Cruceta abajo",
    [UI_BIND_LSTICK_LEFT] = "Mover a la izquierda", [UI_BIND_LSTICK_UP] = "Mover hacia delante", [UI_BIND_LSTICK_RIGHT] = "Mover a la derecha",
    [UI_BIND_LSTICK_DOWN] = "Mover hacia atrás",
    [UI_BIND_RSTICK_LEFT] = "Cámara a la izquierda", [UI_BIND_RSTICK_UP] = "Cámara arriba", [UI_BIND_RSTICK_RIGHT] = "Cámara a la derecha",
    [UI_BIND_RSTICK_DOWN] = "Cámara abajo",
    [UI_BIND_DESC_A] = "Interactuar, recoger, hablar.", [UI_BIND_DESC_B] = "Correr, cancelar, retroceder.",
    [UI_BIND_DESC_X] = "Saltar.", [UI_BIND_DESC_Y] = "Atacar.", [UI_BIND_DESC_LCLICK] = "Agacharse.",
    [UI_BIND_DESC_RCLICK] = "Vista en primera persona.", [UI_BIND_DESC_L] = "Habilidades.",
    [UI_BIND_DESC_R] = "Lanzar un arma.", [UI_BIND_DESC_ZL] = "Escudo, fijar objetivo.", [UI_BIND_DESC_ZR] = "Arco.",
    [UI_BIND_DESC_PLUS] = "Menú, inventario.", [UI_BIND_DESC_MINUS] = "Mapa.",
    [UI_BIND_DESC_DPAD] = "Selección rápida.",
    [UI_BIND_DESC_MOVE] = "Mueve a DK como la palanca izquierda. La palanca izquierda del mando también funciona siempre.",
    [UI_BIND_DESC_CAMERA] = "Gira la cámara como la palanca derecha. El ratón y la palanca derecha del mando también "
                            "funcionan siempre.",
    [UI_DKB_BIND_A] = "Saltar. Confirma las selecciones en los menús.",
    [UI_DKB_BIND_B] = "Golpe hacia abajo. Retrocede en los menús.",
    [UI_DKB_BIND_X] = "Golpe hacia arriba.",
    [UI_DKB_BIND_Y] = "Golpe hacia delante o balanceo del bloque que llevas.",
    [UI_DKB_BIND_LCLICK] = "Usa la acción de pulsar la palanca izquierda asignada en los controles de Bananza.",
    [UI_DKB_BIND_RCLICK] = "Usa la acción de pulsar la palanca derecha asignada en los controles de Bananza.",
    [UI_DKB_BIND_L] = "Mantén pulsado para silbar y revelar el camino a tu objetivo.",
    [UI_DKB_BIND_R] = "Usa Palmada para recoger objetos cercanos y revelar objetos ocultos.",
    [UI_DKB_BIND_ZL] = "Rodar hacia delante o surfear sobre tierra mientras llevas un bloque.",
    [UI_DKB_BIND_ZR] = "Agarrar un bloque de terreno o lanzar el bloque que llevas.",
    [UI_DKB_BIND_PLUS] = "Abrir el menú de pausa.",
    [UI_DKB_BIND_MINUS] = "Abrir el mapa.",
    [UI_DKB_BIND_LEFT] = "Cambiar a la forma Bananza desbloqueada anterior.",
    [UI_DKB_BIND_UP] = "Abrir el menú de habilidades.",
    [UI_DKB_BIND_RIGHT] = "Cambiar a la siguiente forma Bananza desbloqueada.",
    [UI_DKB_BIND_DOWN] = "Abrir el modo foto cuando esté disponible.",
    [UI_DKB_BIND_MOVE] = "Mover a Donkey Kong en esta dirección.",
    [UI_DKB_BIND_CAMERA] = "Girar la cámara en esta dirección.",
    [UI_KEY_SPACE] = "Espacio", [UI_KEY_TAB] = "Tab", [UI_KEY_LSHIFT] = "Mayús izquierda", [UI_KEY_LCTRL] = "Ctrl izquierda",
    [UI_KEY_UP] = "Flecha arriba", [UI_KEY_DOWN] = "Flecha abajo", [UI_KEY_LEFT] = "Flecha izquierda",
    [UI_KEY_RIGHT] = "Flecha derecha",
    [UI_KEY_MOUSE_L] = "Ratón izquierdo", [UI_KEY_MOUSE_R] = "Ratón derecho", [UI_KEY_MOUSE_M] = "Ratón central",
    [UI_KEY_MOUSE_X1] = "Ratón 4", [UI_KEY_MOUSE_X2] = "Ratón 5",
    [UI_KEY_ENTER] = "Intro", [UI_KEY_BACKSPACE] = "Retroceso", [UI_KEY_RSHIFT] = "Mayús derecha",
    [UI_KEY_RCTRL] = "Ctrl derecha", [UI_KEY_LALT] = "Alt", [UI_KEY_CAPSLOCK] = "Bloq Mayús", [UI_KEY_INSERT] = "Insert",
    [UI_KEY_DELETE] = "Supr", [UI_KEY_HOME] = "Inicio", [UI_KEY_END] = "Fin", [UI_KEY_PAGEUP] = "Re Pág",
    [UI_KEY_PAGEDOWN] = "Av Pág", [UI_KEY_NUM_FMT] = "Num %s",
    [UI_KEY_WHEEL_UP] = "Rueda arriba", [UI_KEY_WHEEL_DOWN] = "Rueda abajo",
    [UI_PAD_SOUTH] = "Botón inferior", [UI_PAD_EAST] = "Botón derecho", [UI_PAD_WEST] = "Botón izquierdo",
    [UI_PAD_NORTH] = "Botón superior", [UI_PAD_LSTICK] = "Palanca izquierda", [UI_PAD_RSTICK] = "Palanca derecha",
    [UI_PAD_L] = "Botón izquierdo superior", [UI_PAD_R] = "Botón derecho superior", [UI_PAD_START] = "Start", [UI_PAD_BACK] = "Atrás",
    [UI_PAD_DPAD_LEFT] = "Cruceta izquierda", [UI_PAD_DPAD_UP] = "Cruceta arriba", [UI_PAD_DPAD_RIGHT] = "Cruceta derecha",
    [UI_PAD_DPAD_DOWN] = "Cruceta abajo", [UI_PAD_ZL] = "Gatillo izquierdo", [UI_PAD_ZR] = "Gatillo derecho",
    [UI_PAD_LPADDLE1] = "Botón trasero izquierdo", [UI_PAD_RPADDLE1] = "Botón trasero derecho",
    [UI_PAD_LPADDLE2] = "Botón trasero izquierdo 2", [UI_PAD_RPADDLE2] = "Botón trasero derecho 2", [UI_PAD_TOUCHPAD] = "Panel táctil",
    [UI_PAD_CROSS] = "Cruz", [UI_PAD_CIRCLE] = "Círculo", [UI_PAD_SQUARE] = "Cuadrado", [UI_PAD_TRIANGLE] = "Triángulo",

    [UI_MENU_MENU_LANG] = "Idioma de los ajustes", [UI_MENU_MENU_LANG_DESC] = "Define el idioma del menú de ajustes y del indicador de rendimiento. Predeterminado del sistema sigue "
                             "el idioma de tu sistema si el menú lo tiene, y en caso contrario usa inglés.",
    [UI_MENU_MENU_LANG_AUTO] = "Predeterminado del sistema",
    [UI_MENU_THEME] = "Tema del menú", [UI_MENU_THEME_DK] = "Donkey Kong", [UI_MENU_THEME_CLASSIC] = "Clásico",
    [UI_MENU_THEME_DESC] = "Elige el tema de Donkey Kong o el tema clásico verde y dorado.",
    [UI_MENU_HINT] = "Aviso al iniciar", [UI_MENU_HINT_TEXT] = "F1 o Minus + Plus: ajustes y Salir del juego",
    [UI_MENU_STALE_BUILD] = "Este juego se compiló con %s; la instalación es %s. Vuelve a ejecutar la instalación para actualizar el juego.",
    [UI_MENU_HINT_DESC] = "Muestra durante unos segundos cómo abrir el menú de ajustes cuando se inicia el juego.",

    [UI_MENU_ADV_WARNING] = "Estos ajustes son para pruebas y resolución de problemas. Cámbialos solo si sabes por qué.",
    [UI_MENU_GROUP_SCHED] = "Planificación", [UI_MENU_GROUP_SHADERS] = "Shaders y pipelines",
    [UI_MENU_GROUP_TEXMEM] = "Texturas y memoria", [UI_MENU_GROUP_FIXES] = "Correcciones de renderizado",
    [UI_MENU_GROUP_VULKAN] = "Vulkan", [UI_MENU_GROUP_DIAG] = "Diagnóstico",
    [UI_MENU_ASYNC_PREEMPT] = "Expropiación de núcleos virtuales",
    [UI_MENU_ASYNC_PREEMPT_DESC] = "Permite que un hilo del juego interrumpa a otro en el mismo núcleo virtual.",
    [UI_MENU_PREEMPT_OFF] = "No", [UI_MENU_PREEMPT_ON] = "Sí", [UI_MENU_PREEMPT_INHERIT] = "Solo herencia",
    [UI_MENU_REPLAY_ASYNC] = "Preparación de fotogramas de la GPU en su propio hilo",
    [UI_MENU_REPLAY_ASYNC_DESC] = "Prepara los fotogramas para la GPU en un hilo aparte en lugar de en el hilo del juego. Añade hasta un fotograma de latencia.",
    [UI_MENU_REPLAY_THREADS] = "Hilos que graban pasadas de renderizado grandes",
    [UI_MENU_REPLAY_THREADS_DESC] = "Graba los dibujados de las pasadas de renderizado grandes en esta cantidad de hilos a la vez. Automático usa 6 hilos con 12 o más procesadores lógicos y 4 con entre 6 y 11 (en AMD, solo tarjetas dedicadas, con el controlador propietario o RADV, donde se midió); Desactivado las graba en un solo hilo. Es más rápido en zonas con mucha carga en CPU con muchos núcleos.",
    [UI_MENU_TIMER_1MS] = "Temporizador de Windows de 1 ms",
    [UI_MENU_TIMER_1MS_DESC] = "Sube la resolución del temporizador del sistema a 1 ms para un ritmo de fotogramas más estable.",
    [UI_MENU_PIPE_WAIT] = "Gestión de dibujados en espera",
    [UI_MENU_PIPE_WAIT_DESC] = "Predeterminado mantiene la planificación actual con un trabajador reservado para los dibujados en espera; Antiguo (draw) usa la planificación anterior.",
    [UI_MENU_PIPE_WAIT_DEFAULT] = "Predeterminado", [UI_MENU_PIPE_WAIT_DRAW] = "Antiguo (draw)",
    [UI_MENU_PIPE_SKIP] = "Dibujados omitidos mientras se crea un pipeline",
    [UI_MENU_PIPE_SKIP_DESC] = "Qué dibujados se descartan en lugar de esperar a su pipeline.",
    [UI_MENU_PIPE_SKIP_STRICT] = "Estricto", [UI_MENU_PIPE_SKIP_ANY] = "Cualquiera",
    [UI_MENU_PIPE_SKIP_FULLSCREEN] = "Pasadas de pantalla completa",
    [UI_MENU_LIB_PREBUILD] = "Precompilación de bibliotecas de etapas",
    [UI_MENU_LIB_PREBUILD_DESC] = "Crea las bibliotecas de etapas de shaders por adelantado en segundo plano.",
    [UI_MENU_LIB_PREBUILD_THREADS] = "Hilos de precompilación de bibliotecas de etapas",
    [UI_MENU_LIB_PREBUILD_THREADS_DESC] = "Hilos que se usan para la precompilación; Automático elige un número según tu CPU.",
    [UI_MENU_PIPE_PREBUILD] = "Precompilación de pipelines",
    [UI_MENU_PIPE_PREBUILD_DESC] = "Crea por adelantado los pipelines conocidos.",
    [UI_MENU_PREWARM_XLATE] = "Precalentamiento del traductor",
    [UI_MENU_PREWARM_XLATE_DESC] = "Hilos que traducen los shaders conocidos al iniciar; Automático usa la mitad de los hilos de la CPU, como máximo 16.",
    [UI_MENU_GPL] = "Biblioteca de pipelines gráficos",
    [UI_MENU_GPL_DESC] = "Usa la extensión de bibliotecas de pipelines de Vulkan; desactívala si tu controlador falla con ella.",
    [UI_MENU_ASTC] = "Decodificación de texturas ASTC", [UI_MENU_ASTC_DESC] = "Dónde se decodifican las texturas comprimidas ASTC.",
    [UI_MENU_ASTC_AUTO] = "Automático", [UI_MENU_ASTC_GPU] = "Shader de GPU", [UI_MENU_ASTC_NATIVE] = "Nativo",
    [UI_MENU_ASTC_CPU] = "CPU",
    [UI_MENU_MEMORY] = "Modo de memoria de GPU", [UI_MENU_MEMORY_DESC] = "Cómo se comparte la memoria del juego con la GPU.",
    [UI_MENU_MEMORY_AUTO] = "Automático", [UI_MENU_MEMORY_IMPORT] = "Importar", [UI_MENU_MEMORY_MIRROR] = "Espejo",
    [UI_MENU_MEMORY_VERIFY] = "Verificar",
    [UI_MENU_TEX_ALIAS] = "Alias de texturas", [UI_MENU_TEX_ALIAS_DESC] = "Una textura nueva creada sobre la memoria de una textura activa empieza con ese contenido en lugar de vacía.",
    [UI_MENU_TEX_VRAM_PRESSURE] = "Límite de memoria de texturas", [UI_MENU_TEX_VRAM_PRESSURE_DESC] = "Porcentaje de memoria de vídeo por encima del cual se descartan las texturas que el juego ha liberado (vuelven del almacenamiento cuando se usan de nuevo). 0 las conserva.",
    [UI_MENU_ASTC_BC] = "Comprimir ASTC a BC3", [UI_MENU_ASTC_BC_DESC] = "Con el decodificador de GPU: vuelve a codificar las texturas ASTC decodificadas a BC3, una cuarta parte de la memoria de vídeo. Para GPU de 4 GB o menos; las texturas se ven algo más pixeladas.",
    [UI_MENU_LOD_GUARD] = "Protección LOD", [UI_MENU_LOD_GUARD_DESC] = "Evita que los objetos parpadeen en un lugar equivocado o que el fondo lejano se vea plano durante un fotograma, esperando a que el juego termine de reescribir los datos de nivel de detalle antes de que la GPU los lea.",
    [UI_MENU_FIX_C0] = "Corrección del búfer de constantes",
    [UI_MENU_FIX_C0_DESC] = "Rellena el banco de constantes c0 reservado por el controlador (tamaños de almacenamiento, tamaño de dispatch, tamaño de punto, instancia base) en lugar de leer ceros.",
    [UI_MENU_FIX_ZERO] = "Poner a cero la memoria de GPU nueva",
    [UI_MENU_FIX_ZERO_DESC] = "Los nuevos bloques de memoria de GPU empiezan rellenos de ceros, como la memoria de Switch.",
    [UI_MENU_LIST_RESTART] = "Reinicio de primitivas en listas",
    [UI_MENU_LIST_RESTART_DESC] = "Aplica el reinicio de primitivas del juego a los dibujados de listas de triángulos, como hace Switch. Sin él, los índices de reinicio se dibujan como vértices: triángulos largos y estirados, por ejemplo en el mapa. Necesita una GPU con primitiveTopologyListRestart.",
    [UI_MENU_BIND_SKIP] = "Omitir enlaces repetidos",
    [UI_MENU_BIND_SKIP_DESC] = "Optimización: omite los enlaces que no cambiaron.",
    [UI_MENU_SHADER_MEMO] = "Memoria de shaders", [UI_MENU_SHADER_MEMO_DESC] = "Optimización: recuerda las búsquedas de shaders.",
    [UI_MENU_PIPE_MEMO] = "Memoria de pipelines", [UI_MENU_PIPE_MEMO_DESC] = "Optimización: reutiliza el pipeline del dibujado anterior cuando su estado se repite.",
    [UI_MENU_TEX_MEMO] = "Memoria de enlaces de texturas", [UI_MENU_TEX_MEMO_DESC] = "Optimización: recuerda los descriptores de texturas entre dibujados.",
    [UI_MENU_DESC_TEMPLATE] = "Plantillas de descriptores",
    [UI_MENU_DESC_TEMPLATE_DESC] = "Optimización: actualiza los descriptores en bloque.",
    [UI_MENU_PUSH_SKIP] = "Omitir push constants repetidas",
    [UI_MENU_PUSH_SKIP_DESC] = "Optimización: omite las push constants que no cambiaron.",
    [UI_MENU_SPLIT_DRAWS] = "Envío anticipado a la GPU",
    [UI_MENU_SPLIT_DRAWS_DESC] = "Envía el trabajo de la GPU en partes cada N dibujados entre pasadas para que la GPU empiece antes; 0 lo desactiva.",
    [UI_MENU_VK_VALIDATION] = "Capa de validación",
    [UI_MENU_VK_VALIDATION_DESC] = "Comprueba cada llamada de Vulkan y ralentiza mucho el juego.",
    [UI_MENU_VK_VALIDATION_MISSING] = "La capa de validación no está instalada.",
    [UI_MENU_VK_DYN_VERTEX] = "Estado de vértices dinámico",
    [UI_MENU_VK_DYN_VERTEX_DESC] = "Fuerza la entrada de vértices dinámica activada o desactivada; el valor predeterminado depende de la GPU.",
    [UI_MENU_VK_DYN_A2C] = "Alpha to coverage dinámico",
    [UI_MENU_VK_DYN_A2C_DESC] = "Fuerza el alpha to coverage dinámico activado o desactivado. Predeterminado: desactivado en el controlador de AMD para RDNA 2 y "
                                "anteriores, que dibuja los personajes en negro con él, y activado en el resto.",
    [UI_MENU_VK_SUBGROUP_PIN] = "Fijar el tamaño de subgrupo", [UI_MENU_VK_SUBGROUP_PIN_DESC] = "Fija el tamaño de subgrupo de los shaders.",
    [UI_MENU_TRACE] = "Registro de rendimiento", [UI_MENU_TRACE_DESC] = "Escribe los tiempos de fotograma en un archivo.",
    [UI_MENU_FLIGHT] = "Grabadora de vuelo",
    [UI_MENU_FLIGHT_DESC] = "Guarda un breve historial y lo graba cuando un fotograma se congela.",
    [UI_MENU_FLIGHT_SPIKE_MS] = "Umbral de congelación (ms)",
    [UI_MENU_FLIGHT_SPIKE_MS_DESC] = "Tiempo de fotograma que cuenta como congelación.",
    [UI_MENU_INPUT_RECORD] = "Grabación de entradas",
    [UI_MENU_INPUT_RECORD_DESC] = "Escribe tus entradas en un archivo para los informes de errores.",
    [UI_MENU_OPEN_LOG] = "Abrir carpeta de registros", [UI_MENU_OPEN_LOG_DESC] = "Muestra la carpeta con los archivos de registro.",
    [UI_MENU_COPY_INFO] = "Copiar información del sistema",
    [UI_MENU_COPY_INFO_DESC] = "Copia en el portapapeles la GPU, el controlador, la CPU, la RAM y los ajustes modificados.",
    [UI_MENU_SAVE_REPORT] = "Guardar informe de errores",
    [UI_MENU_SAVE_REPORT_DESC] = "Escribe un zip con la información del sistema, los registros y los ajustes en la carpeta reports junto a dkb.exe y la muestra. Adjúntalo a una incidencia de GitHub.",
    [UI_MENU_SAVE_REPORT_DONE] = "Guardado",
    [UI_MENU_COPY_INFO_DONE] = "Copiado", [UI_MENU_ACTION_FAILED] = "no funcionó",
    [UI_MENU_RESET] = "Restablecer todos los ajustes", [UI_MENU_RESET_DESC] = "Se aplica a todas las pestañas.",
    [UI_MENU_RESET_CONFIRM] = "¿Restablecer todos los ajustes a sus valores predeterminados?", [UI_MENU_RESET_YES] = "Restablecer",
    [UI_MENU_RESET_NO] = "Cancelar",
    [UI_MENU_TAB_MODS] = "Mods",
    [UI_MENU_MODS_NOTE] = "Los cambios se aplican en el próximo inicio. Haz clic en un mod o pulsa A para activarlo o desactivarlo; izquierda y derecha lo mueven en el orden, y el primer mod gana cuando dos comparten un archivo.",
    [UI_MENU_MODS_EMPTY] = "Aún no hay mods. Pon cada mod en su propia carpeta dentro de la carpeta mods junto a dkb.exe (Abrir carpeta de mods, abajo) y reinicia el juego. Consulta docs/mods.md.",
    [UI_MENU_MODS_OFF] = "Los mods están desactivados (DKB_ROMFS_MODS=0).",
    [UI_MENU_MODS_OPEN] = "Abrir carpeta de mods",
    [UI_MENU_MODS_OPEN_DESC] = "Muestra la carpeta de mods junto a dkb.exe y la crea si no existe.",
    [UI_MENU_MODS_LOOSE] = "Archivos sueltos",
    [UI_MENU_MODS_BY] = "de %s", [UI_MENU_MODS_FILES] = "%u archivos",
    [UI_MENU_MODS_OVERRIDDEN] = "%u reemplazados por mods superiores",
    [UI_MENU_MODS_PATCHES] = "los parches de código requieren la instalación",
    [UI_MENU_MODS_DETAIL] = "%u reemplazan, %u añaden. Carpeta: %s (estructura %s).",
    [UI_MENU_TAB_DEBUG] = "Depuración",
    [UI_MENU_DBG_NOTE] = "Para pruebas e informes de errores: se muestra porque debug_menu está activado en dkb.ini (o DKB_DEBUG_MENU=1). Cambiar un interruptor aquí puede hacer el juego más lento o inestable.",
    [UI_MENU_DBG_GROUP_LIVE] = "Valores en vivo",
    [UI_MENU_DBG_GROUP_SWITCHES] = "Interruptores de depuración",
    [UI_MENU_DBG_GROUP_ACTIONS] = "Informe",
    [UI_MENU_DBG_FPS] = "Fotogramas por segundo",
    [UI_MENU_DBG_FRAME] = "Tiempo de fotograma",
    [UI_MENU_DBG_REPLAY] = "Tiempo de reproducción",
    [UI_MENU_DBG_DRAWS] = "Dibujados por fotograma",
    [UI_MENU_DBG_PIPES_BUILT] = "Pipelines creados",
    [UI_MENU_DBG_PIPES_QUEUED] = "Pipelines en cola",
    [UI_MENU_DBG_PIPES_DESC] = "Pipelines gráficos creados desde que se abrió esta pestaña por primera vez en esta sesión (los contadores funcionan mientras se muestra esta pestaña o el indicador completo).",
    [UI_MENU_DBG_COUNTER_DESC] = "Solo lectura; se actualiza mientras esta pestaña está abierta.",
    [UI_MENU_DBG_STALLS] = "Bloqueos",
    [UI_MENU_DBG_STALLS_DESC] = "Veces que el vigilante de bloqueos no encontró ningún fotograma presentado durante el tiempo de volcado de bloqueo; cada una tiene un volcado en el registro.",
    [UI_MENU_DBG_PROFILE] = "Perfil de dispositivo",
    [UI_MENU_DBG_MODS] = "Mods activos",
    [UI_MENU_DBG_BUILD] = "Versión del juego",
    [UI_MENU_DBG_FIX_VS_FAULT] = "Omisión de light-quad",
    [UI_MENU_DBG_FIX_VS_FAULT_ALL] = "Todas las GPU",
    [UI_MENU_DBG_FIX_VS_FAULT_DESC] = "La omisión de la etapa de vértices que provoca un fallo en las GPU de NVIDIA durante el descenso del Mundo de Nieve (docs/dkb-testing.md). Todas las GPU la ejecuta en todas partes, para comparar una pérdida de dispositivo en AMD.",
    [UI_MENU_DBG_STALL_DUMP] = "Tiempo de volcado de bloqueo",
    [UI_MENU_DBG_STALL_DUMP_DESC] = "Segundos sin un fotograma presentado antes de que el registro reciba el volcado del planificador. 0 lo desactiva.",

    [UI_MENU_OV_FPS] = "%.0f FPS", [UI_MENU_OV_FPS_FG] = "%.0f (%.0f) FG", [UI_MENU_OV_FRAME_MS] = "%.1f ms", [UI_MENU_OV_GAME_PCT] = "juego %.0f%%",
    [UI_MENU_OV_MAX_MS] = "máx. %.1f ms",
    [UI_MENU_OV_GPU] = "GPU", [UI_MENU_OV_CPU] = "CPU", [UI_MENU_OV_RAM] = "RAM", [UI_MENU_OV_VRAM] = "VRAM",
    [UI_MENU_OV_TEMP] = "Temperatura", [UI_MENU_OV_POWER] = "Consumo", [UI_MENU_OV_CLOCK] = "Frecuencia",
    [UI_MENU_OV_NONE] = "-",
    [UI_MENU_OV_REPLAY] = "Preparación de fotogramas de la GPU", [UI_MENU_OV_GPU_TIME] = "GPU ocupada por fotograma",
    [UI_MENU_OV_PIPE_WAIT] = "Esperas de pipelines",
    [UI_MENU_OV_SHADER_WAIT] = "Esperas de shaders", [UI_MENU_OV_TEX_UPLOADS] = "Cargas de texturas",
    [UI_MENU_OV_PART_GAME] = "Juego", [UI_MENU_OV_PART_TEX] = "Esperas de texturas", [UI_MENU_OV_PART_FENCE] = "Esperas de la GPU",
    [UI_MENU_OV_PART_PRESENT] = "Esperas de presentación", [UI_MENU_OV_PART_PACE] = "Límite de fotogramas",
    [UI_MENU_OV_FMT_PCT] = "%.0f%%", [UI_MENU_OV_FMT_TEMP] = "%.0f °C", [UI_MENU_OV_FMT_POWER] = "%.0f W",
    [UI_MENU_OV_FMT_MHZ] = "%.0f MHz", [UI_MENU_OV_FMT_GB] = "%.1f GB", [UI_MENU_OV_FMT_GB_OF] = "/ %.1f GB",
    [UI_MENU_OV_GAME_GB] = "juego %.1f GB", [UI_MENU_OV_FMT_MS] = "%.2f ms", [UI_MENU_OV_PER_FRAME] = "%.1f por fotograma",
    [UI_MENU_OV_WINDOW] = "Ventana", [UI_MENU_OV_OUTPUT] = "Imagen del juego", [UI_MENU_OV_SCENE] = "Escena 3D",
    [UI_MENU_OV_SCALING] = "Escalado", [UI_MENU_OV_LIMIT] = "Límite de fotogramas", [UI_MENU_OV_PRESENT] = "Presentación",
    [UI_MENU_OV_GAME_TIMING] = "Ritmo del juego",
    [UI_MENU_OV_FMT_SIZE] = "%ux%u", [UI_MENU_OV_FMT_SCENE] = "%ux%u, %.0f%%",
    [UI_MENU_OV_FMT_UPSCALE] = "%ux%u -> %ux%u",
    [UI_MENU_OV_NO_UPSCALER] = "sin escalador",
    [UI_MENU_OV_FMT_SHARP] = "%s, nitidez %d%%", [UI_MENU_OV_SCALE_NONE] = "ninguno (1:1)",
    [UI_MENU_OV_SCALE_BILINEAR] = "bilineal",
};

// Dutch menu text.
static const char *const text_nl[UI_TEXT_COUNT] = {
    [UI_MENU_SPLASH_STARTING] = "OPSTARTEN", [UI_MENU_SPLASH_SHADERS] = "SHADERS VOORBEREIDEN",
    [UI_MENU_SPLASH_PIPELINES] = "PIPELINES OPBOUWEN", [UI_MENU_SPLASH_GAME] = "SPEL STARTEN",
    [UI_MENU_SPLASH_COUNT_SHADERS] = "%s van %s shaders", [UI_MENU_SPLASH_COUNT_PIPELINES] = "%s van %s pipelines",
    [UI_MENU_SPLASH_LEFT_SECONDS] = "nog ongeveer %d s voor deze stap",
    [UI_MENU_SPLASH_LEFT_MINUTES] = "nog ongeveer %d min voor deze stap",
    [UI_MENU_SPLASH_VERSION] = "v%s  \xc2\xb7  spel %s",
    [UI_MENU_SPLASH_TIP_FULLSCREEN] = "Met F11 schakel je tussen een venster en volledig scherm.",
    [UI_MENU_SPLASH_TIP_SETTINGS] = "In het spel open je de instellingen met F1 of Esc, of met de Home-knop van een gamepad.",
    [UI_MENU_SPLASH_TIP_OVERLAY] = "In het spel toont F10 de prestatie-overlay.",
    [UI_MENU_SPLASH_TIP_GRAPHICS] = "De upscaler en HDR vind je op het tabblad Beeld van de instellingen.",
    [UI_MENU_SPLASH_TIP_FRAME_RATE] = "De framerate-limiet en framegeneratie staan op het tabblad Scherm van de instellingen.",
    [UI_MENU_SPLASH_TIP_REMAP] = "Knoppen en toetsen kun je opnieuw toewijzen op het tabblad Besturing van de instellingen.",
    [UI_MENU_SPLASH_TIP_KEPT] = "Wat nu wordt voorbereid, blijft bewaard, dus de volgende keren start het sneller.",
    [UI_MENU_SPLASH_TIP_TABS] = "In de instellingen wissel je met Q en E tussen de tabbladen.",
    [UI_MENU_PAD_DEVICE] = "Controller", [UI_MENU_PAD_DEVICE_AUTO_FMT] = "Automatisch: %s",
    [UI_MENU_PAD_DEVICE_DESC] = "Kies welke controller je gebruikt. Wijzigingen gelden direct.\n\n"
        "Als coöp uit staat, kunnen nieuw aangesloten controllers speler 1 overnemen. Als de actieve controller de verbinding verliest, neemt een andere beschikbare controller het over.\n\n"
        "Handmatige keuzes gelden direct. Solo en coöp bewaren elk een eigen toewijzing voor speler 1. "
        "Automatisch begint met een beschikbare controller.\n\n"
        "Toetsenbord en muis blijven beschikbaar.",
    [UI_MENU_COOP] = "Coöp",
    [UI_MENU_COOP_DESC] = "Aan: een tweede aangesloten controller kan meespelen als speler 2.\n\n"
        "Uit: een nieuw aangesloten controller kan speler 1 overnemen. Sluit een controller die al is aangesloten opnieuw aan, of kies hem bij Controller.",
    [UI_MENU_PAD2_DEVICE] = "Controller speler 2",
    [UI_MENU_PAD2_DEVICE_DESC] = "Automatisch gebruikt een beschikbare controller. Een handmatige keuze reserveert die controller voor speler 2 "
        "als een andere controller speler 1 kan zijn. Speler 1 gaat voor als beide keuzes dezelfde controller aanwijzen.",
    [UI_MENU_PAD2_NEEDS_COOP] = "Vereist coöp",
    [UI_MENU_PAD_SHORTCUTS] = "Controllersnelkoppelingen",
    [UI_MENU_PAD_SHORTCUTS_DESC] = "Aan: Plus + Minus of Guide/Home opent de instellingen, L3 + R3 wisselt de prestatie-overlay.\n\nUit: de controller heeft geen snelkoppelingen en elke knop gaat naar het spel (handig op de Steam Deck, waarvan de eigen snelkoppelingen deze knoppen gebruiken). F1 op het toetsenbord opent de instellingen nog steeds.",
    [UI_MENU_PAD_FULLSCREEN_HOLD] = "Snelkoppeling volledig scherm (ingedrukt houden)",
    [UI_MENU_PAD_FULLSCREEN_HOLD_DESC] = "Uit: Plus + Minus opent of sluit de instellingen.\n\nAan: houd Plus + Minus 0,5 seconde ingedrukt om in plaats daarvan volledig scherm te wisselen.\n\nGuide/Home en F1 op het toetsenbord blijven in beide standen beschikbaar.",
    [UI_MENU_SHORTCUT_SETTINGS_COMBO_DESC] = "Druk de getoonde Plus- en Minus-toewijzingen tegelijk in om de instellingen te openen of te sluiten.\n\nDeze snelkoppeling volgt de huidige knoptoewijzingen.\n\nOp het toetsenbord: F1.",
    [UI_MENU_SHORTCUTS] = "Snelkoppelingen",
    [UI_MENU_SHORTCUT_READONLY] = "Vaste snelkoppelingen",
    [UI_MENU_SHORTCUT_SETTINGS] = "Instellingenmenu openen",
    [UI_MENU_SHORTCUT_SETTINGS_DESC] = "Druk op de Guide- of Home-knop om de instellingen te openen of te sluiten.\n\nOp het toetsenbord: F1.\n\nDe client of het besturingssysteem moet deze knop doorgeven aan het spel.",
    [UI_MENU_SHORTCUT_FULLSCREEN] = "Volledig scherm wisselen",
    [UI_MENU_SHORTCUT_FULLSCREEN_DESC] = "Houd beide getoonde knoppen 0,5 seconde tegelijk ingedrukt om volledig scherm te wisselen.\n\nLaat beide los voordat je het herhaalt.\n\nOp het toetsenbord: F11.",
    [UI_MENU_SHORTCUT_PERFORMANCE] = "Prestatiegegevens wisselen",
    [UI_MENU_SHORTCUT_PERFORMANCE_DESC] = "Druk beide stickklik-toewijzingen tegelijk in om door de prestatiegegevens te bladeren: Uit, FPS, Volledig en dan Opsplitsing.\n\nDeze snelkoppeling volgt de huidige stickklik-toewijzingen.\n\nOp het toetsenbord: F10.",
    [UI_MENU_PAD_CONNECTED] = "Verbonden",
    [UI_MENU_PAD_WAITING] = "Sluit een controller aan om verder te gaan",
    [UI_MENU_PAD_NONE] = "Geen controller aangesloten",
    [UI_MENU_PAD_SAVED] = "Opgeslagen controller",
    SWKBD("Tekstinvoer", "Voer een naam in", "Paard", "OK", "Annuleren", "Controller: A = OK, B = Annuleren"),

    [UI_MENU_TITLE] = "Instellingen",
    [UI_MENU_TAB_DISPLAY] = "Scherm", [UI_MENU_TAB_GRAPHICS] = "Beeld",
    [UI_MENU_TAB_GAME] = "Spel", [UI_MENU_TAB_SOUND] = "Geluid",
    [UI_MENU_TAB_CONTROLS] = "Besturing", [UI_MENU_TAB_MENU] = "Menu", [UI_MENU_TAB_ADVANCED] = "Geavanceerd",
    [UI_MENU_TAB_AMIIBO] = "Amiibo",
    [UI_MENU_CONTINUE] = "Doorgaan", [UI_MENU_QUIT] = "Spel afsluiten",
    [UI_MENU_ON] = "Aan", [UI_MENU_OFF] = "Uit", [UI_MENU_AUTO] = "Automatisch", [UI_MENU_IS_DEFAULT] = "Standaard",
    [UI_MENU_AFTER_RESTART] = "Herstart vereist", [UI_MENU_SET_BY_ENV] = "Vergrendeld door omgevingsvariabele",
    [UI_MENU_SAVE_FAILED] = "instellingen opslaan mislukt",
    [UI_MENU_VERSION] = "DKB Recomp %s, spel %s",
    [UI_MENU_SUPPORT] = "Steun het project: ko-fi.com/lucasblippng",

    [UI_MENU_FULLSCREEN] = "Volledig scherm", [UI_MENU_FULLSCREEN_DESC] = "Vult het scherm met het spel; F11 wisselt.",
    [UI_MENU_WINDOW_MODE] = "Venstermodus",
    [UI_MENU_WINDOW_MODE_DESC] = "F11 wisselt tussen Venster en de laatste modus voor volledig scherm die je gebruikte.",
    [UI_MENU_WINDOW_MODE_WINDOWED] = "Venster", [UI_MENU_WINDOW_MODE_BORDERLESS] = "Randloos",
    [UI_MENU_WINDOW_MODE_FULLSCREEN] = "Volledig scherm",
    [UI_MENU_WINDOW_SIZE] = "Venstergrootte", [UI_MENU_WINDOW_SIZE_DESC] = "Stelt de grootte van het bureaubladvenster in de venstermodus in.",
    [UI_MENU_WINDOW_SIZE_CUSTOM] = "Aangepast",
    [UI_MENU_WINDOWED_ONLY] = "Alleen beschikbaar in de venstermodus",
    [UI_MENU_PRESENT] = "Framesynchronisatie", [UI_MENU_PRESENT_DESC] = "V-Sync wacht tot het scherm ververst.\n"
                             "Mailbox toont bij elke verversing het laatst voltooide frame, als dat wordt ondersteund.\n"
                             "Immediate stuurt frames door zodra ze klaar zijn en kan beeldscheuring veroorzaken.",
    [UI_MENU_PRESENT_MAILBOX] = "Mailbox", [UI_MENU_PRESENT_VSYNC] = "V-Sync", [UI_MENU_PRESENT_IMMEDIATE] = "Immediate",
    [UI_MENU_PRESENT_IN_USE] = "in gebruik: %s",
    [UI_MENU_FRAME_GEN] = "Framegeneratie (experimenteel)",
    [UI_MENU_FRAME_GEN_DESC] = "Toont gegenereerde frames tussen elke twee frames van het spel voor vloeiendere beweging, ten koste van wat invoervertraging. "
                               "Snelle beweging en camerawisselingen kunnen artefacten tonen.\n\n"
                               "Uit: alleen de eigen frames van het spel, zonder extra vertraging. Automatisch: een frame voor elke verversing van het scherm, "
                               "een spelframe later getoond. 2x tot 8x: zoveel frames per spelframe, en niet meer dan het scherm kan tonen.\n\n"
                               "Hiervoor moet Framesynchronisatie op Mailbox of Immediate staan. "
                               "Gegenereerde frames worden overgeslagen na een hapering en als het volgende spelframe al klaarstaat.",
    [UI_MENU_FRAME_GEN_2X] = "2x", [UI_MENU_FRAME_GEN_3X] = "3x", [UI_MENU_FRAME_GEN_4X] = "4x", [UI_MENU_FRAME_GEN_5X] = "5x",
    [UI_MENU_FRAME_GEN_6X] = "6x", [UI_MENU_FRAME_GEN_7X] = "7x", [UI_MENU_FRAME_GEN_8X] = "8x",
    [UI_MENU_FRAME_GEN_VSYNC] = "inactief met V-Sync",
    [UI_MENU_FRAME_GEN_BY] = "Framegeneratie door",
    [UI_MENU_FRAME_GEN_BY_DESC] = "Ingebouwd maakt de frames alleen op basis van het beeld. AMD FSR 3.1 gebruikt ook de diepte en beweging van de scène "
                                  "en een optical flow, wat meer GPU-tijd kost. NVIDIA DLSS gebruikt dezelfde invoer met DLSS Frame Generation, "
                                  "op een RTX 40 of nieuwer (NGX beslist; alleen Windows). "
                                  "Beide maken alleen 2x frames.\n\n"
                                  "Beide hebben een temporele upscaler nodig (DLSS, FSR 3.1 of FSR 4) met 3D getekend onder de uitvoergrootte; "
                                  "een frame dat ze niet kunnen maken, krijgt het ingebouwde frame.\n\n"
                                  "AMD FSR 4 (ML) maakt ze met AMD's framegeneratie op basis van machine learning, uit een pakket dat je maakt "
                                  "van je eigen kopie van AMD's bibliotheek (docs/dkb-framegen.md). Het heeft dezelfde upscaler nodig en "
                                  "een herstart nadat het voor het eerst is gekozen.",
    [UI_MENU_FRAME_GEN_BUILTIN] = "Ingebouwd", [UI_MENU_FRAME_GEN_FSR3] = "AMD FSR 3.1", [UI_MENU_FRAME_GEN_FSR4] = "AMD FSR 4 (ML)",
    [UI_MENU_FRAME_GEN_DLSS] = "NVIDIA DLSS",
    [UI_MENU_FRAME_GEN_BY_NEEDS] = "vereist DLSS, FSR 3.1 of FSR 4 met 3D onder de uitvoergrootte",
    [UI_MENU_MIRROR_BUDGET] = "Limiet voor spiegelgeheugen",
    [UI_MENU_MIRROR_BUDGET_DESC] = "Een plafond voor het videogeheugen dat de kopieën van het spelgeheugen samen innemen (GPU-geheugenmodus: Spiegelen), zodat er op een kleine kaart ruimte overblijft voor texturen. "
                                   "Automatisch staat een kwart van de kaart toe, hooguit 3 GiB, en een achtste op een kaart van 4,5 GiB of minder. "
                                   "Geheugen waarvoor een kopie is geweigerd, leest de GPU in plaats daarvan uit het systeemgeheugen. Probeer het als het spel na een tijdje vertraagt op een kaart met 8 GB of minder.",
    [UI_MENU_MIRROR_BUDGET_NONE] = "Geen limiet", [UI_MENU_FMT_MIB] = "%s MiB",
    [UI_MENU_LOD_BIAS] = "Textuurdetail bij upscaling (experimenteel)",
    [UI_MENU_LOD_BIAS_AMD] = "Regel van AMD",
    [UI_MENU_LOD_BIAS_DESC] = "Met FSR 3.1, FSR 4 of DLSS en een 3D-scèneresolutie die niet Volledig is, worden texturen gekozen voor het kleine beeld en blijven ze na het upscalen zacht.\n\n"
                              "Uit: het eigen textuurdetail van het spel. Automatisch: texturen worden gekozen voor de opgeschaalde grootte, dus oppervlakken en tekst erop zijn scherper; "
                              "fijne patronen kunnen meer flikkeren. Regel van AMD: een stap scherper dan Automatisch, zoals de FSR-documentatie van AMD aanbeveelt; "
                              "fijne patronen kunnen nog meer flikkeren. Heeft geen effect met de eigen upscaler van het spel.\n\nGeldt na een herstart.",
    [UI_MENU_GPU] = "Videokaart", [UI_MENU_GPU_DESC] = "Kies welke videokaart het spel draait. Gebruik Automatisch, tenzij je een specifieke kaart nodig hebt.",
    [UI_MENU_GPU_AUTO] = "Automatisch",
    [UI_MENU_PERF_OVERLAY] = "Prestatie-overlay",
    [UI_MENU_PERF_OVERLAY_DESC] = "Toont FPS rechtsboven. Teller toont het als groot getal zonder achtergrond. Volledig toont ook een frametijdgrafiek en hardwarestatistieken. "
                                  "Opsplitsing verdeelt elk frame in de grafiek in zijn delen: het eigen werk van het spel, de GPU-framevoorbereiding, "
                                  "de wachttijden per oorzaak en de framerate-limiet. Druk op F10 om door de standen te bladeren.",
    [UI_MENU_PERF_OFF] = "Uit", [UI_MENU_PERF_FPS] = "FPS", [UI_MENU_PERF_FULL] = "Volledig", [UI_MENU_PERF_BREAKDOWN] = "Opsplitsing",
    [UI_MENU_PERF_COUNTER] = "Teller",
    // printf format of the overlay line in FPS mode: the frame rate
    [UI_PERF_LINE_FPS] = "%.0f fps",
    [UI_PERF_LINE_FPS_FG] = "%.0f fps (%.0f) FG",
    // the small label beside the number in Counter mode
    [UI_PERF_FPS_LABEL] = "FPS",
    [UI_MENU_RESOLUTION_GROUP] = "Resolutie",
    [UI_MENU_DISPLAY_OUTPUT] = "Beeldschermuitvoer",
    [UI_MENU_RENDER_OPTIONS] = "Renderopties",
    [UI_MENU_OUTPUT_RES] = "Renderresolutie",
    [UI_MENU_ULTRAWIDE] = "Ultrawide",
    [UI_MENU_ENABLE_ULTRAWIDE] = "Ultrawide inschakelen",
    [UI_MENU_ULTRAWIDE_DESC] = "Verbreedt het gezichtsveld van het spel voor 21:9- en 32:9-schermen.",
    [UI_MENU_WIDE_RES] = "Renderresolutie",
    [UI_MENU_WIDE_RES_DESC] = "Stelt de resolutie van het spelbeeld in voordat het naar je scherm wordt geschaald. "
                             "Hogere resoluties kunnen scherper ogen en gebruiken meer GPU-kracht en videogeheugen.\n\n"
                             "Schakel Ultrawide in voor opties voor 21:9 en 32:9.",
    [UI_MENU_HUD_POSITION] = "HUD-positie",
    [UI_MENU_HUD_POSITION_DESC] = "Plaats de hoekweergaven dicht bij de schermranden, of houd ze binnen een gecentreerd 16:9-gebied. "
                                 "Menu's en richtmarkeringen blijven gecentreerd.",
    [UI_MENU_HUD_EDGES] = "Schermranden", [UI_MENU_HUD_CENTERED] = "Gecentreerd (16:9)",
    [UI_MENU_WIDE_DISABLED] = "Schakel eerst Ultrawide in",
    [UI_MENU_OUTPUT_RES_DESC] = "De grootte waarin het spel zijn beeld en interface tekent. Boven 1920 x 1080 heeft het spel "
                                "meer videogeheugen en GPU-tijd nodig. Een bredere grootte (21:9) verbreedt het gezichtsveld van de camera en verplaatst "
                                "de HUD naar de hoeken van het scherm; een hogere (16:10, Steam Deck) verplaatst hem naar de boven- "
                                "en onderrand.",
    [UI_MENU_RENDER_SCALE] = "3D-renderschaal",
    [UI_MENU_RENDER_SCALE_DESC] = "Grootte van de 3D-scène ten opzichte van de spelresolutie; de FSR van het spel schaalt hem naar "
                                  "die grootte. Boven 100 % worden gekartelde randen gladgestreken (supersampling) tegen hoge GPU-kosten.",
    [UI_MENU_RENDER_SCALE_GAME] = "Spel (83 %)",
    [UI_MENU_SCENE_RES] = "3D-scèneresolutie",
    [UI_MENU_SCENE_RES_DESC] = "Auto laat het spel zijn 3D-scène schalen naar de belasting, meestal tot tweederde van de renderresolutie "
                               "per zijde, en daarna upscalen. Volledig tekent de 3D-scène op de volledige renderresolutie: een "
                               "scherper beeld tegen hogere GPU-kosten, en de upscaler en DLSS worden niet gebruikt. Geldt bij de volgende start.",
    [UI_MENU_SCENE_RES_AUTO] = "Auto (spel)", [UI_MENU_SCENE_RES_FULL] = "Volledig",
    [UI_MENU_UPSCALER] = "Upscalingmethode",
    [UI_MENU_UPSCALER_DESC] = "Wat de 3D-scène van het spel opschaalt. Eigen van het spel houdt de upscaler van het spel. NVIDIA DLSS (Windows- of Linux-build, RTX-GPU, "
                              "het model naast het spel: nvngx_dlss.dll, of libnvidia-ngx-dlss.so.<versie> op Linux), AMD FSR 3.1, AMD FSR 4 en Intel XeSS (libxess.dll naast dkb.exe) vervangen hem; DLSS geldt bij de volgende start. "
                              "Hoe het voltooide beeld daarna in het venster past, bepaalt het Vensterschaalfilter.",
    [UI_MENU_UPSCALER_GAME] = "Eigen van het spel", [UI_MENU_UPSCALER_DLSS] = "NVIDIA DLSS",
    [UI_MENU_UPSCALER_FSR3] = "AMD FSR 3.1", [UI_MENU_UPSCALER_FSR4] = "AMD FSR 4", [UI_MENU_UPSCALER_XESS] = "Intel XeSS",
    [UI_MENU_DLSS_NOT_IN_BUILD] = "DLSS vereist de Windows- of Linux-build",
    [UI_MENU_PRESET] = "Prestatievoorinstelling",
    [UI_MENU_PRESET_DESC] = "Stelt de renderresolutie, upscaler, textuurcompressie en framegeneratie in "
                            "voor een klasse pc. Aanbevolen kiest het niveau op basis van je GPU-geheugen, RAM en aantal processors. "
                            "Opties die je handmatig instelt, gaan voor op de voorinstelling. Geldt bij de volgende start.",
    [UI_MENU_PRESET_CUSTOM] = "Aangepast", [UI_MENU_PRESET_RECOMMENDED] = "Aanbevolen", [UI_MENU_PRESET_MINIMUM] = "1 Minimaal",
    [UI_MENU_PRESET_LOW] = "2 Laag", [UI_MENU_PRESET_MEDIUM] = "3 Gemiddeld", [UI_MENU_PRESET_HIGH] = "4 Hoog",
    [UI_MENU_PRESET_ULTRA] = "5 Ultra",
    [UI_MENU_PRESET_DECK_ACTIVE] = "Handheldprofiel actief",
    [UI_MENU_PRESET_DECK_DESC] = "Het handheldprofiel (device_profile) levert zijn eigen standaardwaarden. Je kunt afzonderlijke instellingen aanpassen. "
                                 "Om prestatievoorinstellingen te gebruiken, zet je device_profile op desktop en herstart je.",
    [UI_MENU_DLSS_MODE] = "Kwaliteitsmodus upscaler",
    [UI_MENU_DLSS_MODE_DESC] = "Hoever de 3D-scène door DLSS, FSR 3.1 of FSR 4 wordt opgeschaald: DLAA tekent hem op de uitvoergrootte, "
                               "Ultra Performance op een derde ervan. Wordt gebruikt zolang de 3D-scèneresolutie Auto is. Geldt bij de volgende start.",
    [UI_MENU_DLSS_MODE_DLAA] = "DLAA (native)", [UI_MENU_DLSS_MODE_QUALITY] = "Kwaliteit",
    [UI_MENU_DLSS_MODE_BALANCED] = "Gebalanceerd", [UI_MENU_DLSS_MODE_PERFORMANCE] = "Prestaties",
    [UI_MENU_DLSS_MODE_ULTRA_PERF] = "Ultra Performance",
    [UI_MENU_DLSS_PRESET] = "DLSS-model",
    [UI_MENU_DLSS_PRESET_DESC] = "Welk DLSS-model upscalet. Automatisch gebruikt het transformermodel K, en L bij Ultra Performance. J en K zijn de transformermodellen van DLSS 4, L en M die van DLSS 4.5; M is scherper maar kost ongeveer drie keer zoveel GPU-tijd als K. Geldt bij de volgende upscaling.",
    [UI_MENU_DLSS_PRE_TONEMAP] = "DLSS vóór tonemapping",
    [UI_MENU_DLSS_PRE_TONEMAP_DESC] = "Schaalt de ruwe 3D-belichting op vóór bloom, gloed en kleurcorrectie, en voert die effecten daarna zuiver uit op de volledige schermresolutie. "
                                      "Beperkt flikkerende highlights, glinsteringen en donkere halo's in zowel SDR als HDR, met iets meer GPU en VRAM.",
    [UI_MENU_DLSS_PRE_TONEMAP_DOF] = "Achtergrondonscherpte (DoF)",
    [UI_MENU_DLSS_PRE_TONEMAP_DOF_DESC] = "Als DLSS vóór tonemapping aan staat, bepaalt dit wanneer de gewone achtergrondonscherpte van het spel wordt uitgevoerd. "
                                          "Vóór DLSS houdt de volgorde van het spel aan met zachtere voorgrondranden; Na DLSS verscherpt eerst de 3D-wereld en maakt de achtergrond onscherp op volledige resolutie.",
    [UI_MENU_DLSS_PRE_TONEMAP_DOF_PRE] = "Vóór DLSS",
    [UI_MENU_DLSS_PRE_TONEMAP_DOF_POST] = "Na DLSS",
    [UI_MENU_FILTER] = "Vensterschaalfilter",
    [UI_MENU_FILTER_DESC] = "Hoe het voltooide beeld naar het venster wordt geschaald, bij elke upscalingmethode. AMD FSR 1, de standaard, "
                            "vergroot met AMD's randadaptieve upscaler waar het venster groter is dan het beeld, zoals voorheen. "
                            "Lineair is de eenvoudigste en zachtste; Catmull-Rom en Lanczos houden randen scherper, Lanczos het meest. "
                            "Deze drie verscherpen ook met Scherpte bij elke venstergrootte en schalen het eigen HDR-beeld van het spel. "
                            "Een venster dat kleiner is dan het beeld wordt gefilterd over de pixels die elke vensterpixel bedekt.",
    [UI_MENU_FILTER_LINEAR] = "Lineair", [UI_MENU_FILTER_CATMULL_ROM] = "Catmull-Rom", [UI_MENU_FILTER_LANCZOS] = "Lanczos",
    [UI_MENU_FILTER_FSR1] = "AMD FSR 1",
    [UI_MENU_FILTER_SHARPNESS_ONLY] = "venster = uitvoer: alleen van belang voor Scherpte",
    [UI_MENU_ASPECT] = "Beeldschaling",
    [UI_MENU_ASPECT_DESC] = "Standaard behoudt de verhoudingen van het spel en voegt zo nodig zwarte balken toe.\n"
                            "Uitrekken tot vullen gebruikt het hele venster of scherm. Het beeld wordt alleen uitgerekt als de verhoudingen verschillen.",
    [UI_MENU_ASPECT_FIT] = "Standaard", [UI_MENU_ASPECT_STRETCH] = "Uitrekken tot vullen",
    [UI_MENU_FOV] = "Gezichtsveld",
    [UI_MENU_FOV_DESC] = "Past het gezichtsveld van de camera aan als percentage van de oorspronkelijke hoek. 100% gebruikt het standaardgezichtsveld van het spel.",
    [UI_MENU_SHARPNESS] = "Scherpte",
    [UI_MENU_SHARPNESS_DESC] = "Verscherpt het voltooide beeld terwijl het naar het venster wordt geschaald: met AMD FSR 1 waar het vergroot, en "
                               "met Lineair, Catmull-Rom of Lanczos bij elke venstergrootte, ook de uitvoergrootte. 0 schakelt het uit. "
                               "Te veel geeft halo's rond randen.",
    [UI_MENU_SHARPNESS_NO_EFFECT] = "geen effect met dit schaalfilter hier: kies een ander",
    [UI_MENU_NO_UPSCALING] = "Vereist een kleiner spelbeeld",
    [UI_MENU_SMAA] = "Anti-aliasing",
    [UI_MENU_SMAA_DESC] = "Gladdert gekartelde randen in het spelbeeld en de HUD. Hogere standen gebruiken meer GPU-tijd; FXAA is het goedkoopst en zachtst.",
    [UI_MENU_SMAA_LOW] = "Laag", [UI_MENU_SMAA_MEDIUM] = "Gemiddeld", [UI_MENU_SMAA_HIGH] = "Hoog", [UI_MENU_SMAA_FXAA] = "FXAA (snelst)",
    [UI_MENU_AO] = "Ambient occlusion",
    [UI_MENU_AO_DESC] = "Zachte contactschaduwen in hoeken, onder objecten en in groeven, gebaseerd op de scènediepte. Gemiddeld werkt op halve resolutie; Hoog kost meer GPU-tijd.",
    [UI_MENU_DRAW_DISTANCE] = "Decoratieafstand",
    [UI_MENU_DRAW_DISTANCE_DESC] = "Hoe ver gras, onkruid, bloemen en kleine rotsen worden getekend. Lager is lichter voor de CPU en GPU (bij de halve afstand ongeveer 40 procent minder tekenopdrachten), waarbij decoratie dichterbij verschijnt; hoger toont het verder weg.\n\nGeldt na een herstart.",
    [UI_MENU_SHADOW_HIGH] = "Schaduwen met hoge resolutie",
    [UI_MENU_SHADOW_HIGH_DESC] = "Tekent de schaduwen van de zon in een schaduwmap die twee keer zo breed en hoog is (vier keer zoveel detail): scherpere schaduwranden en minder flikkering, voor een beetje GPU-tijd en ongeveer 50 MB extra videogeheugen.\n\nGeldt na een herstart.",
    [UI_MENU_SHADOW_FAR] = "Verre schaduwen",
    [UI_MENU_SHADOW_FAR_DESC] = "Verdubbelt de afstand die de schaduwmap van de zon bestrijkt, van 350 naar 700 meter. Dezelfde schaduwmap bestrijkt dan een dubbele afstand, dus schaduwen voorbij 40 meter worden zachter: combineer het met schaduwen met hoge resolutie.\n\nGeldt na een herstart.",
    [UI_MENU_HUD_MINIMAL] = "Minimale HUD",
    [UI_MENU_HUD_MINIMAL_DESC] = "Verbergt de tellers (goud, chips, items, terugkeerballonnen en levensflesjes) en houdt de harten, het doel en de aanwijzingen, voor minder op het scherm en minder risico op inbranden op OLED- en plasmaschermen.\n\nGeldt na een herstart.",
    [UI_MENU_HUD_COUNTERS] = "HUD-tellers",
    [UI_MENU_HUD_COUNTERS_DESC] = "Dynamisch laat de tellers (goud, chips, items, terugkeerballonnen, leven- en adrenalineflesjes, kanonvaten) vervagen en brengt elke teller 4 seconden terug als het getal verandert. Verborgen houdt ze uit.\n\nGeldt direct.",
    [UI_MENU_HUD_OBJECTIVE] = "HUD-doel",
    [UI_MENU_HUD_OBJECTIVE_DESC] = "Dynamisch laat de doelregel vervagen en brengt hem 8 seconden terug als de tekst verandert. Verborgen houdt hem uit.\n\nGeldt direct.",
    [UI_MENU_HUD_HEARTS] = "HUD-harten",
    [UI_MENU_HUD_HEARTS_DESC] = "Dynamisch laat de harten vervagen en brengt ze 4 seconden terug na schade, en zolang de gezondheid laag is. Verborgen houdt ze uit.\n\nGeldt direct.",
    [UI_MENU_HUD_SHOWN] = "Zichtbaar",
    [UI_MENU_HUD_DYNAMIC] = "Dynamisch",
    [UI_MENU_HUD_HIDDEN] = "Verborgen",
    [UI_MENU_CRT] = "CRT-filter",
    [UI_MENU_CRT_DESC] = "Geeft het voltooide beeld, inclusief de HUD van het spel, de look van een CRT-scherm. Dit menu en de overlay blijven schoon. "
                         "Verandert direct.\n\n"
                         "Uit: geen extra passes en geen extra geheugen. Lottes aperture grille: crt-lottes van Timothy Lottes, een vlakke aperture grille "
                         "(een PVM-achtige look, geen gekalibreerd model). Lottes consumer TV: dezelfde shader, gekromd, met een schaduwmasker en straal-"
                         "bloom. Hyllian Fast: crt-hyllian-fast van Hyllian, scanlines en een magenta en groen masker. zfast CRT: zfast van Greg Hogan, "
                         "zachtere scanlines en een monochroom aperture-masker.\n\n"
                         "Dit zijn SDR-filters: met het eigen HDR van het spel worden ze overgeslagen en blijft de keuze bewaard.",
    [UI_MENU_CRT_LOTTES_GRILLE] = "Lottes aperture grille", [UI_MENU_CRT_LOTTES_TV] = "Lottes consumer TV",
    [UI_MENU_CRT_HYLLIAN] = "Hyllian Fast", [UI_MENU_CRT_ZFAST] = "zfast CRT",
    [UI_MENU_CRT_NATIVE_HDR] = "overgeslagen met het eigen HDR van het spel",
    [UI_MENU_CRT_LINES] = "CRT-lijnen",
    [UI_MENU_CRT_LINES_DESC] = "De lijnen van het virtuele CRT-scherm waarop het beeld wordt getekend, niet de renderresolutie. Hooguit de helft "
                               "van de hoogte van het venster; de breedte volgt de verhoudingen van het beeld. Een vensterhoogte die geen heel "
                               "veelvoud van de lijnen is, kan moiré tonen.",
    [UI_MENU_CRT_LINES_240] = "240", [UI_MENU_CRT_LINES_480] = "480", [UI_MENU_CRT_LINES_720] = "720",
    [UI_MENU_COLOR] = "Kleur",
    [UI_MENU_COLOR_PRESET] = "Kleurprofiel",
    [UI_MENU_COLOR_PRESET_DESC] = "Spelstandaard gebruikt de oorspronkelijke kleuren.\nLevendig (OLED) versterkt contrast en kleur.\n"
                                  "Helderheid maakt het beeld iets lichter en levendiger.\n\n"
                                  "Als je een schuifregelaar aanpast, wordt het profiel Aangepast.",
    [UI_MENU_COLOR_DEFAULT] = "Spelstandaard", [UI_MENU_COLOR_VIVID] = "Levendig (OLED)", [UI_MENU_COLOR_CLARITY] = "Helderheid",
    [UI_MENU_COLOR_CUSTOM] = "Aangepast",
    [UI_MENU_COLOR_BRIGHTNESS] = "Helderheid", [UI_MENU_COLOR_BRIGHTNESS_DESC] = "Maakt het beeld lichter of donkerder. De standaardwaarde is 0%.",
    [UI_MENU_COLOR_CONTRAST] = "Contrast",
    [UI_MENU_COLOR_CONTRAST_DESC] = "Hogere waarden maken donkere gebieden donkerder en lichte gebieden lichter. De standaardwaarde is 100%.",
    [UI_MENU_COLOR_SATURATION] = "Verzadiging",
    [UI_MENU_COLOR_SATURATION_DESC] = "Hogere waarden maken kleuren levendiger. De standaardwaarde is 100%.",
    [UI_MENU_COLOR_GAMMA] = "Gamma",
    [UI_MENU_COLOR_GAMMA_DESC] = "Onder 1,00 worden schaduwen en middentonen lichter. Boven 1,00 worden ze donkerder.",
    [UI_MENU_HDR_GROUP] = "HDR (experimenteel)",
    [UI_MENU_HDR] = "HDR-uitvoer",
    [UI_MENU_HDR_DESC] = "Maakt highlights in het SDR-beeld van het spel feller op een HDR-scherm.\n\n"
                         "Schakel HDR eerst in bij de beeldscherminstellingen van je systeem.",
    [UI_MENU_HDR_NATIVE] = "Eigen HDR van het spel",
    [UI_MENU_HDR_NATIVE_DESC] = "Gebruikt het eigen HDR van het spel bij update 3.2.0. Highlights volgen de Piekhelderheid tot 1400 nits. "
                                "Deze modus schakelt FSR 1, SMAA en kleuraanpassingen uit.",
    [UI_MENU_HDR_PEAK] = "Piekhelderheid",
    [UI_MENU_HDR_PEAK_DESC] = "Stel de felste highlights in op de piekhelderheid van je scherm in nits.",
    [UI_MENU_HDR_GAME] = "Spelhelderheid",
    [UI_MENU_HDR_GAME_DESC] = "Stelt de helderheid in van gewoon wit in het spel en de HUD. Verhoog hem als het beeld te donker lijkt.",
    [UI_MENU_HDR_UI] = "Helderheid instellingenmenu",
    [UI_MENU_HDR_UI_DESC] = "Stelt de helderheid in van wit in dit instellingenmenu. De HUD van het spel volgt de Spelhelderheid.",

    [UI_MENU_FRAME_RATE_GROUP] = "Framerate",
    [UI_MENU_FPS_LIMIT] = "Framerate-limiet",
    [UI_MENU_DKB_FPS_LIMIT_DESC] = "Begrenst de framerate van het spel. Verversingssnelheid van monitor gebruikt de huidige verversingssnelheid van je scherm.",
    [UI_MENU_FPS_LIMIT_DESC] = "Het maximale aantal frames per seconde dat het spel tekent. Boven 60 is experimenteel en vereist dat Spelsnelheid "
                               "de klok volgt. Onbeperkt is experimenteel.",
    [UI_MENU_FPS_30] = "30 FPS", [UI_MENU_FPS_40] = "40 FPS", [UI_MENU_FPS_45] = "45 FPS",
    [UI_MENU_FPS_60] = "60 FPS", [UI_MENU_FPS_90] = "90 FPS", [UI_MENU_FPS_120] = "120 FPS", [UI_MENU_FPS_144] = "144 FPS",
    // the monitor's refresh rate; printf format with the rate in Hz when it is known
    [UI_MENU_FPS_DISPLAY] = "Verversing van monitor", [UI_MENU_FPS_DISPLAY_HZ] = "Verversing van monitor (%.0f Hz)",
    // the monitor's rate divided evenly (frame_rate.c match_hz); printf format with that frame rate when it is known
    [UI_MENU_FPS_MATCH] = "Aanpassen aan monitor", [UI_MENU_FPS_MATCH_HZ] = "Aanpassen aan monitor (%.0f FPS)",
    [UI_MENU_FPS_UNLIMITED] = "Onbeperkt",
    [UI_MENU_FPS_NEEDS_REALTIME] = "Schakel \"Hogere framerates toestaan\" in en herstart",
    [UI_MENU_REALTIME] = "Spelsnelheid volgt de klok",
    [UI_MENU_REALTIME_DESC] = "Laat het spel in echte tijd voortgaan, zodat een trage frame het spel niet vertraagt.",
    [UI_MENU_DKB_REALTIME] = "Hogere framerates toestaan",
    [UI_MENU_DKB_REALTIME_DESC] = "Ontgrendelt de instelling Framerate-limiet, ook voor framerates boven 60 FPS. "
                                "De timing van het spel past zich aan als de FPS verandert. Deze modus is experimenteel.",
    [UI_MENU_ANTILAG] = "AMD Anti-Lag 2 (experimenteel)",
    [UI_MENU_ANTILAG_DESC] = "AMD-GPU's: elk frame begint zo laat mogelijk, voor minder invoervertraging. Alleen getoond waar de "
                             "driver het ondersteunt.",
    [UI_MENU_REFLEX] = "NVIDIA Reflex",
    [UI_MENU_REFLEX_DESC] = "NVIDIA-GPU's: elk frame begint zo laat mogelijk, voor minder invoervertraging. Niet gebruikt met "
                            "framegeneratie. Alleen getoond waar de driver het ondersteunt.",
    [UI_MENU_REFLEX2] = "NVIDIA Reflex 2 (Frame Warp)",
    [UI_MENU_REFLEX2_DESC] = "NVIDIA-GPU's (nvngx_latewarp.dll): vervormt elk frame vlak voor weergave met de laatste muisdraai. Sluit Reflex 1 uit; niet gebruikt met framegeneratie.",
    [UI_MENU_REFLEX_ON] = "Aan", [UI_MENU_REFLEX_BOOST] = "Aan + Boost",
    [UI_MENU_CLOTH_REALTIME] = "Stof op de klok",
    [UI_MENU_CLOTH_REALTIME_DESC] = "Laat stof en haar ook in echte tijd voortgaan.",
    [UI_MENU_HIGHFPS_FIX] = "Fixes voor hoge framerates",
    [UI_MENU_HIGHFPS_FIX_DESC] = "Herstelt fysica die zich misdraagt boven 30 frames per seconde, en objecten die doorzichtig of onzichtbaar blijven boven 60.",
    [UI_MENU_GAME_LANG] = "Spelstaal", [UI_MENU_GAME_LANG_DESC] = "Taal van de tekst en stemmen van het spel.",
    [UI_MENU_GAME_LANG_AUTO] = "Automatisch",
    [UI_MENU_OPERATION_MODE] = "Consolemodus",
    [UI_MENU_OPERATION_MODE_DESC] = "Kies welke Switch-modus het spel gebruikt. Docked is het tv-profiel. Handheld gebruikt het draagbare profiel.",
    [UI_MENU_MODE_DOCKED] = "Docked", [UI_MENU_MODE_HANDHELD] = "Handheld",
    [UI_MENU_ASSUME_FOCUS] = "Blijven draaien op de achtergrond",
    [UI_MENU_ASSUME_FOCUS_DESC] = "Laat het spel doorlopen terwijl je een ander venster gebruikt. Zet het uit om te pauzeren als je wegschakelt.\n\n"
                                  "Pauzeren tijdens het laden kan voorkomen dat het laden voltooid wordt.",

    [UI_MENU_AMIIBO_FOLDER] = "Amiibo-map",
    [UI_MENU_AMIIBO_FOLDER_DESC] = "Welke submap van je amiibo-map de lijst hieronder toont.",
    [UI_MENU_AMIIBO_TOP] = "Hoofdmap",
    [UI_MENU_AMIIBO] = "Amiibo bij de lezer",
    [UI_MENU_AMIIBO_DESC] = "De amiibo die het spel vindt als het vraagt om er een te scannen. Kies hem en gebruik dan de amiibo-"
                            "optie van het spel of praat met een personage dat om een amiibo vraagt; hij wordt elke keer gescand als het spel kijkt.\n\n"
                            "Geen: het spel hoort dat er geen NFC-lezer is.",
    [UI_MENU_AMIIBO_NONE] = "Geen",
    [UI_MENU_AMIIBO_EMPTY] = "Nog geen amiibo-bestanden. Open hieronder de amiibo-map en zet je eigen tag-dumps erin "
                             "(.bin of Flipper .nfc), eventueel in submappen. Ze verschijnen hier binnen enkele seconden.",
    [UI_MENU_AMIIBO_OPEN] = "Amiibo-bestanden",
    [UI_MENU_AMIIBO_OPEN_DO] = "Map openen",
    [UI_MENU_AMIIBO_OPEN_DESC] = "Opent de map waaruit je amiibo-bestanden worden gelezen, zodat je ze kunt toevoegen of verwijderen. "
                                 "Ook het startscherm van het installatieprogramma kan bestanden of een hele map erin kopiëren.\n\n"
                                 "amiibo_dir in dkb.ini geeft een andere map op.",

    [UI_MENU_VOLUME] = "Volume", [UI_MENU_VOLUME_DESC] = "Past het totale spelvolume aan. Zet het op 0% om het spel te dempen.", [UI_MENU_MUSIC_VOLUME] = "Muziekvolume", [UI_MENU_MUSIC_VOLUME_DESC] = "Alleen de muziek, onder het volume hierboven. Bij 0 is de muziek uit en blijven de effecten en stemmen.",
    [UI_MENU_AUDIO_CHANNELS] = "Audio-uitvoer",
    [UI_MENU_AUDIO_CHANNELS_DESC] = "Kies Stereo of 5.1 surround. Automatisch gebruikt 5.1 als je standaard audioapparaat minstens zes kanalen ondersteunt.",
    [UI_MENU_CHANNELS_AUTO] = "Automatisch", [UI_MENU_CHANNELS_STEREO] = "Stereo", [UI_MENU_CHANNELS_51] = "5.1 surround",

    [UI_MENU_CONTROLLER] = "Controller", [UI_MENU_MOUSE_KEYBOARD] = "Muis & toetsenbord",
    [UI_MENU_MOTION] = "Bewegingsbesturing", [UI_MENU_MOTION_DESC] = "Richten met de gyroscoop van de controller.",
    [UI_MENU_GYRO_CALIBRATION] = "Gyro-biaskalibratie",
    [UI_MENU_GYRO_CALIBRATION_DESC] = "Trekt de afwijking van de controller in rust af, gemeten met de kalibratierij "
                                      "hieronder. De gemeten waarden blijven bewaard als dit uit staat.",
    [UI_MENU_GYRO_CALIBRATE] = "Gyro kalibreren",
    [UI_MENU_GYRO_CALIBRATE_DESC] = "Meet de afwijking van de gyroscoop in rust en verwijdert die. Leg de controller neer of "
                                    "houd hem twee seconden stil.",
    [UI_MENU_GYRO_CALIBRATE_WAIT] = "Kalibreren...",
    [UI_MENU_GYRO_CALIBRATED] = "%s, gekalibreerd",
    [UI_MENU_GYRO_CALIBRATE_FAILED] = "Kalibratie mislukt",
    [UI_MENU_GYRO_CALIBRATE_MOVED] = "Controller bewogen: houd hem stil en probeer opnieuw",
    [UI_MENU_GYRO_AUTO_BIAS] = "Gyro-afwijking in rust leren",
    [UI_MENU_GYRO_AUTO_BIAS_DESC] = "Leert de afwijking die in de gyro overblijft zodra de controller stil op een "
                                    "tafel ligt, en trekt die af. Voor een richtpunt dat langzaam wegglijdt, ook na "
                                    "kalibratie. Van een controller in de hand wordt niet geleerd. Experimenteel.",
    [UI_MENU_RUMBLE_STRENGTH] = "Trillingssterkte",
    [UI_MENU_RUMBLE_STRENGTH_DESC] = "Hoe sterk de controller trilt.",
    [UI_MENU_RUMBLE_CURVE] = "Trillingscurve",
    [UI_MENU_RUMBLE_CURVE_DESC] = "Lagere waarden maken subtiele trillingen beter voelbaar.",
    [UI_MENU_RUMBLE_TRIGGERS] = "Triggertrilling (Xbox)",
    [UI_MENU_RUMBLE_TRIGGERS_DESC] = "Schakelt trilling in de triggers in op ondersteunde Xbox-controllers.",
    [UI_MENU_RENHDRUM] = "Gedetailleerde haptiek (RenHDrum)",
    [UI_MENU_RENHDRUM_DESC] = "Speelt de HD-trilling van het spel af via RenHDrum op DualSense-, Switch Pro- en Xbox-controllers. Automatisch gebruikt de bibliotheek van RenHDrum als die naast het spel staat (de installatie downloadt hem); Uit laadt hem nooit, bijvoorbeeld als een Switch Pro-pad van een andere fabrikant problemen geeft. Geldt bij de volgende start.",
    [UI_MENU_RENHDRUM_SPEAKER] = "Volume controllerspeaker (DualSense)",
    [UI_MENU_RENHDRUM_SPEAKER_DESC] = "Volume van de speaker van de DualSense-controller die de gedetailleerde haptiek van RenHDrum gebruikt. Zet het op 0% om de controllerspeaker te dempen met behoud van haptische trilling en adaptieve triggers.",
    [UI_MENU_SWITCH2] = "Switch 2-controllers (Bluetooth)",
    [UI_MENU_SWITCH2_DESC] = "Joy-Con 2 en Pro Controller 2 via Bluetooth, met HD-trilling. Om er een te koppelen, houd je de Sync-knop ingedrukt terwijl het spel open is; daarna verbindt elke knop hem opnieuw. Via USB werken ze zonder deze instelling. Geldt bij de volgende start.",
    [UI_MENU_PAD_LIBUSB] = "Switch 2-controllers (USB / libusb)",
    [UI_MENU_PAD_LIBUSB_DESC] = "Bestuurt de libusb-backend van SDL, die Switch 2-controllers en Nintendo GameCube-adapters via USB wakker maakt zonder Steam. Automatisch schakelt hem op Windows alleen in als er bij het opstarten al een is aangesloten, om vastlopers met sommige XInput-controllers te voorkomen; Aan houdt hem ingeschakeld voor hot-plugging; Uit laadt libusb nooit. Geldt bij de volgende start.",
    [UI_MENU_PAD_LAYOUT] = "Knoppenindeling",
    [UI_MENU_PAD_LAYOUT_DESC] = "Kies de fysieke indeling van de actieknoppen. Automatisch gebruikt de Switch-indeling als de rechterknop "
                                "het label A heeft, en wisselt anders A/B en X/Y om.\n\n"
                                "Switch-indeling zet A rechts en X boven. A/B en X/Y omwisselen zet A onder "
                                "en X links, met behoud van de gebruikelijke letteraanwijzingen.\n\n"
                                "Switch-indeling + omgewisselde letters houdt de Switch-knoppenposities en wisselt A/B en X/Y om "
                                "in letteraanwijzingen na een herstart. PlayStation-symbolen volgen de indeling bij het opstarten.",
    [UI_MENU_PAD_LAYOUT_AUTO] = "Automatisch", [UI_MENU_PAD_LAYOUT_NINTENDO] = "Switch-indeling",
    [UI_MENU_PAD_LAYOUT_XBOX] = "A/B en X/Y omwisselen", [UI_MENU_PAD_LAYOUT_XBOX_PROMPTS] = "Switch-indeling + omgewisselde letters",
    [UI_MENU_PAD_LAYOUT_IN_USE] = "in gebruik: %s",
    [UI_MENU_PAD_LAYOUT_PROMPTS_MISSING] = "aanwijzingsbestanden ontbreken: voer de installatie opnieuw uit",
    [UI_MENU_PAD_LAYOUT_PROMPTS_RESTART] = "Aanwijzingen veranderen na herstart",
    [UI_MENU_DKB_PAD_LAYOUT_RESTART_DETAIL] = "Herstart het spel om de knopaanwijzingen op het scherm aan te passen aan de gekozen indeling.",
    [UI_MENU_PAD_PROMPTS] = "Stijl knopaanwijzingen",
    [UI_MENU_DKB_PAD_LAYOUT_DESC] = "Switch-indeling zet A rechts en X boven. "
                                    "A/B en X/Y omwisselen zet A onder en X links. De besturing verandert "
                                    "direct. Aanwijzingen op het scherm worden na een herstart bijgewerkt.",
    [UI_MENU_PAD_PROMPTS_DESC] = "Kies de knopicoontjes op het scherm. Nintendo en Xbox gebruiken hun eigen letters. "
                                "PlayStation gebruikt symbolen. Automatisch herkent PlayStation-controllers bij het opstarten. "
                                "Alle aanwijzingsstijlen gelden na een herstart.",
    [UI_MENU_PAD_PROMPTS_NINTENDO] = "Nintendo", [UI_MENU_PAD_PROMPTS_XBOX] = "Xbox",
    [UI_MENU_PAD_PROMPTS_PLAYSTATION] = "PlayStation",
    [UI_MENU_PAD_PROMPTS_KEYBOARD] = "Toetsenbord",
    [UI_MENU_PAD_PROMPTS_KEYBOARD_SETUP] = "Toetsenbordaanwijzingen vereisen dat de installatie opnieuw wordt uitgevoerd (of tools/dkb_ps_prompts.py --keyboard)",
    [UI_MENU_STICK_DEADZONE] = "Dode zone van stick",
    [UI_MENU_STICK_DEADZONE_DESC] = "Stelt in hoe ver een stick moet bewegen voordat hij meetelt. Verhoog hem als het personage of de camera wegdrijft.",
    [UI_MENU_TRIGGER_THRESHOLD] = "Triggerdrempel",
    [UI_MENU_TRIGGER_THRESHOLD_DESC] = "Hoe ver ZL en ZR moeten worden ingedrukt om als ingedrukt te tellen. Lager reageert sneller.",
    [UI_MENU_PAD_BACKGROUND] = "Controllerinvoer op de achtergrond",
    [UI_MENU_PAD_BACKGROUND_DESC] = "Aan: de controller blijft werken terwijl een ander venster vooraan staat.\n\n"
                                   "Uit: het spel negeert de controller tot het venster weer vooraan staat, zoals bij het toetsenbord. "
                                   "Knoppen die worden ingedrukt gehouden als het venster terugkomt, tellen mee zodra ze worden losgelaten.",
    [UI_MENU_MOUSE_CAMERA] = "Directe muiscamera",
    [UI_MENU_MOUSE_CAMERA_DESC] = "Muisbeweging draait de volgcamera direct. Andere cameramodi zien muisbeweging als stickinvoer.",
    [UI_MENU_MOUSE_SENS] = "Muisgevoeligheid",
    [UI_MENU_MOUSE_SENS_DESC] = "Stelt in hoe ver de camera draait als je de muis beweegt.",

    [UI_BINDS_HELP_KEYS] = "Klik op een toewijzing of druk op Enter en druk dan op een toets of muisknop. Delete of Backspace wist de toewijzing. "
                           "Een toets die al in gebruik is, gaat naar de nieuwe actie.",
    [UI_BINDS_HELP_PAD] = "Druk op A bij een toewijzing en druk dan op een controllerknop. X wist de toewijzing. Knoppen die al in gebruik zijn "
                          "worden omgewisseld. De linkerstick beweegt en de rechterstick bestuurt de camera.",
    [UI_BINDS_COL_KEY1] = "Primair", [UI_BINDS_COL_KEY2] = "Secundair",
    [UI_BINDS_GROUP_BUTTONS] = "Knoppen", [UI_BINDS_GROUP_MOVE] = "Beweging", [UI_BINDS_GROUP_CAMERA] = "Camera",
    [UI_BINDS_PRESS_KEY] = "Druk op een toets of muisknop voor %s",
    [UI_BINDS_PRESS_PAD] = "Druk op een controllerknop voor %s",
    [UI_BINDS_CANCEL_HINT] = "Esc annuleert, of wacht %d s",
    [UI_BINDS_TAKEN] = "%s is afgenomen van %s", [UI_BINDS_SWAPPED] = "%s omgewisseld met %s",
    [UI_BINDS_SET] = "Toewijzingen voor", [UI_BINDS_SET_PLAY] = "Spelen", [UI_BINDS_SET_MAP] = "Kaart",
    [UI_BINDS_SET_DESC] = "Spelen is de normale set. Kaart is een tweede set die alleen geldt zolang het 3D-kaartscherm open is.",
    [UI_BINDS_HELP_MAP] = "Deze gelden alleen zolang de kaart open is. Een rij die op \"Zoals bij spelen\" blijft staan, houdt zijn toewijzing voor spelen; "
                          "Delete of Backspace zet een rij daarnaar terug. Een toets die aan een kaartrij wordt gegeven, wordt bij de andere rijen daar weggehaald.",
    [UI_BINDS_SAME] = "Zoals bij spelen",
    [UI_BINDS_RESET] = "Alle toewijzingen resetten",
    [UI_BINDS_RESET_DESC] = "Terug naar de standaardtoetsen en controllerknoppen. De knoppenindeling hierboven geldt weer: opnieuw toegewezen controllerknoppen blijven staan waar je ze hebt gezet tot deze reset.",
    [UI_BIND_A] = "A", [UI_BIND_B] = "B", [UI_BIND_X] = "X", [UI_BIND_Y] = "Y",
    [UI_BIND_LCLICK] = "Linkerstickklik", [UI_BIND_RCLICK] = "Rechterstickklik", [UI_BIND_L] = "L",
    [UI_BIND_R] = "R", [UI_BIND_ZL] = "ZL", [UI_BIND_ZR] = "ZR", [UI_BIND_PLUS] = "Plus", [UI_BIND_MINUS] = "Min",
    [UI_BIND_LEFT] = "D-pad links", [UI_BIND_UP] = "D-pad omhoog", [UI_BIND_RIGHT] = "D-pad rechts",
    [UI_BIND_DOWN] = "D-pad omlaag",
    [UI_BIND_LSTICK_LEFT] = "Naar links", [UI_BIND_LSTICK_UP] = "Vooruit", [UI_BIND_LSTICK_RIGHT] = "Naar rechts",
    [UI_BIND_LSTICK_DOWN] = "Achteruit",
    [UI_BIND_RSTICK_LEFT] = "Camera links", [UI_BIND_RSTICK_UP] = "Camera omhoog", [UI_BIND_RSTICK_RIGHT] = "Camera rechts",
    [UI_BIND_RSTICK_DOWN] = "Camera omlaag",
    [UI_BIND_DESC_A] = "Interactie, oppakken, praten.", [UI_BIND_DESC_B] = "Rennen, annuleren, teruggaan.",
    [UI_BIND_DESC_X] = "Springen.", [UI_BIND_DESC_Y] = "Aanvallen.", [UI_BIND_DESC_LCLICK] = "Bukken.",
    [UI_BIND_DESC_RCLICK] = "Eerstepersoonsweergave.", [UI_BIND_DESC_L] = "Vaardigheden.",
    [UI_BIND_DESC_R] = "Een wapen gooien.", [UI_BIND_DESC_ZL] = "Schild, richten.", [UI_BIND_DESC_ZR] = "Boog.",
    [UI_BIND_DESC_PLUS] = "Menu, inventaris.", [UI_BIND_DESC_MINUS] = "Kaart.",
    [UI_BIND_DESC_DPAD] = "Snelkeuze.",
    [UI_BIND_DESC_MOVE] = "Beweegt DK zoals de linkerstick. De linkerstick van de controller werkt altijd ook.",
    [UI_BIND_DESC_CAMERA] = "Draait de camera zoals de rechterstick. De muis en de rechterstick van de controller "
                            "werken altijd ook.",
    [UI_DKB_BIND_A] = "Springen. Bevestigt keuzes in menu's.",
    [UI_DKB_BIND_B] = "Naar beneden slaan. Gaat terug in menu's.",
    [UI_DKB_BIND_X] = "Naar boven slaan.",
    [UI_DKB_BIND_Y] = "Vooruit slaan of het brok zwaaien dat je vasthoudt.",
    [UI_DKB_BIND_LCLICK] = "Gebruik de actie voor het indrukken van de linkerstick die in de besturing van Bananza is ingesteld.",
    [UI_DKB_BIND_RCLICK] = "Gebruik de actie voor het indrukken van de rechterstick die in de besturing van Bananza is ingesteld.",
    [UI_DKB_BIND_L] = "Ingedrukt houden om te fluiten en de route naar je doel te tonen.",
    [UI_DKB_BIND_R] = "Gebruik Handklap om items in de buurt te verzamelen en verborgen objecten te onthullen.",
    [UI_DKB_BIND_ZL] = "Vooruit rollen, of Turf Surf terwijl je een brok vasthoudt.",
    [UI_DKB_BIND_ZR] = "Pak een brok terrein of gooi het brok dat je vasthoudt.",
    [UI_DKB_BIND_PLUS] = "Open het pauzemenu.",
    [UI_DKB_BIND_MINUS] = "Open de kaart.",
    [UI_DKB_BIND_LEFT] = "Ga naar de vorige ontgrendelde Bananza-vorm.",
    [UI_DKB_BIND_UP] = "Open het menu Vaardigheden.",
    [UI_DKB_BIND_RIGHT] = "Ga naar de volgende ontgrendelde Bananza-vorm.",
    [UI_DKB_BIND_DOWN] = "Open de Fotomodus als die beschikbaar is.",
    [UI_DKB_BIND_MOVE] = "Beweeg Donkey Kong in deze richting.",
    [UI_DKB_BIND_CAMERA] = "Draai de camera in deze richting.",
    [UI_KEY_SPACE] = "Spatie", [UI_KEY_TAB] = "Tab", [UI_KEY_LSHIFT] = "Linker Shift", [UI_KEY_LCTRL] = "Linker Ctrl",
    [UI_KEY_UP] = "Pijl omhoog", [UI_KEY_DOWN] = "Pijl omlaag", [UI_KEY_LEFT] = "Pijl links",
    [UI_KEY_RIGHT] = "Pijl rechts",
    [UI_KEY_MOUSE_L] = "Linkermuisknop", [UI_KEY_MOUSE_R] = "Rechtermuisknop", [UI_KEY_MOUSE_M] = "Middelste muisknop",
    [UI_KEY_MOUSE_X1] = "Muis 4", [UI_KEY_MOUSE_X2] = "Muis 5",
    [UI_KEY_ENTER] = "Enter", [UI_KEY_BACKSPACE] = "Backspace", [UI_KEY_RSHIFT] = "Rechter Shift",
    [UI_KEY_RCTRL] = "Rechter Ctrl", [UI_KEY_LALT] = "Alt", [UI_KEY_CAPSLOCK] = "Caps Lock", [UI_KEY_INSERT] = "Insert",
    [UI_KEY_DELETE] = "Delete", [UI_KEY_HOME] = "Home", [UI_KEY_END] = "End", [UI_KEY_PAGEUP] = "Page Up",
    [UI_KEY_PAGEDOWN] = "Page Down", [UI_KEY_NUM_FMT] = "Num %s",
    [UI_KEY_WHEEL_UP] = "Scrollwiel omhoog", [UI_KEY_WHEEL_DOWN] = "Scrollwiel omlaag",
    [UI_PAD_SOUTH] = "Onderste knop", [UI_PAD_EAST] = "Rechterknop", [UI_PAD_WEST] = "Linkerknop",
    [UI_PAD_NORTH] = "Bovenste knop", [UI_PAD_LSTICK] = "Linkerstick", [UI_PAD_RSTICK] = "Rechterstick",
    [UI_PAD_L] = "Linkerbumper", [UI_PAD_R] = "Rechterbumper", [UI_PAD_START] = "Start", [UI_PAD_BACK] = "Terug",
    [UI_PAD_DPAD_LEFT] = "D-pad links", [UI_PAD_DPAD_UP] = "D-pad omhoog", [UI_PAD_DPAD_RIGHT] = "D-pad rechts",
    [UI_PAD_DPAD_DOWN] = "D-pad omlaag", [UI_PAD_ZL] = "Linkertrigger", [UI_PAD_ZR] = "Rechtertrigger",
    [UI_PAD_LPADDLE1] = "Linker achterknop", [UI_PAD_RPADDLE1] = "Rechter achterknop",
    [UI_PAD_LPADDLE2] = "Linker achterknop 2", [UI_PAD_RPADDLE2] = "Rechter achterknop 2", [UI_PAD_TOUCHPAD] = "Touchpad",
    [UI_PAD_CROSS] = "Kruis", [UI_PAD_CIRCLE] = "Cirkel", [UI_PAD_SQUARE] = "Vierkant", [UI_PAD_TRIANGLE] = "Driehoek",

    [UI_MENU_MENU_LANG] = "Taal van instellingen", [UI_MENU_MENU_LANG_DESC] = "Stelt de taal van het instellingenmenu en de prestatie-overlay in. Systeemstandaard volgt "
                             "je systeemtaal als het menu die heeft, en anders Engels.",
    [UI_MENU_MENU_LANG_AUTO] = "Systeemstandaard",
    [UI_MENU_THEME] = "Menuthema", [UI_MENU_THEME_DK] = "Donkey Kong", [UI_MENU_THEME_CLASSIC] = "Klassiek",
    [UI_MENU_THEME_DESC] = "Kies het Donkey Kong-thema of het klassieke groen-gouden thema.",
    [UI_MENU_HINT] = "Hint bij opstarten", [UI_MENU_HINT_TEXT] = "F1 of Min + Plus: instellingen en Spel afsluiten",
    [UI_MENU_STALE_BUILD] = "Dit spel is gebouwd met %s; de installatie is %s. Voer de installatie opnieuw uit om het spel bij te werken.",
    [UI_MENU_HINT_DESC] = "Toont een paar seconden hoe je het instellingenmenu opent als het spel start.",

    [UI_MENU_ADV_WARNING] = "Deze instellingen zijn bedoeld voor testen en probleemoplossing. Wijzig ze alleen als je weet waarom.",
    [UI_MENU_GROUP_SCHED] = "Planning", [UI_MENU_GROUP_SHADERS] = "Shaders en pipelines",
    [UI_MENU_GROUP_TEXMEM] = "Texturen en geheugen", [UI_MENU_GROUP_FIXES] = "Renderfixes",
    [UI_MENU_GROUP_VULKAN] = "Vulkan", [UI_MENU_GROUP_DIAG] = "Diagnostiek",
    [UI_MENU_ASYNC_PREEMPT] = "Preemptie van virtuele kernen",
    [UI_MENU_ASYNC_PREEMPT_DESC] = "Laat een spelthread een andere onderbreken op dezelfde virtuele kern.",
    [UI_MENU_PREEMPT_OFF] = "Uit", [UI_MENU_PREEMPT_ON] = "Aan", [UI_MENU_PREEMPT_INHERIT] = "Alleen overerving",
    [UI_MENU_REPLAY_ASYNC] = "GPU-framevoorbereiding op eigen thread",
    [UI_MENU_REPLAY_ASYNC_DESC] = "Bereidt frames voor de GPU voor op een aparte thread in plaats van de spelthread. Voegt tot één frame latentie toe.",
    [UI_MENU_REPLAY_THREADS] = "Threads voor grote renderpasses",
    [UI_MENU_REPLAY_THREADS_DESC] = "Legt de tekenopdrachten van grote renderpasses vast op zoveel threads tegelijk. Automatisch gebruikt 6 threads bij 12 of meer logische processors en 4 bij 6 tot 11 (bij AMD alleen losse kaarten, op de propriëtaire driver of RADV, waar het is gemeten); Uit legt ze vast op één thread. Sneller in drukke gebieden op CPU's met veel kernen.",
    [UI_MENU_TIMER_1MS] = "Windows-timer van 1 ms",
    [UI_MENU_TIMER_1MS_DESC] = "Verhoogt de resolutie van de systeemtimer naar 1 ms voor een stabielere frametiming.",
    [UI_MENU_PIPE_WAIT] = "Afhandeling van wachtende tekenopdrachten",
    [UI_MENU_PIPE_WAIT_DESC] = "Standaard houdt de huidige planning aan met een gereserveerde worker voor wachtende tekenopdrachten; Oud (draw) gebruikt de vorige planning.",
    [UI_MENU_PIPE_WAIT_DEFAULT] = "Standaard", [UI_MENU_PIPE_WAIT_DRAW] = "Oud (draw)",
    [UI_MENU_PIPE_SKIP] = "Overgeslagen tekenopdrachten tijdens het bouwen van een pipeline",
    [UI_MENU_PIPE_SKIP_DESC] = "Welke tekenopdrachten worden weggelaten in plaats van te wachten op hun pipeline.",
    [UI_MENU_PIPE_SKIP_STRICT] = "Strikt", [UI_MENU_PIPE_SKIP_ANY] = "Alle",
    [UI_MENU_PIPE_SKIP_FULLSCREEN] = "Passes over het hele scherm",
    [UI_MENU_LIB_PREBUILD] = "Vooraf bouwen van stagebibliotheken",
    [UI_MENU_LIB_PREBUILD_DESC] = "Bouwt shaderstagebibliotheken vooraf op de achtergrond.",
    [UI_MENU_LIB_PREBUILD_THREADS] = "Threads voor vooraf bouwen van stagebibliotheken",
    [UI_MENU_LIB_PREBUILD_THREADS_DESC] = "Threads die voor het vooraf bouwen worden gebruikt; Automatisch kiest een aantal op basis van je CPU.",
    [UI_MENU_PIPE_PREBUILD] = "Vooraf bouwen van pipelines",
    [UI_MENU_PIPE_PREBUILD_DESC] = "Bouwt bekende pipelines vooraf.",
    [UI_MENU_PREWARM_XLATE] = "Voorverwarmen van de vertaler",
    [UI_MENU_PREWARM_XLATE_DESC] = "Threads die bekende shaders bij het starten vertalen; Automatisch neemt de helft van de CPU-threads, hooguit 16.",
    [UI_MENU_GPL] = "Graphics pipeline library",
    [UI_MENU_GPL_DESC] = "Gebruikt de Vulkan-extensie voor pipelinebibliotheken; zet uit als je driver er problemen mee geeft.",
    [UI_MENU_ASTC] = "ASTC-textuurdecodering", [UI_MENU_ASTC_DESC] = "Waar gecomprimeerde ASTC-texturen worden gedecodeerd.",
    [UI_MENU_ASTC_AUTO] = "Automatisch", [UI_MENU_ASTC_GPU] = "GPU-shader", [UI_MENU_ASTC_NATIVE] = "Native",
    [UI_MENU_ASTC_CPU] = "CPU",
    [UI_MENU_MEMORY] = "GPU-geheugenmodus", [UI_MENU_MEMORY_DESC] = "Hoe het spelgeheugen met de GPU wordt gedeeld.",
    [UI_MENU_MEMORY_AUTO] = "Automatisch", [UI_MENU_MEMORY_IMPORT] = "Importeren", [UI_MENU_MEMORY_MIRROR] = "Spiegelen",
    [UI_MENU_MEMORY_VERIFY] = "Verifiëren",
    [UI_MENU_TEX_ALIAS] = "Textuur-aliasing", [UI_MENU_TEX_ALIAS_DESC] = "Een nieuwe textuur die over het geheugen van een levende textuur wordt gemaakt, begint met die inhoud in plaats van leeg.",
    [UI_MENU_TEX_VRAM_PRESSURE] = "Limiet voor textuurgeheugen", [UI_MENU_TEX_VRAM_PRESSURE_DESC] = "Percentage videogeheugen waarboven door het spel vrijgegeven texturen worden verwijderd (ze komen terug van de opslag als ze weer nodig zijn). 0 houdt ze.",
    [UI_MENU_ASTC_BC] = "ASTC comprimeren naar BC3", [UI_MENU_ASTC_BC_DESC] = "Met de GPU-decoder: codeert gedecodeerde ASTC-texturen opnieuw naar BC3, een kwart van het videogeheugen. Voor GPU's met 4 GB of minder; texturen zien er iets blokkeriger uit.",
    [UI_MENU_LOD_GUARD] = "LOD-bewaking", [UI_MENU_LOD_GUARD_DESC] = "Voorkomt dat objecten een frame lang op de verkeerde plek flitsen of dat een vlak veld in de verte verschijnt, door te wachten tot het spel de level-of-detail-gegevens heeft herschreven voordat de GPU ze leest.",
    [UI_MENU_FIX_C0] = "Fix voor constant buffer",
    [UI_MENU_FIX_C0_DESC] = "Vult de door de driver gereserveerde constantenbank c0 (opslaggroottes, dispatchgrootte, puntgrootte, basisinstantie) in plaats van nullen te lezen.",
    [UI_MENU_FIX_ZERO] = "Nieuw GPU-geheugen nullen",
    [UI_MENU_FIX_ZERO_DESC] = "Nieuwe GPU-geheugenpools beginnen met nullen gevuld, zoals Switch-geheugen.",
    [UI_MENU_LIST_RESTART] = "Primitive restart bij lijsten",
    [UI_MENU_LIST_RESTART_DESC] = "Past de primitive restart van het spel toe op tekenopdrachten met driehoekslijsten, zoals de Switch doet. Zonder dit worden de restart-indices als vertices getekend: lange uitgerekte driehoeken, bijvoorbeeld op de kaart. Vereist een GPU met primitiveTopologyListRestart.",
    [UI_MENU_BIND_SKIP] = "Herhaalde bindingen overslaan",
    [UI_MENU_BIND_SKIP_DESC] = "Optimalisatie: slaat bindingen over die niet zijn veranderd.",
    [UI_MENU_SHADER_MEMO] = "Shadergeheugen", [UI_MENU_SHADER_MEMO_DESC] = "Optimalisatie: onthoudt shader-opzoekingen.",
    [UI_MENU_PIPE_MEMO] = "Pipelinegeheugen", [UI_MENU_PIPE_MEMO_DESC] = "Optimalisatie: hergebruikt de pipeline van de vorige tekenopdracht als zijn status zich herhaalt.",
    [UI_MENU_TEX_MEMO] = "Geheugen voor textuurbindingen", [UI_MENU_TEX_MEMO_DESC] = "Optimalisatie: onthoudt textuurdescriptors tussen tekenopdrachten.",
    [UI_MENU_DESC_TEMPLATE] = "Descriptorsjablonen",
    [UI_MENU_DESC_TEMPLATE_DESC] = "Optimalisatie: werkt descriptors in bulk bij.",
    [UI_MENU_PUSH_SKIP] = "Herhaalde push constants overslaan",
    [UI_MENU_PUSH_SKIP_DESC] = "Optimalisatie: slaat push constants over die niet zijn veranderd.",
    [UI_MENU_SPLIT_DRAWS] = "Vroege GPU-indiening",
    [UI_MENU_SPLIT_DRAWS_DESC] = "Dient GPU-werk in delen in om de N tekenopdrachten tussen passes, zodat de GPU eerder begint; 0 schakelt het uit.",
    [UI_MENU_VK_VALIDATION] = "Validatielaag",
    [UI_MENU_VK_VALIDATION_DESC] = "Controleert elke Vulkan-aanroep en vertraagt het spel sterk.",
    [UI_MENU_VK_VALIDATION_MISSING] = "De validatielaag is niet geïnstalleerd.",
    [UI_MENU_VK_DYN_VERTEX] = "Dynamische vertexstatus",
    [UI_MENU_VK_DYN_VERTEX_DESC] = "Forceert dynamische vertexinvoer aan of uit; de standaardwaarde hangt af van de GPU.",
    [UI_MENU_VK_DYN_A2C] = "Dynamische alpha-to-coverage",
    [UI_MENU_VK_DYN_A2C_DESC] = "Forceert dynamische alpha-to-coverage aan of uit. Standaard: uit op de driver van AMD voor RDNA 2 en "
                                "ouder, die er personages zwart mee tekent, elders aan.",
    [UI_MENU_VK_SUBGROUP_PIN] = "Subgroepgrootte vastzetten", [UI_MENU_VK_SUBGROUP_PIN_DESC] = "Zet de subgroepgrootte van shaders vast.",
    [UI_MENU_TRACE] = "Prestatielog", [UI_MENU_TRACE_DESC] = "Schrijft frametimings naar een bestand.",
    [UI_MENU_FLIGHT] = "Flight recorder",
    [UI_MENU_FLIGHT_DESC] = "Houdt een korte geschiedenis bij en slaat die op als een frame vastloopt.",
    [UI_MENU_FLIGHT_SPIKE_MS] = "Drempel voor vastlopers (ms)",
    [UI_MENU_FLIGHT_SPIKE_MS_DESC] = "Frametijd die als vastloper telt.",
    [UI_MENU_INPUT_RECORD] = "Invoer opnemen",
    [UI_MENU_INPUT_RECORD_DESC] = "Schrijft je invoer naar een bestand voor bugmeldingen.",
    [UI_MENU_OPEN_LOG] = "Logmap openen", [UI_MENU_OPEN_LOG_DESC] = "Toont de map met de logbestanden.",
    [UI_MENU_COPY_INFO] = "Systeeminfo kopiëren",
    [UI_MENU_COPY_INFO_DESC] = "Kopieert GPU, driver, CPU, RAM en gewijzigde instellingen naar het klembord.",
    [UI_MENU_SAVE_REPORT] = "Bugrapport opslaan",
    [UI_MENU_SAVE_REPORT_DESC] = "Schrijft een zip met de systeeminfo, logs en instellingen naar de map reports naast dkb.exe en toont die. Voeg hem toe aan een GitHub-issue.",
    [UI_MENU_SAVE_REPORT_DONE] = "Opgeslagen",
    [UI_MENU_COPY_INFO_DONE] = "Gekopieerd", [UI_MENU_ACTION_FAILED] = "is niet gelukt",
    [UI_MENU_RESET] = "Alle instellingen terugzetten naar standaard", [UI_MENU_RESET_DESC] = "Geldt voor elk tabblad.",
    [UI_MENU_RESET_CONFIRM] = "Elke instelling terugzetten naar de standaardwaarde?", [UI_MENU_RESET_YES] = "Terugzetten",
    [UI_MENU_RESET_NO] = "Annuleren",
    [UI_MENU_TAB_MODS] = "Mods",
    [UI_MENU_MODS_NOTE] = "Wijzigingen gelden bij de volgende start. Klik op een mod of druk op A om hem aan of uit te zetten; links en rechts verplaatsen hem in de volgorde, en de eerste mod wint waar twee een bestand delen.",
    [UI_MENU_MODS_EMPTY] = "Nog geen mods. Zet elke mod in een eigen map in de map mods naast dkb.exe (Modsmap openen hieronder) en herstart het spel. Zie docs/mods.md.",
    [UI_MENU_MODS_OFF] = "Mods zijn uit (DKB_ROMFS_MODS=0).",
    [UI_MENU_MODS_OPEN] = "Modsmap openen",
    [UI_MENU_MODS_OPEN_DESC] = "Toont de map mods naast dkb.exe en maakt hem aan als hij ontbreekt.",
    [UI_MENU_MODS_LOOSE] = "Losse bestanden",
    [UI_MENU_MODS_BY] = "door %s", [UI_MENU_MODS_FILES] = "%u bestanden",
    [UI_MENU_MODS_OVERRIDDEN] = "%u overschreven door hogere mods",
    [UI_MENU_MODS_PATCHES] = "codepatches vereisen de installatie",
    [UI_MENU_MODS_DETAIL] = "%u vervangen, %u toevoegen. Map: %s (indeling %s).",
    [UI_MENU_TAB_DEBUG] = "Debug",
    [UI_MENU_DBG_NOTE] = "Voor testen en bugmeldingen: getoond omdat debug_menu aan staat in dkb.ini (of DKB_DEBUG_MENU=1). Een schakelaar hier wijzigen kan het spel trager of instabiel maken.",
    [UI_MENU_DBG_GROUP_LIVE] = "Live cijfers",
    [UI_MENU_DBG_GROUP_SWITCHES] = "Debugschakelaars",
    [UI_MENU_DBG_GROUP_ACTIONS] = "Rapport",
    [UI_MENU_DBG_FPS] = "Framerate",
    [UI_MENU_DBG_FRAME] = "Frametijd",
    [UI_MENU_DBG_REPLAY] = "Replaytijd",
    [UI_MENU_DBG_DRAWS] = "Tekenopdrachten per frame",
    [UI_MENU_DBG_PIPES_BUILT] = "Pipelines gebouwd",
    [UI_MENU_DBG_PIPES_QUEUED] = "Pipelines in de wachtrij",
    [UI_MENU_DBG_PIPES_DESC] = "Graphics pipelines gebouwd sinds het tabblad voor het eerst werd geopend in deze sessie (de tellers lopen terwijl dit tabblad of de volledige overlay wordt getoond).",
    [UI_MENU_DBG_COUNTER_DESC] = "Alleen-lezen; wordt vernieuwd zolang dit tabblad open is.",
    [UI_MENU_DBG_STALLS] = "Vastlopers",
    [UI_MENU_DBG_STALLS_DESC] = "Aantal keren dat de stall-watchdog geen gepresenteerd frame vond binnen de Stall-dumptijd; elke keer staat er een dump in het log.",
    [UI_MENU_DBG_PROFILE] = "Apparaatprofiel",
    [UI_MENU_DBG_MODS] = "Actieve mods",
    [UI_MENU_DBG_BUILD] = "Spelversie",
    [UI_MENU_DBG_FIX_VS_FAULT] = "Light-quad overslaan",
    [UI_MENU_DBG_FIX_VS_FAULT_ALL] = "Alle GPU's",
    [UI_MENU_DBG_FIX_VS_FAULT_DESC] = "Het overslaan van de vertexstage die NVIDIA-GPU's laat falen bij de afdaling in Snow World (docs/dkb-testing.md). Alle GPU's voert het overal uit, om een apparaatverlies bij AMD te vergelijken.",
    [UI_MENU_DBG_STALL_DUMP] = "Stall-dumptijd",
    [UI_MENU_DBG_STALL_DUMP_DESC] = "Seconden zonder gepresenteerd frame voordat het log de scheduler-dump krijgt. 0 schakelt het uit.",

    [UI_MENU_OV_FPS] = "%.0f FPS", [UI_MENU_OV_FPS_FG] = "%.0f (%.0f) FG", [UI_MENU_OV_FRAME_MS] = "%.1f ms", [UI_MENU_OV_GAME_PCT] = "spel %.0f%%",
    [UI_MENU_OV_MAX_MS] = "max %.1f ms",
    [UI_MENU_OV_GPU] = "GPU", [UI_MENU_OV_CPU] = "CPU", [UI_MENU_OV_RAM] = "RAM", [UI_MENU_OV_VRAM] = "VRAM",
    [UI_MENU_OV_TEMP] = "Temperatuur", [UI_MENU_OV_POWER] = "Vermogen", [UI_MENU_OV_CLOCK] = "Kloksnelheid",
    [UI_MENU_OV_NONE] = "-",
    [UI_MENU_OV_REPLAY] = "GPU-framevoorbereiding", [UI_MENU_OV_GPU_TIME] = "GPU bezig per frame",
    [UI_MENU_OV_PIPE_WAIT] = "Pipeline-wachttijden",
    [UI_MENU_OV_SHADER_WAIT] = "Shader-wachttijden", [UI_MENU_OV_TEX_UPLOADS] = "Textuuruploads",
    [UI_MENU_OV_PART_GAME] = "Spel", [UI_MENU_OV_PART_TEX] = "Textuurwachttijden", [UI_MENU_OV_PART_FENCE] = "GPU-wachttijden",
    [UI_MENU_OV_PART_PRESENT] = "Presentatiewachttijden", [UI_MENU_OV_PART_PACE] = "Framelimiet",
    [UI_MENU_OV_FMT_PCT] = "%.0f%%", [UI_MENU_OV_FMT_TEMP] = "%.0f °C", [UI_MENU_OV_FMT_POWER] = "%.0f W",
    [UI_MENU_OV_FMT_MHZ] = "%.0f MHz", [UI_MENU_OV_FMT_GB] = "%.1f GB", [UI_MENU_OV_FMT_GB_OF] = "/ %.1f GB",
    [UI_MENU_OV_GAME_GB] = "spel %.1f GB", [UI_MENU_OV_FMT_MS] = "%.2f ms", [UI_MENU_OV_PER_FRAME] = "%.1f per frame",
    [UI_MENU_OV_WINDOW] = "Venster", [UI_MENU_OV_OUTPUT] = "Spelbeeld", [UI_MENU_OV_SCENE] = "3D-scène",
    [UI_MENU_OV_SCALING] = "Schaling", [UI_MENU_OV_LIMIT] = "Framelimiet", [UI_MENU_OV_PRESENT] = "Presentatie",
    [UI_MENU_OV_GAME_TIMING] = "Speltiming",
    [UI_MENU_OV_FMT_SIZE] = "%ux%u", [UI_MENU_OV_FMT_SCENE] = "%ux%u, %.0f%%",
    [UI_MENU_OV_FMT_UPSCALE] = "%ux%u -> %ux%u",
    [UI_MENU_OV_NO_UPSCALER] = "geen upscaler",
    [UI_MENU_OV_FMT_SHARP] = "%s, scherpte %d%%", [UI_MENU_OV_SCALE_NONE] = "geen (1:1)",
    [UI_MENU_OV_SCALE_BILINEAR] = "bilineair",
};

SWKBD_ONLY(text_pt, "Inserir texto", "Introduz um nome", "Cavalo", "OK", "Cancelar", "Comando: A = OK, B = Cancelar");
// Traditional Chinese menu text.
static const char *const text_zh_hant[UI_TEXT_COUNT] = {
    [UI_MENU_SPLASH_STARTING] = "啟動中", [UI_MENU_SPLASH_SHADERS] = "準備著色器",
    [UI_MENU_SPLASH_PIPELINES] = "建立管線", [UI_MENU_SPLASH_GAME] = "啟動遊戲",
    [UI_MENU_SPLASH_COUNT_SHADERS] = "著色器 %s / %s", [UI_MENU_SPLASH_COUNT_PIPELINES] = "管線 %s / %s",
    [UI_MENU_SPLASH_LEFT_SECONDS] = "此步驟約剩 %d 秒",
    [UI_MENU_SPLASH_LEFT_MINUTES] = "此步驟約剩 %d 分鐘",
    [UI_MENU_SPLASH_VERSION] = "v%s  \xc2\xb7  遊戲 %s",
    [UI_MENU_SPLASH_TIP_FULLSCREEN] = "按 F11 可在視窗與全螢幕之間切換。",
    [UI_MENU_SPLASH_TIP_SETTINGS] = "遊戲中按 F1 或 Esc 可開啟設定，按手把的 Home 鍵也可以。",
    [UI_MENU_SPLASH_TIP_OVERLAY] = "遊戲中按 F10 可顯示效能資訊。",
    [UI_MENU_SPLASH_TIP_GRAPHICS] = "放大方式與 HDR 位於設定的「畫面品質」分頁。",
    [UI_MENU_SPLASH_TIP_FRAME_RATE] = "幀率上限與影格生成位於設定的「顯示」分頁。",
    [UI_MENU_SPLASH_TIP_REMAP] = "按鈕與按鍵可在設定的「操作」分頁中重新指定。",
    [UI_MENU_SPLASH_TIP_KEPT] = "現在準備好的內容會保留，之後啟動會更快。",
    [UI_MENU_SPLASH_TIP_TABS] = "在設定中，按 Q 和 E 可切換分頁。",
    [UI_MENU_PAD_DEVICE] = "手把裝置", [UI_MENU_PAD_DEVICE_AUTO_FMT] = "自動：%s",
    [UI_MENU_PAD_DEVICE_DESC] = "選擇要使用的手把。變更會立即生效。\n\n"
        "關閉雙人合作時，新連接的手把可接手玩家 1。若使用中的手把中斷連線，會由其他可用的手把接手。\n\n"
        "手動選擇會立即生效。單人與雙人合作會分別儲存玩家 1 的指定。"
        "自動會從可用的手把開始。\n\n"
        "鍵盤與滑鼠仍可使用。",
    [UI_MENU_COOP] = "雙人合作",
    [UI_MENU_COOP_DESC] = "開啟：第二支連接的手把可作為玩家 2 遊玩。\n\n"
        "關閉：新連接的手把可接手玩家 1。請重新連接已連接的手把，或在「手把裝置」中選擇它。",
    [UI_MENU_PAD2_DEVICE] = "玩家 2 手把",
    [UI_MENU_PAD2_DEVICE_DESC] = "自動會使用可用的手把。手動指定會在另一支手把可作為玩家 1 時，將該手把保留給玩家 2。"
        "若兩者指定了同一支手把，則以玩家 1 優先。",
    [UI_MENU_PAD2_NEEDS_COOP] = "需要開啟雙人合作",
    [UI_MENU_PAD_SHORTCUTS] = "手把快速鍵",
    [UI_MENU_PAD_SHORTCUTS_DESC] = "開啟：按 Plus + Minus 或 Guide/Home 開啟設定，按 L3 + R3 切換效能資訊。\n\n"
        "關閉：手把沒有快速鍵，所有按鈕都交給遊戲（適用於 Steam Deck，其內建快速鍵會用到這些按鈕）。"
        "鍵盤 F1 仍可開啟設定。",
    [UI_MENU_PAD_FULLSCREEN_HOLD] = "長按切換全螢幕",
    [UI_MENU_PAD_FULLSCREEN_HOLD_DESC] = "關閉：按 Plus + Minus 開啟或關閉設定。\n\n"
        "開啟：改為按住 Plus + Minus 0.5 秒來切換全螢幕。\n\n"
        "無論哪種模式，Guide/Home 與鍵盤 F1 都仍可使用。",
    [UI_MENU_SHORTCUT_SETTINGS_COMBO_DESC] = "同時按下畫面所示的 Plus 與 Minus 按鍵，即可開啟或關閉設定。\n\n"
        "此快速鍵會依目前的按鈕設定而變。\n\n鍵盤對應：F1。",
    [UI_MENU_SHORTCUTS] = "快速鍵",
    [UI_MENU_SHORTCUT_READONLY] = "唯讀快速鍵",
    [UI_MENU_SHORTCUT_SETTINGS] = "開啟設定選單",
    [UI_MENU_SHORTCUT_SETTINGS_DESC] = "按 Guide 或 Home 鍵可開啟或關閉設定。\n\n鍵盤對應：F1。\n\n"
        "用戶端或作業系統必須將此按鈕傳給遊戲。",
    [UI_MENU_SHORTCUT_FULLSCREEN] = "切換全螢幕",
    [UI_MENU_SHORTCUT_FULLSCREEN_DESC] = "同時按住畫面所示的兩個按鈕 0.5 秒，即可切換全螢幕。\n\n"
        "再次使用前請先放開兩個按鈕。\n\n鍵盤對應：F11。",
    [UI_MENU_SHORTCUT_PERFORMANCE] = "切換效能資訊",
    [UI_MENU_SHORTCUT_PERFORMANCE_DESC] = "同時按下兩個搖桿按壓按鍵，可依序切換效能資訊：關閉、FPS、完整、細項。\n\n"
        "此快速鍵會依目前的搖桿按壓設定而變。\n\n鍵盤對應：F10。",
    [UI_MENU_PAD_CONNECTED] = "已連接",
    [UI_MENU_PAD_WAITING] = "請連接手把以繼續",
    [UI_MENU_PAD_NONE] = "未連接手把",
    [UI_MENU_PAD_SAVED] = "已儲存的手把",
    SWKBD("文字輸入", "請輸入名字", "馬兒", "確定", "取消", "手把：A 確定，B 取消"),

    [UI_MENU_TITLE] = "設定",
    [UI_MENU_TAB_DISPLAY] = "顯示", [UI_MENU_TAB_GRAPHICS] = "畫面品質",
    [UI_MENU_TAB_GAME] = "遊戲", [UI_MENU_TAB_SOUND] = "音效",
    [UI_MENU_TAB_CONTROLS] = "操作", [UI_MENU_TAB_MENU] = "選單", [UI_MENU_TAB_ADVANCED] = "進階",
    [UI_MENU_TAB_AMIIBO] = "amiibo",
    [UI_MENU_CONTINUE] = "繼續", [UI_MENU_QUIT] = "結束遊戲",
    [UI_MENU_ON] = "開啟", [UI_MENU_OFF] = "關閉", [UI_MENU_AUTO] = "自動", [UI_MENU_IS_DEFAULT] = "預設",
    [UI_MENU_AFTER_RESTART] = "需要重新啟動", [UI_MENU_SET_BY_ENV] = "已被環境變數鎖定",
    [UI_MENU_SAVE_FAILED] = "無法儲存設定",
    [UI_MENU_VERSION] = "DKB Recomp %s，遊戲 %s",
    [UI_MENU_SUPPORT] = "支持本專案：ko-fi.com/lucasblippng",

    [UI_MENU_FULLSCREEN] = "全螢幕", [UI_MENU_FULLSCREEN_DESC] = "讓遊戲佔滿整個螢幕；按 F11 可切換。",
    [UI_MENU_WINDOW_MODE] = "視窗模式",
    [UI_MENU_WINDOW_MODE_DESC] = "按 F11 可在「視窗」與你上次使用的全螢幕模式之間切換。",
    [UI_MENU_WINDOW_MODE_WINDOWED] = "視窗", [UI_MENU_WINDOW_MODE_BORDERLESS] = "無邊框",
    [UI_MENU_WINDOW_MODE_FULLSCREEN] = "全螢幕",
    [UI_MENU_WINDOW_SIZE] = "視窗大小", [UI_MENU_WINDOW_SIZE_DESC] = "設定視窗模式下桌面視窗的大小。",
    [UI_MENU_WINDOW_SIZE_CUSTOM] = "自訂",
    [UI_MENU_WINDOWED_ONLY] = "僅限視窗模式",
    [UI_MENU_PRESENT] = "畫面同步", [UI_MENU_PRESENT_DESC] = "VSync 會等待螢幕更新。\n"
                             "Mailbox 在支援時，會於每次螢幕更新時顯示最新完成的影格。\n"
                             "Immediate 會在影格完成後立即送出，可能造成畫面撕裂。",
    [UI_MENU_PRESENT_MAILBOX] = "Mailbox", [UI_MENU_PRESENT_VSYNC] = "VSync", [UI_MENU_PRESENT_IMMEDIATE] = "Immediate",
    [UI_MENU_PRESENT_IN_USE] = "使用中：%s",
    [UI_MENU_FRAME_GEN] = "影格生成（實驗性）",
    [UI_MENU_FRAME_GEN_DESC] = "在遊戲的每兩個影格之間插入生成的影格，讓動作更流暢，但會增加一些操作延遲。"
                               "快速移動與鏡頭切換時可能出現瑕疵。\n\n"
                               "關閉：只顯示遊戲本身的影格，不增加延遲。自動：每次螢幕更新都顯示一個影格，"
                               "並比遊戲影格晚一格顯示。2x 到 8x：每個遊戲影格對應的影格數，且不超過螢幕能顯示的數量。\n\n"
                               "需要將畫面同步設為 Mailbox 或 Immediate。"
                               "發生卡頓時，或遊戲的下一個影格已在等待時，不會顯示生成的影格。",
    [UI_MENU_FRAME_GEN_2X] = "2x", [UI_MENU_FRAME_GEN_3X] = "3x", [UI_MENU_FRAME_GEN_4X] = "4x", [UI_MENU_FRAME_GEN_5X] = "5x",
    [UI_MENU_FRAME_GEN_6X] = "6x", [UI_MENU_FRAME_GEN_7X] = "7x", [UI_MENU_FRAME_GEN_8X] = "8x",
    [UI_MENU_FRAME_GEN_VSYNC] = "VSync 下無作用",
    [UI_MENU_FRAME_GEN_BY] = "影格生成方式",
    [UI_MENU_FRAME_GEN_BY_DESC] = "內建只憑畫面本身生成影格。AMD FSR 3.1 還會使用場景的深度與動態資訊，"
                                  "以及光流，需要更多 GPU 時間。NVIDIA DLSS 以相同的輸入搭配 DLSS Frame Generation，"
                                  "需要 RTX 40 系列或更新的顯示卡（由 NGX 決定；僅限 Windows）。"
                                  "兩者都只生成 2x 影格。\n\n"
                                  "兩者都需要時間性放大方式（DLSS、FSR 3.1 或 FSR 4），且 3D 畫面的繪製解析度要低於輸出大小；"
                                  "無法生成的影格會改用內建方式。\n\n"
                                  "AMD FSR 4 (ML) 使用 AMD 的機器學習影格生成，需要以你自己取得的 AMD 函式庫製作的資料包"
                                  "（docs/dkb-framegen.md）。它需要相同的放大方式，"
                                  "且第一次選擇後要重新啟動。",
    [UI_MENU_FRAME_GEN_BUILTIN] = "內建", [UI_MENU_FRAME_GEN_FSR3] = "AMD FSR 3.1", [UI_MENU_FRAME_GEN_FSR4] = "AMD FSR 4 (ML)",
    [UI_MENU_FRAME_GEN_DLSS] = "NVIDIA DLSS",
    [UI_MENU_FRAME_GEN_BY_NEEDS] = "需要 DLSS、FSR 3.1 或 FSR 4，且 3D 繪製解析度低於輸出大小",
    [UI_MENU_MIRROR_BUDGET] = "鏡像記憶體上限",
    [UI_MENU_MIRROR_BUDGET_DESC] = "限制遊戲記憶體副本（GPU 記憶體模式：Mirror）合計佔用的顯示記憶體，"
                                   "讓小容量的顯示卡仍有空間放材質。"
                                   "自動會允許顯示卡容量的四分之一，最多 3 GiB；容量在 4.5 GiB 以下的顯示卡則為八分之一。"
                                   "被拒絕建立副本的記憶體，會改由 GPU 從系統記憶體讀取。"
                                   "若使用 8 GB 以下的顯示卡，玩一陣子後遊戲變慢，可以試試這個選項。",
    [UI_MENU_MIRROR_BUDGET_NONE] = "無上限", [UI_MENU_FMT_MIB] = "%s MiB",
    [UI_MENU_LOD_BIAS] = "放大時的材質細節（實驗性）",
    [UI_MENU_LOD_BIAS_AMD] = "AMD 規則",
    [UI_MENU_LOD_BIAS_DESC] = "使用 FSR 3.1、FSR 4 或 DLSS，且 3D 場景解析度不是「完整」時，材質是依較小的畫面挑選，放大後仍會偏模糊。\n\n"
                              "關閉：使用遊戲本身的材質細節。自動：依放大後的大小挑選材質，表面與其上的文字會更銳利；"
                              "細緻的圖樣可能更容易閃爍。AMD 規則：依 AMD 的 FSR 文件建議，比自動再銳利一級；"
                              "細緻的圖樣可能閃爍得更明顯。使用遊戲本身的放大方式時無效。\n\n重新啟動後生效。",
    [UI_MENU_GPU] = "顯示卡", [UI_MENU_GPU_DESC] = "選擇執行遊戲的顯示卡。除非需要指定特定顯示卡，否則請使用自動。",
    [UI_MENU_GPU_AUTO] = "自動",
    [UI_MENU_PERF_OVERLAY] = "效能資訊",
    [UI_MENU_PERF_OVERLAY_DESC] = "在右上角顯示 FPS。計數器以無背景的大型數字顯示。完整還會顯示影格時間圖表與硬體統計。"
                                  "細項會將圖表中的每個影格拆成各個部分：遊戲本身的運算、GPU 影格準備、"
                                  "依等待對象分類的等待時間，以及幀率上限。按 F10 可循環切換模式。",
    [UI_MENU_PERF_OFF] = "關閉", [UI_MENU_PERF_FPS] = "FPS", [UI_MENU_PERF_FULL] = "完整", [UI_MENU_PERF_BREAKDOWN] = "細項",
    [UI_MENU_PERF_COUNTER] = "計數器",
    // printf format of the overlay line in FPS mode: the frame rate
    [UI_PERF_LINE_FPS] = "%.0f fps",
    [UI_PERF_LINE_FPS_FG] = "%.0f fps (%.0f) FG",
    // the small label beside the number in Counter mode
    [UI_PERF_FPS_LABEL] = "FPS",
    [UI_MENU_RESOLUTION_GROUP] = "解析度",
    [UI_MENU_DISPLAY_OUTPUT] = "顯示輸出",
    [UI_MENU_RENDER_OPTIONS] = "繪製選項",
    [UI_MENU_OUTPUT_RES] = "繪製解析度",
    [UI_MENU_ULTRAWIDE] = "超寬螢幕",
    [UI_MENU_ENABLE_ULTRAWIDE] = "啟用超寬螢幕",
    [UI_MENU_ULTRAWIDE_DESC] = "為 21:9 與 32:9 螢幕加寬遊戲視野。",
    [UI_MENU_WIDE_RES] = "繪製解析度",
    [UI_MENU_WIDE_RES_DESC] = "設定遊戲畫面在縮放到你的螢幕之前的解析度。"
                             "較高的解析度可能看起來更清晰，但會使用更多 GPU 效能與顯示記憶體。\n\n"
                             "啟用超寬螢幕後才會出現 21:9 與 32:9 的選項。",
    [UI_MENU_HUD_POSITION] = "HUD 位置",
    [UI_MENU_HUD_POSITION_DESC] = "將角落的顯示項目放在靠近螢幕邊緣處，或保留在置中的 16:9 區域內。"
                                 "選單與瞄準標記仍保持置中。",
    [UI_MENU_HUD_EDGES] = "螢幕邊緣", [UI_MENU_HUD_CENTERED] = "置中 (16:9)",
    [UI_MENU_WIDE_DISABLED] = "請先啟用超寬螢幕",
    [UI_MENU_OUTPUT_RES_DESC] = "遊戲繪製畫面與介面所用的大小。超過 1920 x 1080 時，遊戲需要"
                                "更多顯示記憶體與 GPU 時間。較寬的大小 (21:9) 會加寬鏡頭視野，並將 HUD "
                                "移到螢幕四角；較高的大小（16:10、Steam Deck）則會將 HUD 移到上下邊緣。",
    [UI_MENU_RENDER_SCALE] = "3D 繪製比例",
    [UI_MENU_RENDER_SCALE_DESC] = "3D 場景相對於遊戲解析度的大小；遊戲內建的 FSR 會將它放大到該大小。"
                                  "高於 100 % 可減少鋸齒（超取樣），但 GPU 負擔很高。",
    [UI_MENU_RENDER_SCALE_GAME] = "遊戲 (83 %)",
    [UI_MENU_SCENE_RES] = "3D 場景解析度",
    [UI_MENU_SCENE_RES_DESC] = "自動會讓遊戲依負載縮放 3D 場景，通常是繪製解析度每邊的三分之二，再放大。"
                               "完整則以整個繪製解析度繪製 3D 場景："
                               "畫面更清晰，但 GPU 負擔較高，且不會使用放大方式與 DLSS。下次啟動時生效。",
    [UI_MENU_SCENE_RES_AUTO] = "自動（遊戲）", [UI_MENU_SCENE_RES_FULL] = "完整",
    [UI_MENU_UPSCALER] = "放大方式",
    [UI_MENU_UPSCALER_DESC] = "用來放大遊戲 3D 場景的方式。遊戲內建會沿用遊戲本身的放大。"
                              "NVIDIA DLSS（Windows 或 Linux 版本、RTX 顯示卡，"
                              "模型檔放在遊戲旁：nvngx_dlss.dll，Linux 則為 libnvidia-ngx-dlss.so.<version>）、"
                              "AMD FSR 3.1、AMD FSR 4 與 Intel XeSS（libxess.dll 放在 dkb.exe 旁）可取代它；"
                              "DLSS 於下次啟動時生效。"
                              "完成的畫面之後如何配合視窗大小，由「視窗縮放濾鏡」決定。",
    [UI_MENU_UPSCALER_GAME] = "遊戲內建", [UI_MENU_UPSCALER_DLSS] = "NVIDIA DLSS",
    [UI_MENU_UPSCALER_FSR3] = "AMD FSR 3.1", [UI_MENU_UPSCALER_FSR4] = "AMD FSR 4", [UI_MENU_UPSCALER_XESS] = "Intel XeSS",
    [UI_MENU_DLSS_NOT_IN_BUILD] = "DLSS 需要 Windows 或 Linux 版本",
    [UI_MENU_PRESET] = "效能預設",
    [UI_MENU_PRESET_DESC] = "為某一級別的電腦設定繪製解析度、放大方式、材質壓縮與影格生成。"
                            "建議會依你的顯示記憶體、RAM 與處理器數量選擇級別。"
                            "你手動設定的選項會優先於預設。下次啟動時生效。",
    [UI_MENU_PRESET_CUSTOM] = "自訂", [UI_MENU_PRESET_RECOMMENDED] = "建議", [UI_MENU_PRESET_MINIMUM] = "1 最低",
    [UI_MENU_PRESET_LOW] = "2 低", [UI_MENU_PRESET_MEDIUM] = "3 中", [UI_MENU_PRESET_HIGH] = "4 高",
    [UI_MENU_PRESET_ULTRA] = "5 超高",
    [UI_MENU_PRESET_DECK_ACTIVE] = "掌機設定檔使用中",
    [UI_MENU_PRESET_DECK_DESC] = "掌機設定檔 (device_profile) 提供自己的預設值。你仍可調整個別設定。"
                                 "若要使用效能預設，請將 device_profile 設為 desktop 並重新啟動。",
    [UI_MENU_DLSS_MODE] = "放大畫質模式",
    [UI_MENU_DLSS_MODE_DESC] = "DLSS、FSR 3.1 或 FSR 4 將 3D 場景放大的程度：DLAA 以輸出大小繪製，"
                               "極致效能則只用三分之一的大小。在 3D 場景解析度為自動時使用。下次啟動時生效。",
    [UI_MENU_DLSS_MODE_DLAA] = "DLAA（原生）", [UI_MENU_DLSS_MODE_QUALITY] = "畫質",
    [UI_MENU_DLSS_MODE_BALANCED] = "平衡", [UI_MENU_DLSS_MODE_PERFORMANCE] = "效能",
    [UI_MENU_DLSS_MODE_ULTRA_PERF] = "極致效能",
    [UI_MENU_DLSS_PRESET] = "DLSS 模型",
    [UI_MENU_DLSS_PRESET_DESC] = "使用哪個 DLSS 模型放大。自動使用 Transformer 模型 K，極致效能時使用 L。"
                                 "J 與 K 是 DLSS 4 的 Transformer 模型，L 與 M 是 DLSS 4.5 的；"
                                 "M 更銳利，但 GPU 時間約為 K 的三倍。下次放大時生效。",
    [UI_MENU_DLSS_PRE_TONEMAP] = "DLSS 前置色調映射",
    [UI_MENU_DLSS_PRE_TONEMAP_DESC] = "在泛光、光暈與調色之前，先放大未處理的 3D 光照，再於完整螢幕解析度下乾淨地執行這些效果。"
                                      "可減少 SDR 與 HDR 下閃爍的高光、亮點與暗色光暈，但會多用一點 GPU 與 VRAM。",
    [UI_MENU_DLSS_PRE_TONEMAP_DOF] = "背景模糊 (DoF)",
    [UI_MENU_DLSS_PRE_TONEMAP_DOF_DESC] = "開啟 DLSS 前置色調映射時，選擇遊戲日常背景模糊的執行時機。"
                                          "DLSS 之前會維持遊戲原本的順序，前景邊緣更平滑；DLSS 之後會先讓 3D 世界更銳利，再以完整解析度模糊背景。",
    [UI_MENU_DLSS_PRE_TONEMAP_DOF_PRE] = "DLSS 之前",
    [UI_MENU_DLSS_PRE_TONEMAP_DOF_POST] = "DLSS 之後",
    [UI_MENU_FILTER] = "視窗縮放濾鏡",
    [UI_MENU_FILTER_DESC] = "完成的畫面如何縮放到視窗，適用於任何放大方式。預設的 AMD FSR 1，"
                            "會在視窗大於畫面時，以 AMD 的邊緣自適應放大方式放大，與先前相同。"
                            "線性最單純也最柔和；Catmull-Rom 與 Lanczos 能保持更銳利的邊緣，Lanczos 最為明顯。"
                            "這三種在任何視窗大小下也會依銳利度銳化，並縮放遊戲本身的 HDR 畫面。"
                            "視窗小於畫面時，會依每個視窗像素涵蓋的像素進行濾波。",
    [UI_MENU_FILTER_LINEAR] = "線性", [UI_MENU_FILTER_CATMULL_ROM] = "Catmull-Rom", [UI_MENU_FILTER_LANCZOS] = "Lanczos",
    [UI_MENU_FILTER_FSR1] = "AMD FSR 1",
    [UI_MENU_FILTER_SHARPNESS_ONLY] = "視窗 = 輸出：僅影響銳利度",
    [UI_MENU_ASPECT] = "顯示縮放",
    [UI_MENU_ASPECT_DESC] = "預設會維持遊戲的畫面比例，必要時加上黑邊。\n"
                            "拉伸填滿會使用整個視窗或螢幕。只有比例不同時，畫面才會被拉伸。",
    [UI_MENU_ASPECT_FIT] = "預設", [UI_MENU_ASPECT_STRETCH] = "拉伸填滿",
    [UI_MENU_FOV] = "視野",
    [UI_MENU_FOV_DESC] = "以原始角度的百分比調整鏡頭視野。100% 使用遊戲的預設視野。",
    [UI_MENU_SHARPNESS] = "銳利度",
    [UI_MENU_SHARPNESS_DESC] = "在完成的畫面縮放到視窗時進行銳化：使用 AMD FSR 1 時在放大處生效，"
                               "使用線性、Catmull-Rom 或 Lanczos 時在任何視窗大小下都生效，包括與輸出相同的大小。"
                               "0 為關閉。太高會在邊緣出現光暈。",
    [UI_MENU_SHARPNESS_NO_EFFECT] = "此縮放濾鏡在此處無效：請選擇其他濾鏡",
    [UI_MENU_NO_UPSCALING] = "需要較小的遊戲畫面",
    [UI_MENU_SMAA] = "抗鋸齒",
    [UI_MENU_SMAA_DESC] = "減少遊戲畫面與 HUD 的鋸齒。設定越高，GPU 時間越多；FXAA 負擔最小也最柔和。",
    [UI_MENU_SMAA_LOW] = "低", [UI_MENU_SMAA_MEDIUM] = "中", [UI_MENU_SMAA_HIGH] = "高", [UI_MENU_SMAA_FXAA] = "FXAA（最快）",
    [UI_MENU_AO] = "環境光遮蔽",
    [UI_MENU_AO_DESC] = "依場景深度，在角落、物體下方與溝槽中加入柔和的接觸陰影。中以一半解析度運作；高會花費更多 GPU 時間。",
    [UI_MENU_DRAW_DISTANCE] = "裝飾物距離",
    [UI_MENU_DRAW_DISTANCE_DESC] = "草、雜草、花與小石頭繪製的距離。數值越低，CPU 與 GPU 的負擔越輕"
                                   "（距離減半時，繪製次數約減少 40%），裝飾物會在更近處才出現；數值越高則能看得更遠。"
                                   "\n\n重新啟動後生效。",
    [UI_MENU_SHADOW_HIGH] = "高解析度陰影",
    [UI_MENU_SHADOW_HIGH_DESC] = "將太陽的陰影繪製到寬高各兩倍（細節為四倍）的陰影貼圖中：陰影邊緣更銳利、閃爍更少，"
                                 "代價是少許 GPU 時間與約 50 MB 的額外顯示記憶體。\n\n重新啟動後生效。",
    [UI_MENU_SHADOW_FAR] = "遠距離陰影",
    [UI_MENU_SHADOW_FAR_DESC] = "將太陽陰影貼圖涵蓋的距離加倍，從 350 公尺增加到 700 公尺。同一張陰影貼圖涵蓋兩倍距離，"
                                "因此 40 公尺以外的陰影會變得較柔和：建議搭配高解析度陰影使用。\n\n重新啟動後生效。",
    [UI_MENU_HUD_MINIMAL] = "精簡 HUD",
    [UI_MENU_HUD_MINIMAL_DESC] = "隱藏計數器（金幣、晶片、道具、返回氣球與生命瓶），保留愛心、目標與提示，"
                                 "讓畫面更簡潔，也降低 OLED 與電漿螢幕烙印的風險。\n\n重新啟動後生效。",
    [UI_MENU_HUD_COUNTERS] = "HUD 計數器",
    [UI_MENU_HUD_COUNTERS_DESC] = "動態會讓計數器（金幣、晶片、道具、返回氣球、生命與腎上腺素瓶、砲筒）淡出，"
                                  "並在數字變化時重新顯示 4 秒。隱藏則一律不顯示。\n\n立即生效。",
    [UI_MENU_HUD_OBJECTIVE] = "HUD 目標",
    [UI_MENU_HUD_OBJECTIVE_DESC] = "動態會讓目標文字淡出，並在文字變化時重新顯示 8 秒。隱藏則一律不顯示。\n\n立即生效。",
    [UI_MENU_HUD_HEARTS] = "HUD 愛心",
    [UI_MENU_HUD_HEARTS_DESC] = "動態會讓愛心淡出，並在受到傷害後重新顯示 4 秒，生命值偏低時則持續顯示。隱藏則一律不顯示。\n\n立即生效。",
    [UI_MENU_HUD_SHOWN] = "顯示",
    [UI_MENU_HUD_DYNAMIC] = "動態",
    [UI_MENU_HUD_HIDDEN] = "隱藏",
    [UI_MENU_CRT] = "CRT 濾鏡",
    [UI_MENU_CRT_DESC] = "讓完成的畫面（包含遊戲 HUD）呈現 CRT 螢幕的外觀。此選單與效能資訊不受影響。"
                         "立即生效。\n\n"
                         "關閉：不增加額外處理，也不佔用額外記憶體。Lottes 光柵：Timothy Lottes 的 crt-lottes，"
                         "平面光柵（類似 PVM 的外觀，並非校準過的模型）。Lottes 家用電視：同一個著色器，"
                         "帶有曲面、陰影遮罩與光束泛光。Hyllian Fast：Hyllian 的 crt-hyllian-fast，"
                         "掃描線加上洋紅與綠色的遮罩。zfast CRT：Greg Hogan 的 zfast，掃描線較柔和，"
                         "搭配單色光柵遮罩。\n\n"
                         "這些都是 SDR 濾鏡：使用遊戲本身的 HDR 時會被略過，但選擇仍會保留。",
    [UI_MENU_CRT_LOTTES_GRILLE] = "Lottes 光柵", [UI_MENU_CRT_LOTTES_TV] = "Lottes 家用電視",
    [UI_MENU_CRT_HYLLIAN] = "Hyllian Fast", [UI_MENU_CRT_ZFAST] = "zfast CRT",
    [UI_MENU_CRT_NATIVE_HDR] = "使用遊戲本身的 HDR 時略過",
    [UI_MENU_CRT_LINES] = "CRT 掃描線數",
    [UI_MENU_CRT_LINES_DESC] = "畫面所繪製的虛擬 CRT 螢幕的線數，並非繪製解析度。最多為視窗高度的一半；"
                               "寬度則依畫面比例決定。視窗高度若不是線數的整數倍，可能出現摩爾紋。",
    [UI_MENU_CRT_LINES_240] = "240", [UI_MENU_CRT_LINES_480] = "480", [UI_MENU_CRT_LINES_720] = "720",
    [UI_MENU_COLOR] = "色彩",
    [UI_MENU_COLOR_PRESET] = "色彩設定檔",
    [UI_MENU_COLOR_PRESET_DESC] = "遊戲預設使用原始色彩。\n鮮豔 (OLED) 會增強對比與色彩。\n"
                                  "清晰會讓畫面稍微更明亮、更鮮豔。\n\n"
                                  "調整任何滑桿都會將設定檔切換為自訂。",
    [UI_MENU_COLOR_DEFAULT] = "遊戲預設", [UI_MENU_COLOR_VIVID] = "鮮豔 (OLED)", [UI_MENU_COLOR_CLARITY] = "清晰",
    [UI_MENU_COLOR_CUSTOM] = "自訂",
    [UI_MENU_COLOR_BRIGHTNESS] = "亮度", [UI_MENU_COLOR_BRIGHTNESS_DESC] = "讓畫面更亮或更暗。預設為 0%。",
    [UI_MENU_COLOR_CONTRAST] = "對比",
    [UI_MENU_COLOR_CONTRAST_DESC] = "數值越高，暗處越暗、亮處越亮。預設為 100%。",
    [UI_MENU_COLOR_SATURATION] = "飽和度",
    [UI_MENU_COLOR_SATURATION_DESC] = "數值越高，色彩越鮮豔。預設為 100%。",
    [UI_MENU_COLOR_GAMMA] = "Gamma",
    [UI_MENU_COLOR_GAMMA_DESC] = "低於 1.00 會讓陰影與中間調變亮，高於 1.00 則變暗。",
    [UI_MENU_HDR_GROUP] = "HDR（實驗性）",
    [UI_MENU_HDR] = "HDR 輸出",
    [UI_MENU_HDR_DESC] = "在 HDR 螢幕上增強遊戲 SDR 畫面的高光亮度。\n\n"
                         "請先在系統的顯示設定中啟用 HDR。",
    [UI_MENU_HDR_NATIVE] = "遊戲本身的 HDR",
    [UI_MENU_HDR_NATIVE_DESC] = "在更新 3.2.0 上使用遊戲本身的 HDR。高光會依峰值亮度，最高到 1400 尼特。"
                                "此模式會停用 FSR 1、SMAA 與色彩調整。",
    [UI_MENU_HDR_PEAK] = "峰值亮度",
    [UI_MENU_HDR_PEAK_DESC] = "將最亮的高光設為與你螢幕的峰值亮度（尼特）相符。",
    [UI_MENU_HDR_GAME] = "遊戲亮度",
    [UI_MENU_HDR_GAME_DESC] = "設定遊戲與 HUD 中一般白色的亮度。若畫面看起來太暗，請調高。",
    [UI_MENU_HDR_UI] = "設定選單亮度",
    [UI_MENU_HDR_UI_DESC] = "設定此設定選單中白色的亮度。遊戲 HUD 則依遊戲亮度。",

    [UI_MENU_FRAME_RATE_GROUP] = "幀率",
    [UI_MENU_FPS_LIMIT] = "幀率上限",
    [UI_MENU_DKB_FPS_LIMIT_DESC] = "限制遊戲的幀率。螢幕更新率會使用你螢幕目前的更新率。",
    [UI_MENU_FPS_LIMIT_DESC] = "遊戲每秒最多繪製的影格數。超過 60 屬於實驗性，且需要開啟「遊戲速度依時鐘」。"
                               "無限制屬於實驗性。",
    [UI_MENU_FPS_30] = "30 FPS", [UI_MENU_FPS_40] = "40 FPS", [UI_MENU_FPS_45] = "45 FPS",
    [UI_MENU_FPS_60] = "60 FPS", [UI_MENU_FPS_90] = "90 FPS", [UI_MENU_FPS_120] = "120 FPS", [UI_MENU_FPS_144] = "144 FPS",
    // the monitor's refresh rate; printf format with the rate in Hz when it is known
    [UI_MENU_FPS_DISPLAY] = "螢幕更新率", [UI_MENU_FPS_DISPLAY_HZ] = "螢幕更新率 (%.0f Hz)",
    // the monitor's rate divided evenly (frame_rate.c match_hz); printf format with that frame rate when it is known
    [UI_MENU_FPS_MATCH] = "配合螢幕", [UI_MENU_FPS_MATCH_HZ] = "配合螢幕 (%.0f FPS)",
    [UI_MENU_FPS_UNLIMITED] = "無限制",
    [UI_MENU_FPS_NEEDS_REALTIME] = "請啟用「允許更高幀率」並重新啟動",
    [UI_MENU_REALTIME] = "遊戲速度依時鐘",
    [UI_MENU_REALTIME_DESC] = "依實際時間推進遊戲，因此單一影格變慢時，遊戲不會跟著變慢。",
    [UI_MENU_DKB_REALTIME] = "允許更高幀率",
    [UI_MENU_DKB_REALTIME_DESC] = "解除幀率上限設定的限制，包含超過 60 FPS 的幀率。"
                                  "遊戲的計時會隨 FPS 調整。此模式屬於實驗性。",
    [UI_MENU_ANTILAG] = "AMD Anti-Lag 2（實驗性）",
    [UI_MENU_ANTILAG_DESC] = "AMD 顯示卡：每個影格盡可能晚才開始，以降低操作延遲。僅在驅動程式支援時顯示。",
    [UI_MENU_REFLEX] = "NVIDIA Reflex",
    [UI_MENU_REFLEX_DESC] = "NVIDIA 顯示卡：每個影格盡可能晚才開始，以降低操作延遲。"
                            "使用影格生成時不會啟用。僅在驅動程式支援時顯示。",
    [UI_MENU_REFLEX2] = "NVIDIA Reflex 2 (Frame Warp)",
    [UI_MENU_REFLEX2_DESC] = "NVIDIA 顯示卡 (nvngx_latewarp.dll)：在顯示前依最新的滑鼠轉向重新投影每個影格。與 Reflex 1 互斥，不與影格生成同時使用。",
    [UI_MENU_REFLEX_ON] = "開啟", [UI_MENU_REFLEX_BOOST] = "開啟 + Boost",
    [UI_MENU_CLOTH_REALTIME] = "布料依時鐘",
    [UI_MENU_CLOTH_REALTIME_DESC] = "布料與毛髮也依實際時間推進。",
    [UI_MENU_HIGHFPS_FIX] = "高幀率修正",
    [UI_MENU_HIGHFPS_FIX_DESC] = "修正在每秒 30 影格以上會異常的物理運算，以及在 60 以上會一直半透明或消失的物件。",
    [UI_MENU_GAME_LANG] = "遊戲語言", [UI_MENU_GAME_LANG_DESC] = "遊戲文字與語音所使用的語言。",
    [UI_MENU_GAME_LANG_AUTO] = "自動",
    [UI_MENU_OPERATION_MODE] = "主機模式",
    [UI_MENU_OPERATION_MODE_DESC] = "選擇遊戲使用的 Switch 模式。TV 模式使用電視的設定檔，掌上模式使用攜帶式的設定檔。",
    [UI_MENU_MODE_DOCKED] = "TV 模式", [UI_MENU_MODE_HANDHELD] = "掌上模式",
    [UI_MENU_ASSUME_FOCUS] = "在背景持續執行",
    [UI_MENU_ASSUME_FOCUS_DESC] = "在你使用其他視窗時，讓遊戲繼續執行。關閉後，切換離開時遊戲會暫停。\n\n"
                                  "在載入中暫停，可能導致載入無法完成。",

    [UI_MENU_AMIIBO_FOLDER] = "amiibo 資料夾",
    [UI_MENU_AMIIBO_FOLDER_DESC] = "下方清單要顯示 amiibo 資料夾中的哪個子資料夾。",
    [UI_MENU_AMIIBO_TOP] = "最上層資料夾",
    [UI_MENU_AMIIBO] = "感應區的 amiibo",
    [UI_MENU_AMIIBO_DESC] = "遊戲要求你掃描 amiibo 時所找到的 amiibo。選好後，使用遊戲中的 amiibo 選項，"
                            "或與要求 amiibo 的角色對話；遊戲每次查詢時都會掃描它。\n\n"
                            "無：告知遊戲沒有 NFC 讀取器。",
    [UI_MENU_AMIIBO_NONE] = "無",
    [UI_MENU_AMIIBO_EMPTY] = "還沒有 amiibo 檔案。請開啟下方的 amiibo 資料夾，放入你自己的標籤傾印檔"
                             "（.bin 或 Flipper .nfc），也可以放在子資料夾中。幾秒內就會顯示在這裡。",
    [UI_MENU_AMIIBO_OPEN] = "amiibo 檔案",
    [UI_MENU_AMIIBO_OPEN_DO] = "開啟資料夾",
    [UI_MENU_AMIIBO_OPEN_DESC] = "開啟讀取 amiibo 檔案的資料夾，讓你新增或移除檔案。"
                                 "安裝程式的主畫面也可以將檔案或整個資料夾複製進去。\n\n"
                                 "可在 dkb.ini 中以 amiibo_dir 指定其他資料夾。",

    [UI_MENU_VOLUME] = "音量", [UI_MENU_VOLUME_DESC] = "調整遊戲的整體音量。設為 0% 可讓遊戲靜音。",
    [UI_MENU_MUSIC_VOLUME] = "音樂音量",
    [UI_MENU_MUSIC_VOLUME_DESC] = "僅調整音樂，受上方音量影響。設為 0 時音樂關閉，音效與語音仍會保留。",
    [UI_MENU_AUDIO_CHANNELS] = "音訊輸出",
    [UI_MENU_AUDIO_CHANNELS_DESC] = "選擇立體聲或 5.1 環繞聲。自動會在你的預設音訊裝置支援至少六個聲道時使用 5.1。",
    [UI_MENU_CHANNELS_AUTO] = "自動", [UI_MENU_CHANNELS_STEREO] = "立體聲", [UI_MENU_CHANNELS_51] = "5.1 環繞聲",

    [UI_MENU_CONTROLLER] = "手把", [UI_MENU_MOUSE_KEYBOARD] = "滑鼠與鍵盤",
    [UI_MENU_MOTION] = "體感操作", [UI_MENU_MOTION_DESC] = "使用手把的陀螺儀瞄準。",
    [UI_MENU_GYRO_CALIBRATION] = "陀螺儀偏移校正",
    [UI_MENU_GYRO_CALIBRATION_DESC] = "扣除手把靜止時的漂移量，數值由下方的校正項目量測。"
                                      "關閉時，量測值仍會保留。",
    [UI_MENU_GYRO_CALIBRATE] = "校正陀螺儀",
    [UI_MENU_GYRO_CALIBRATE_DESC] = "量測陀螺儀靜止時的漂移並將其移除。請將手把放下，或固定不動兩秒。",
    [UI_MENU_GYRO_CALIBRATE_WAIT] = "校正中...",
    [UI_MENU_GYRO_CALIBRATED] = "%s，已校正",
    [UI_MENU_GYRO_CALIBRATE_FAILED] = "校正失敗",
    [UI_MENU_GYRO_CALIBRATE_MOVED] = "手把移動了：請固定不動後再試一次",
    [UI_MENU_GYRO_AUTO_BIAS] = "靜止時學習陀螺儀漂移",
    [UI_MENU_GYRO_AUTO_BIAS_DESC] = "每當手把靜置在桌上時，學習陀螺儀殘留的漂移並將其扣除。"
                                    "適用於校正後瞄準點仍會緩慢滑動的情況。手持中的手把不會用來學習。實驗性。",
    [UI_MENU_RUMBLE_STRENGTH] = "震動強度",
    [UI_MENU_RUMBLE_STRENGTH_DESC] = "手把震動的強度。",
    [UI_MENU_RUMBLE_CURVE] = "震動曲線",
    [UI_MENU_RUMBLE_CURVE_DESC] = "數值較低時，細微的震動更容易感受到。",
    [UI_MENU_RUMBLE_TRIGGERS] = "扳機震動 (Xbox)",
    [UI_MENU_RUMBLE_TRIGGERS_DESC] = "在支援的 Xbox 手把上啟用扳機震動。",
    [UI_MENU_RENHDRUM] = "細緻震動 (RenHDrum)",
    [UI_MENU_RENHDRUM_DESC] = "透過 RenHDrum，在 DualSense、Switch Pro 與 Xbox 手把上播放遊戲的 HD 震動。"
                              "自動會在 RenHDrum 的函式庫位於遊戲旁時使用它（安裝程式會下載）；"
                              "關閉則永遠不載入，例如第三方 Switch Pro 手把運作異常時。下次啟動時生效。",
    [UI_MENU_RENHDRUM_SPEAKER] = "手把喇叭音量 (DualSense)",
    [UI_MENU_RENHDRUM_SPEAKER_DESC] = "RenHDrum 細緻震動所使用的 DualSense 手把喇叭音量。"
                                      "設為 0% 可讓手把喇叭靜音，同時保留震動與自適應扳機。",
    [UI_MENU_SWITCH2] = "Switch 2 手把（藍牙）",
    [UI_MENU_SWITCH2_DESC] = "透過藍牙使用 Joy-Con 2 與 Pro Controller 2，並支援 HD 震動。"
                             "配對時，請在遊戲開啟的狀態下按住手把的 Sync 按鈕；之後按任何按鈕即可重新連線。"
                             "透過 USB 連接時不需要此設定。下次啟動時生效。",
    [UI_MENU_PAD_LIBUSB] = "Switch 2 手把 (USB / libusb)",
    [UI_MENU_PAD_LIBUSB_DESC] = "控制 SDL 的 libusb 後端，它能在沒有 Steam 的情況下，透過 USB 喚醒 Switch 2 手把與 "
                                "Nintendo GameCube 轉接器。自動僅在 Windows 上、啟動時已連接這類裝置時才啟用，"
                                "以避免部分 XInput 手把造成當機；開啟會保持啟用，以便熱插拔；關閉則永遠不載入 libusb。"
                                "下次啟動時生效。",
    [UI_MENU_PAD_LAYOUT] = "按鈕配置",
    [UI_MENU_PAD_LAYOUT_DESC] = "選擇實體的正面按鈕配置。自動會在右側按鈕標示為 A 時使用 Switch 配置，"
                                "否則會對調 A/B 與 X/Y。\n\n"
                                "Switch 配置是 A 在右、X 在上。對調 A/B 與 X/Y 是 A 在下、X 在左，"
                                "同時保留一般的字母提示。\n\n"
                                "Switch 配置 + 對調字母會保持 Switch 的按鈕位置，並在重新啟動後，"
                                "於字母提示中對調 A/B 與 X/Y。PlayStation 符號依啟動時的配置而定。",
    [UI_MENU_PAD_LAYOUT_AUTO] = "自動", [UI_MENU_PAD_LAYOUT_NINTENDO] = "Switch 配置",
    [UI_MENU_PAD_LAYOUT_XBOX] = "對調 A/B 與 X/Y", [UI_MENU_PAD_LAYOUT_XBOX_PROMPTS] = "Switch 配置 + 對調字母",
    [UI_MENU_PAD_LAYOUT_IN_USE] = "使用中：%s",
    [UI_MENU_PAD_LAYOUT_PROMPTS_MISSING] = "缺少提示檔案：請重新執行安裝程式",
    [UI_MENU_PAD_LAYOUT_PROMPTS_RESTART] = "提示在重新啟動後變更",
    [UI_MENU_DKB_PAD_LAYOUT_RESTART_DETAIL] = "請重新啟動遊戲，讓畫面上的按鈕提示配合所選的配置。",
    [UI_MENU_PAD_PROMPTS] = "按鈕提示樣式",
    [UI_MENU_DKB_PAD_LAYOUT_DESC] = "Switch 配置是 A 在右、X 在上。"
                                    "對調 A/B 與 X/Y 是 A 在下、X 在左。操作會立即變更，"
                                    "畫面上的提示則在重新啟動後更新。",
    [UI_MENU_PAD_PROMPTS_DESC] = "選擇畫面上的按鈕圖示。Nintendo 與 Xbox 各自使用其字母，"
                                 "PlayStation 使用符號。自動會在啟動時偵測 PlayStation 手把。"
                                 "所有提示樣式都會在重新啟動後生效。",
    [UI_MENU_PAD_PROMPTS_NINTENDO] = "Nintendo", [UI_MENU_PAD_PROMPTS_XBOX] = "Xbox",
    [UI_MENU_PAD_PROMPTS_PLAYSTATION] = "PlayStation",
    [UI_MENU_PAD_PROMPTS_KEYBOARD] = "鍵盤",
    [UI_MENU_PAD_PROMPTS_KEYBOARD_SETUP] = "鍵盤提示需要重新執行安裝程式（或 tools/dkb_ps_prompts.py --keyboard）",
    [UI_MENU_STICK_DEADZONE] = "搖桿死區",
    [UI_MENU_STICK_DEADZONE_DESC] = "設定搖桿要推多遠才會被偵測。若角色或鏡頭會自行漂移，請調高。",
    [UI_MENU_TRIGGER_THRESHOLD] = "扳機門檻",
    [UI_MENU_TRIGGER_THRESHOLD_DESC] = "ZL 與 ZR 要按多深才算按下。數值越低，反應越快。",
    [UI_MENU_PAD_BACKGROUND] = "背景時的手把輸入",
    [UI_MENU_PAD_BACKGROUND_DESC] = "開啟：其他視窗在前景時，手把仍可繼續操作。\n\n"
                                   "關閉：在遊戲視窗回到前景前，遊戲會忽略手把，與鍵盤的行為相同。"
                                   "視窗回來時仍按住的按鈕，會在放開後才算一次。",
    [UI_MENU_MOUSE_CAMERA] = "滑鼠直接控制鏡頭",
    [UI_MENU_MOUSE_CAMERA_DESC] = "移動滑鼠會直接轉動跟隨鏡頭。其他鏡頭模式會將滑鼠移動視為搖桿輸入。",
    [UI_MENU_MOUSE_SENS] = "滑鼠靈敏度",
    [UI_MENU_MOUSE_SENS_DESC] = "設定移動滑鼠時鏡頭轉動的幅度。",

    [UI_BINDS_HELP_KEYS] = "點選一個按鍵設定或按 Enter，然後按下按鍵或滑鼠按鈕。按 Delete 或 Backspace 可清除。"
                           "已被使用的按鍵會移到新的動作。",
    [UI_BINDS_HELP_PAD] = "在按鍵設定上按 A，然後按下手把按鈕。按 X 可清除。已被使用的按鈕會互相"
                          "對調。左搖桿用於移動，右搖桿用於控制鏡頭。",
    [UI_BINDS_COL_KEY1] = "主要", [UI_BINDS_COL_KEY2] = "次要",
    [UI_BINDS_GROUP_BUTTONS] = "按鈕", [UI_BINDS_GROUP_MOVE] = "移動", [UI_BINDS_GROUP_CAMERA] = "鏡頭",
    [UI_BINDS_PRESS_KEY] = "請按下要用於「%s」的按鍵或滑鼠按鈕",
    [UI_BINDS_PRESS_PAD] = "請按下要用於「%s」的手把按鈕",
    [UI_BINDS_CANCEL_HINT] = "按 Esc 取消，或等待 %d 秒",
    [UI_BINDS_TAKEN] = "%s 已從 %s 移走", [UI_BINDS_SWAPPED] = "%s 與 %s 已對調",
    [UI_BINDS_SET] = "按鍵設定組", [UI_BINDS_SET_PLAY] = "遊玩", [UI_BINDS_SET_MAP] = "地圖",
    [UI_BINDS_SET_DESC] = "遊玩是一般的設定組。地圖是第二組設定，只在 3D 地圖畫面開啟時使用。",
    [UI_BINDS_HELP_MAP] = "這些僅在地圖開啟時生效。標示為「與遊玩相同」的項目會沿用其遊玩時的設定；"
                          "按 Delete 或 Backspace 可讓項目恢復成這樣。指定給地圖項目的按鍵，會從該處的其他項目中移走。",
    [UI_BINDS_SAME] = "與遊玩相同",
    [UI_BINDS_RESET] = "重設所有按鍵設定",
    [UI_BINDS_RESET_DESC] = "恢復為預設按鍵與手把按鈕。上方的按鈕配置會重新套用：重新指定過的手把按鈕會維持你設定的位置，直到執行此重設為止。",
    [UI_BIND_A] = "A", [UI_BIND_B] = "B", [UI_BIND_X] = "X", [UI_BIND_Y] = "Y",
    [UI_BIND_LCLICK] = "左搖桿按下", [UI_BIND_RCLICK] = "右搖桿按下", [UI_BIND_L] = "L",
    [UI_BIND_R] = "R", [UI_BIND_ZL] = "ZL", [UI_BIND_ZR] = "ZR", [UI_BIND_PLUS] = "Plus", [UI_BIND_MINUS] = "Minus",
    [UI_BIND_LEFT] = "十字鍵 左", [UI_BIND_UP] = "十字鍵 上", [UI_BIND_RIGHT] = "十字鍵 右",
    [UI_BIND_DOWN] = "十字鍵 下",
    [UI_BIND_LSTICK_LEFT] = "向左移動", [UI_BIND_LSTICK_UP] = "向前移動", [UI_BIND_LSTICK_RIGHT] = "向右移動",
    [UI_BIND_LSTICK_DOWN] = "向後移動",
    [UI_BIND_RSTICK_LEFT] = "鏡頭向左", [UI_BIND_RSTICK_UP] = "鏡頭向上", [UI_BIND_RSTICK_RIGHT] = "鏡頭向右",
    [UI_BIND_RSTICK_DOWN] = "鏡頭向下",
    [UI_BIND_DESC_A] = "互動、撿取、對話。", [UI_BIND_DESC_B] = "奔跑、取消、返回。",
    [UI_BIND_DESC_X] = "跳躍。", [UI_BIND_DESC_Y] = "攻擊。", [UI_BIND_DESC_LCLICK] = "蹲下。",
    [UI_BIND_DESC_RCLICK] = "第一人稱視角。", [UI_BIND_DESC_L] = "能力。",
    [UI_BIND_DESC_R] = "投擲武器。", [UI_BIND_DESC_ZL] = "防禦、鎖定目標。", [UI_BIND_DESC_ZR] = "弓。",
    [UI_BIND_DESC_PLUS] = "選單、道具欄。", [UI_BIND_DESC_MINUS] = "地圖。",
    [UI_BIND_DESC_DPAD] = "快速選擇。",
    [UI_BIND_DESC_MOVE] = "像左搖桿一樣移動 DK。手把的左搖桿也一律可用。",
    [UI_BIND_DESC_CAMERA] = "像右搖桿一樣轉動鏡頭。滑鼠與手把的右搖桿也一律可用。",
    [UI_DKB_BIND_A] = "跳躍。在選單中確定選項。",
    [UI_DKB_BIND_B] = "向下出拳。在選單中返回。",
    [UI_DKB_BIND_X] = "向上出拳。",
    [UI_DKB_BIND_Y] = "向前出拳，或揮動手上抓著的地塊。",
    [UI_DKB_BIND_LCLICK] = "使用 Bananza 操作設定中指定給按下左搖桿的動作。",
    [UI_DKB_BIND_RCLICK] = "使用 Bananza 操作設定中指定給按下右搖桿的動作。",
    [UI_DKB_BIND_L] = "按住可吹口哨，並顯示通往目標的路線。",
    [UI_DKB_BIND_R] = "使用拍手收集附近的道具，並顯示隱藏的物件。",
    [UI_DKB_BIND_ZL] = "向前翻滾，或在抓著地塊時進行地面滑行。",
    [UI_DKB_BIND_ZR] = "抓起一塊地形，或投擲手上抓著的地塊。",
    [UI_DKB_BIND_PLUS] = "開啟暫停選單。",
    [UI_DKB_BIND_MINUS] = "開啟地圖。",
    [UI_DKB_BIND_LEFT] = "切換到上一個已解鎖的 Bananza 形態。",
    [UI_DKB_BIND_UP] = "開啟技能選單。",
    [UI_DKB_BIND_RIGHT] = "切換到下一個已解鎖的 Bananza 形態。",
    [UI_DKB_BIND_DOWN] = "可使用時開啟拍照模式。",
    [UI_DKB_BIND_MOVE] = "讓 Donkey Kong 往這個方向移動。",
    [UI_DKB_BIND_CAMERA] = "讓鏡頭往這個方向轉動。",
    [UI_KEY_SPACE] = "空白鍵", [UI_KEY_TAB] = "Tab", [UI_KEY_LSHIFT] = "左 Shift", [UI_KEY_LCTRL] = "左 Ctrl",
    [UI_KEY_UP] = "上方向鍵", [UI_KEY_DOWN] = "下方向鍵", [UI_KEY_LEFT] = "左方向鍵",
    [UI_KEY_RIGHT] = "右方向鍵",
    [UI_KEY_MOUSE_L] = "滑鼠左鍵", [UI_KEY_MOUSE_R] = "滑鼠右鍵", [UI_KEY_MOUSE_M] = "滑鼠中鍵",
    [UI_KEY_MOUSE_X1] = "滑鼠按鍵 4", [UI_KEY_MOUSE_X2] = "滑鼠按鍵 5",
    [UI_KEY_ENTER] = "Enter", [UI_KEY_BACKSPACE] = "Backspace", [UI_KEY_RSHIFT] = "右 Shift",
    [UI_KEY_RCTRL] = "右 Ctrl", [UI_KEY_LALT] = "Alt", [UI_KEY_CAPSLOCK] = "Caps Lock", [UI_KEY_INSERT] = "Insert",
    [UI_KEY_DELETE] = "Delete", [UI_KEY_HOME] = "Home", [UI_KEY_END] = "End", [UI_KEY_PAGEUP] = "Page Up",
    [UI_KEY_PAGEDOWN] = "Page Down", [UI_KEY_NUM_FMT] = "數字鍵 %s",
    [UI_KEY_WHEEL_UP] = "滾輪向上", [UI_KEY_WHEEL_DOWN] = "滾輪向下",
    [UI_PAD_SOUTH] = "下方按鈕", [UI_PAD_EAST] = "右側按鈕", [UI_PAD_WEST] = "左側按鈕",
    [UI_PAD_NORTH] = "上方按鈕", [UI_PAD_LSTICK] = "左搖桿", [UI_PAD_RSTICK] = "右搖桿",
    [UI_PAD_L] = "左肩鍵", [UI_PAD_R] = "右肩鍵", [UI_PAD_START] = "Start", [UI_PAD_BACK] = "Back",
    [UI_PAD_DPAD_LEFT] = "十字鍵 左", [UI_PAD_DPAD_UP] = "十字鍵 上", [UI_PAD_DPAD_RIGHT] = "十字鍵 右",
    [UI_PAD_DPAD_DOWN] = "十字鍵 下", [UI_PAD_ZL] = "左扳機", [UI_PAD_ZR] = "右扳機",
    [UI_PAD_LPADDLE1] = "左背面按鈕", [UI_PAD_RPADDLE1] = "右背面按鈕",
    [UI_PAD_LPADDLE2] = "左背面按鈕 2", [UI_PAD_RPADDLE2] = "右背面按鈕 2", [UI_PAD_TOUCHPAD] = "觸控板",
    [UI_PAD_CROSS] = "叉叉", [UI_PAD_CIRCLE] = "圓圈", [UI_PAD_SQUARE] = "方塊", [UI_PAD_TRIANGLE] = "三角形",

    [UI_MENU_MENU_LANG] = "設定語言", [UI_MENU_MENU_LANG_DESC] = "設定設定選單與效能資訊所使用的語言。"
                             "系統預設會在選單支援你的系統語言時沿用，否則使用英文。",
    [UI_MENU_MENU_LANG_AUTO] = "系統預設",
    [UI_MENU_THEME] = "選單主題", [UI_MENU_THEME_DK] = "Donkey Kong", [UI_MENU_THEME_CLASSIC] = "經典",
    [UI_MENU_THEME_DESC] = "選擇 Donkey Kong 主題，或經典的綠金配色主題。",
    [UI_MENU_HINT] = "啟動提示", [UI_MENU_HINT_TEXT] = "F1 或 Minus + Plus：設定與結束遊戲",
    [UI_MENU_STALE_BUILD] = "此遊戲是以 %s 建置的；安裝程式為 %s。請重新執行安裝程式以更新遊戲。",
    [UI_MENU_HINT_DESC] = "遊戲啟動時，會顯示幾秒鐘開啟設定選單的方式。",

    [UI_MENU_ADV_WARNING] = "這些設定用於測試與疑難排解。請在了解原因時才變更。",
    [UI_MENU_GROUP_SCHED] = "排程", [UI_MENU_GROUP_SHADERS] = "著色器與管線",
    [UI_MENU_GROUP_TEXMEM] = "材質與記憶體", [UI_MENU_GROUP_FIXES] = "繪製修正",
    [UI_MENU_GROUP_VULKAN] = "Vulkan", [UI_MENU_GROUP_DIAG] = "診斷",
    [UI_MENU_ASYNC_PREEMPT] = "虛擬核心搶佔",
    [UI_MENU_ASYNC_PREEMPT_DESC] = "讓遊戲執行緒可以中斷同一個虛擬核心上的另一個執行緒。",
    [UI_MENU_PREEMPT_OFF] = "關閉", [UI_MENU_PREEMPT_ON] = "開啟", [UI_MENU_PREEMPT_INHERIT] = "僅繼承",
    [UI_MENU_REPLAY_ASYNC] = "GPU 影格準備使用獨立執行緒",
    [UI_MENU_REPLAY_ASYNC_DESC] = "在獨立的執行緒（而非遊戲執行緒）上為 GPU 準備影格。最多增加一個影格的延遲。",
    [UI_MENU_REPLAY_THREADS] = "記錄大型繪製階段的執行緒數",
    [UI_MENU_REPLAY_THREADS_DESC] = "以這麼多個執行緒同時記錄大型繪製階段的繪製呼叫。"
                                    "自動在 12 個以上邏輯處理器時使用 6 個執行緒，在 6 到 11 個時使用 4 個"
                                    "（AMD 僅限獨立顯示卡，且使用專有驅動程式或 RADV，這是實測過的情況）；"
                                    "關閉則以單一執行緒記錄。在核心很多的 CPU 上，繁忙區域會更快。",
    [UI_MENU_TIMER_1MS] = "1 ms Windows 計時器",
    [UI_MENU_TIMER_1MS_DESC] = "將系統計時器解析度提高到 1 ms，讓影格節奏更穩定。",
    [UI_MENU_PIPE_WAIT] = "等待中的繪製處理",
    [UI_MENU_PIPE_WAIT_DESC] = "預設會維持目前的排程，並為等待中的繪製保留一個工作執行緒；舊版（繪製）則使用先前的排程。",
    [UI_MENU_PIPE_WAIT_DEFAULT] = "預設", [UI_MENU_PIPE_WAIT_DRAW] = "舊版（繪製）",
    [UI_MENU_PIPE_SKIP] = "管線建立期間略過的繪製",
    [UI_MENU_PIPE_SKIP_DESC] = "哪些繪製會被捨棄，而不是等待它們的管線。",
    [UI_MENU_PIPE_SKIP_STRICT] = "嚴格", [UI_MENU_PIPE_SKIP_ANY] = "任何",
    [UI_MENU_PIPE_SKIP_FULLSCREEN] = "全螢幕階段",
    [UI_MENU_LIB_PREBUILD] = "階段函式庫預先建置",
    [UI_MENU_LIB_PREBUILD_DESC] = "在背景預先建置著色器階段函式庫。",
    [UI_MENU_LIB_PREBUILD_THREADS] = "階段函式庫預先建置執行緒數",
    [UI_MENU_LIB_PREBUILD_THREADS_DESC] = "預先建置所使用的執行緒數；自動會依你的 CPU 選擇數量。",
    [UI_MENU_PIPE_PREBUILD] = "管線預先建置",
    [UI_MENU_PIPE_PREBUILD_DESC] = "預先建置已知的管線。",
    [UI_MENU_PREWARM_XLATE] = "轉譯器預熱",
    [UI_MENU_PREWARM_XLATE_DESC] = "啟動時轉譯已知著色器的執行緒數；自動會使用 CPU 執行緒數的一半，最多 16 個。",
    [UI_MENU_GPL] = "圖形管線函式庫",
    [UI_MENU_GPL_DESC] = "使用 Vulkan 管線函式庫擴充；若你的驅動程式因此運作異常，請關閉。",
    [UI_MENU_ASTC] = "ASTC 材質解碼", [UI_MENU_ASTC_DESC] = "壓縮的 ASTC 材質在哪裡解碼。",
    [UI_MENU_ASTC_AUTO] = "自動", [UI_MENU_ASTC_GPU] = "GPU 著色器", [UI_MENU_ASTC_NATIVE] = "原生",
    [UI_MENU_ASTC_CPU] = "CPU",
    [UI_MENU_MEMORY] = "GPU 記憶體模式", [UI_MENU_MEMORY_DESC] = "遊戲記憶體與 GPU 共用的方式。",
    [UI_MENU_MEMORY_AUTO] = "自動", [UI_MENU_MEMORY_IMPORT] = "匯入", [UI_MENU_MEMORY_MIRROR] = "鏡像",
    [UI_MENU_MEMORY_VERIFY] = "驗證",
    [UI_MENU_TEX_ALIAS] = "材質別名",
    [UI_MENU_TEX_ALIAS_DESC] = "在使用中材質的記憶體上建立的新材質，會以該內容開始，而不是空白。",
    [UI_MENU_TEX_VRAM_PRESSURE] = "材質記憶體上限",
    [UI_MENU_TEX_VRAM_PRESSURE_DESC] = "顯示記憶體使用率超過此百分比時，遊戲已釋放的材質會被丟棄（再次使用時會從儲存空間載回）。0 表示保留。",
    [UI_MENU_ASTC_BC] = "將 ASTC 壓縮為 BC3",
    [UI_MENU_ASTC_BC_DESC] = "搭配 GPU 解碼器：將解碼後的 ASTC 材質重新編碼為 BC3，只佔四分之一的顯示記憶體。"
                             "適用於 4 GB 以下的 GPU；材質會稍微偏方塊感。",
    [UI_MENU_LOD_GUARD] = "LOD 防護",
    [UI_MENU_LOD_GUARD_DESC] = "在 GPU 讀取之前，先等遊戲寫完細節層級資料，避免物件在錯誤位置閃現，或遠景在某一個影格變得平坦。",
    [UI_MENU_FIX_C0] = "常數緩衝區修正",
    [UI_MENU_FIX_C0_DESC] = "填入驅動程式保留的常數區 c0（儲存大小、分派大小、點大小、基底執行個體），而不是讀到零。",
    [UI_MENU_FIX_ZERO] = "新 GPU 記憶體清零",
    [UI_MENU_FIX_ZERO_DESC] = "新的 GPU 記憶體集區會以零填滿開始，與 Switch 的記憶體相同。",
    [UI_MENU_LIST_RESTART] = "清單的圖元重啟",
    [UI_MENU_LIST_RESTART_DESC] = "如同 Switch，將遊戲的圖元重啟套用到三角形清單的繪製。"
                                  "沒有它，重啟索引會被當成頂點繪製：例如地圖上會出現被拉長的大三角形。"
                                  "需要支援 primitiveTopologyListRestart 的 GPU。",
    [UI_MENU_BIND_SKIP] = "略過重複的綁定",
    [UI_MENU_BIND_SKIP_DESC] = "最佳化：略過沒有變化的綁定。",
    [UI_MENU_SHADER_MEMO] = "著色器記憶", [UI_MENU_SHADER_MEMO_DESC] = "最佳化：記住著色器的查詢結果。",
    [UI_MENU_PIPE_MEMO] = "管線記憶", [UI_MENU_PIPE_MEMO_DESC] = "最佳化：狀態重複時，重複使用上一次繪製的管線。",
    [UI_MENU_TEX_MEMO] = "材質綁定記憶", [UI_MENU_TEX_MEMO_DESC] = "最佳化：在多次繪製之間記住材質描述元。",
    [UI_MENU_DESC_TEMPLATE] = "描述元範本",
    [UI_MENU_DESC_TEMPLATE_DESC] = "最佳化：批次更新描述元。",
    [UI_MENU_PUSH_SKIP] = "略過重複的推送常數",
    [UI_MENU_PUSH_SKIP_DESC] = "最佳化：略過沒有變化的推送常數。",
    [UI_MENU_SPLIT_DRAWS] = "提早提交 GPU",
    [UI_MENU_SPLIT_DRAWS_DESC] = "在各階段之間，每 N 次繪製就分批提交 GPU 工作，讓 GPU 更早開始；0 為關閉。",
    [UI_MENU_VK_VALIDATION] = "驗證層",
    [UI_MENU_VK_VALIDATION_DESC] = "檢查每一次 Vulkan 呼叫，會讓遊戲大幅變慢。",
    [UI_MENU_VK_VALIDATION_MISSING] = "未安裝驗證層。",
    [UI_MENU_VK_DYN_VERTEX] = "動態頂點狀態",
    [UI_MENU_VK_DYN_VERTEX_DESC] = "強制開啟或關閉動態頂點輸入；預設值依 GPU 而定。",
    [UI_MENU_VK_DYN_A2C] = "動態 Alpha 轉覆蓋率",
    [UI_MENU_VK_DYN_A2C_DESC] = "強制開啟或關閉動態 Alpha 轉覆蓋率。預設：RDNA 2 及更舊的 AMD 驅動程式上為關閉，"
                                "因為開啟時角色會被畫成黑色；其他情況為開啟。",
    [UI_MENU_VK_SUBGROUP_PIN] = "固定子群組大小", [UI_MENU_VK_SUBGROUP_PIN_DESC] = "固定著色器的子群組大小。",
    [UI_MENU_TRACE] = "效能記錄", [UI_MENU_TRACE_DESC] = "將影格時間寫入檔案。",
    [UI_MENU_FLIGHT] = "飛行記錄器",
    [UI_MENU_FLIGHT_DESC] = "保留一小段歷史記錄，並在影格卡住時儲存下來。",
    [UI_MENU_FLIGHT_SPIKE_MS] = "卡住門檻 (ms)",
    [UI_MENU_FLIGHT_SPIKE_MS_DESC] = "視為卡住的影格時間。",
    [UI_MENU_INPUT_RECORD] = "輸入記錄",
    [UI_MENU_INPUT_RECORD_DESC] = "將你的輸入寫入檔案，供回報問題使用。",
    [UI_MENU_OPEN_LOG] = "開啟記錄資料夾", [UI_MENU_OPEN_LOG_DESC] = "顯示存放記錄檔的資料夾。",
    [UI_MENU_COPY_INFO] = "複製系統資訊",
    [UI_MENU_COPY_INFO_DESC] = "將 GPU、驅動程式、CPU、RAM 與已變更的設定複製到剪貼簿。",
    [UI_MENU_SAVE_REPORT] = "儲存問題回報",
    [UI_MENU_SAVE_REPORT_DESC] = "在 dkb.exe 旁的 reports 資料夾中寫入含有系統資訊、記錄與設定的 zip 檔並顯示。請將它附加到 GitHub issue。",
    [UI_MENU_SAVE_REPORT_DONE] = "已儲存",
    [UI_MENU_COPY_INFO_DONE] = "已複製", [UI_MENU_ACTION_FAILED] = "未成功",
    [UI_MENU_RESET] = "將所有設定重設為預設值", [UI_MENU_RESET_DESC] = "適用於所有分頁。",
    [UI_MENU_RESET_CONFIRM] = "要將所有設定重設為預設值嗎？", [UI_MENU_RESET_YES] = "重設",
    [UI_MENU_RESET_NO] = "取消",
    [UI_MENU_TAB_MODS] = "模組",
    [UI_MENU_MODS_NOTE] = "變更會在下次啟動時生效。點選模組或按 A 可開啟或關閉；按左右可調整順序，"
                          "兩個模組含有同一個檔案時，以排在前面的為準。",
    [UI_MENU_MODS_EMPTY] = "還沒有模組。請將每個模組放在 dkb.exe 旁 mods 資料夾內各自的資料夾中"
                           "（下方的「開啟模組資料夾」），然後重新啟動遊戲。請參閱 docs/mods.md。",
    [UI_MENU_MODS_OFF] = "模組已關閉 (DKB_ROMFS_MODS=0)。",
    [UI_MENU_MODS_OPEN] = "開啟模組資料夾",
    [UI_MENU_MODS_OPEN_DESC] = "顯示 dkb.exe 旁的 mods 資料夾，若不存在則會建立。",
    [UI_MENU_MODS_LOOSE] = "散裝檔案",
    [UI_MENU_MODS_BY] = "作者：%s", [UI_MENU_MODS_FILES] = "%u 個檔案",
    [UI_MENU_MODS_OVERRIDDEN] = "%u 個被較高順位的模組覆蓋",
    [UI_MENU_MODS_PATCHES] = "程式碼修補需要執行安裝程式",
    [UI_MENU_MODS_DETAIL] = "取代 %u 個，新增 %u 個。資料夾：%s（%s 配置）。",
    [UI_MENU_TAB_DEBUG] = "除錯",
    [UI_MENU_DBG_NOTE] = "用於測試與問題回報：因為 dkb.ini 中的 debug_menu 已開啟（或 DKB_DEBUG_MENU=1）而顯示。"
                         "變更這裡的開關可能讓遊戲變慢或不穩定。",
    [UI_MENU_DBG_GROUP_LIVE] = "即時數值",
    [UI_MENU_DBG_GROUP_SWITCHES] = "除錯開關",
    [UI_MENU_DBG_GROUP_ACTIONS] = "回報",
    [UI_MENU_DBG_FPS] = "幀率",
    [UI_MENU_DBG_FRAME] = "影格時間",
    [UI_MENU_DBG_REPLAY] = "重播時間",
    [UI_MENU_DBG_DRAWS] = "每影格繪製次數",
    [UI_MENU_DBG_PIPES_BUILT] = "已建立的管線",
    [UI_MENU_DBG_PIPES_QUEUED] = "排隊中的管線",
    [UI_MENU_DBG_PIPES_DESC] = "本次執行中，自此分頁第一次開啟後所建立的圖形管線（計數器會在顯示此分頁或完整效能資訊時運作）。",
    [UI_MENU_DBG_COUNTER_DESC] = "唯讀；此分頁開啟時會持續更新。",
    [UI_MENU_DBG_STALLS] = "停滯",
    [UI_MENU_DBG_STALLS_DESC] = "停滯監視器在「停滯傾印時間」內都沒有看到影格送出的次數；每一次都會在記錄中留下傾印。",
    [UI_MENU_DBG_PROFILE] = "裝置設定檔",
    [UI_MENU_DBG_MODS] = "啟用中的模組",
    [UI_MENU_DBG_BUILD] = "遊戲版本",
    [UI_MENU_DBG_FIX_VS_FAULT] = "光四邊形略過",
    [UI_MENU_DBG_FIX_VS_FAULT_ALL] = "所有 GPU",
    [UI_MENU_DBG_FIX_VS_FAULT_DESC] = "略過會在雪之世界下降時讓 NVIDIA GPU 發生錯誤的頂點階段 (docs/dkb-testing.md)。"
                                      "「所有 GPU」會在每個裝置上執行，以便比較 AMD 的裝置遺失問題。",
    [UI_MENU_DBG_STALL_DUMP] = "停滯傾印時間",
    [UI_MENU_DBG_STALL_DUMP_DESC] = "沒有影格送出達此秒數後，記錄會寫入排程器傾印。0 為關閉。",

    [UI_MENU_OV_FPS] = "%.0f FPS", [UI_MENU_OV_FPS_FG] = "%.0f (%.0f) FG", [UI_MENU_OV_FRAME_MS] = "%.1f ms", [UI_MENU_OV_GAME_PCT] = "遊戲 %.0f%%",
    [UI_MENU_OV_MAX_MS] = "最大 %.1f ms",
    [UI_MENU_OV_GPU] = "GPU", [UI_MENU_OV_CPU] = "CPU", [UI_MENU_OV_RAM] = "RAM", [UI_MENU_OV_VRAM] = "VRAM",
    [UI_MENU_OV_TEMP] = "溫度", [UI_MENU_OV_POWER] = "功耗", [UI_MENU_OV_CLOCK] = "時脈",
    [UI_MENU_OV_NONE] = "-",
    [UI_MENU_OV_REPLAY] = "GPU 影格準備", [UI_MENU_OV_GPU_TIME] = "每影格 GPU 忙碌時間",
    [UI_MENU_OV_PIPE_WAIT] = "管線等待",
    [UI_MENU_OV_SHADER_WAIT] = "著色器等待", [UI_MENU_OV_TEX_UPLOADS] = "材質上傳",
    [UI_MENU_OV_PART_GAME] = "遊戲", [UI_MENU_OV_PART_TEX] = "材質等待", [UI_MENU_OV_PART_FENCE] = "GPU 等待",
    [UI_MENU_OV_PART_PRESENT] = "顯示等待", [UI_MENU_OV_PART_PACE] = "幀率限制",
    [UI_MENU_OV_FMT_PCT] = "%.0f%%", [UI_MENU_OV_FMT_TEMP] = "%.0f °C", [UI_MENU_OV_FMT_POWER] = "%.0f W",
    [UI_MENU_OV_FMT_MHZ] = "%.0f MHz", [UI_MENU_OV_FMT_GB] = "%.1f GB", [UI_MENU_OV_FMT_GB_OF] = "/ %.1f GB",
    [UI_MENU_OV_GAME_GB] = "遊戲 %.1f GB", [UI_MENU_OV_FMT_MS] = "%.2f ms", [UI_MENU_OV_PER_FRAME] = "每影格 %.1f",
    [UI_MENU_OV_WINDOW] = "視窗", [UI_MENU_OV_OUTPUT] = "遊戲畫面", [UI_MENU_OV_SCENE] = "3D 場景",
    [UI_MENU_OV_SCALING] = "縮放", [UI_MENU_OV_LIMIT] = "幀率限制", [UI_MENU_OV_PRESENT] = "顯示方式",
    [UI_MENU_OV_GAME_TIMING] = "遊戲計時",
    [UI_MENU_OV_FMT_SIZE] = "%ux%u", [UI_MENU_OV_FMT_SCENE] = "%ux%u, %.0f%%",
    [UI_MENU_OV_FMT_UPSCALE] = "%ux%u -> %ux%u",
    [UI_MENU_OV_NO_UPSCALER] = "無放大",
    [UI_MENU_OV_FMT_SHARP] = "%s，銳利度 %d%%", [UI_MENU_OV_SCALE_NONE] = "無 (1:1)",
    [UI_MENU_OV_SCALE_BILINEAR] = "雙線性",
};

// Korean menu text.
static const char *const text_ko[UI_TEXT_COUNT] = {
    [UI_MENU_SPLASH_STARTING] = "시작하는 중", [UI_MENU_SPLASH_SHADERS] = "셰이더 준비 중",
    [UI_MENU_SPLASH_PIPELINES] = "파이프라인 빌드 중", [UI_MENU_SPLASH_GAME] = "게임 시작 중",
    [UI_MENU_SPLASH_COUNT_SHADERS] = "셰이더 %s / %s", [UI_MENU_SPLASH_COUNT_PIPELINES] = "파이프라인 %s / %s",
    [UI_MENU_SPLASH_LEFT_SECONDS] = "이 단계까지 약 %d초 남음",
    [UI_MENU_SPLASH_LEFT_MINUTES] = "이 단계까지 약 %d분 남음",
    [UI_MENU_SPLASH_VERSION] = "v%s  \xc2\xb7  게임 %s",
    [UI_MENU_SPLASH_TIP_FULLSCREEN] = "F11 키로 창 모드와 전체 화면을 전환할 수 있어요.",
    [UI_MENU_SPLASH_TIP_SETTINGS] = "게임 중 F1 또는 Esc를 누르면 설정이 열려요. 게임패드의 Home 버튼도 같아요.",
    [UI_MENU_SPLASH_TIP_OVERLAY] = "게임 중 F10을 누르면 성능 오버레이가 표시돼요.",
    [UI_MENU_SPLASH_TIP_GRAPHICS] = "업스케일러와 HDR은 설정의 그래픽 탭에 있어요.",
    [UI_MENU_SPLASH_TIP_FRAME_RATE] = "프레임 레이트 제한과 프레임 생성은 설정의 화면 탭에 있어요.",
    [UI_MENU_SPLASH_TIP_REMAP] = "버튼과 키는 설정의 조작 탭에서 바꿀 수 있어요.",
    [UI_MENU_SPLASH_TIP_KEPT] = "지금 준비한 내용은 저장되어 다음 시작이 더 빨라져요.",
    [UI_MENU_SPLASH_TIP_TABS] = "설정에서는 Q와 E로 탭을 전환할 수 있어요.",
    [UI_MENU_PAD_DEVICE] = "컨트롤러 장치", [UI_MENU_PAD_DEVICE_AUTO_FMT] = "자동: %s",
    [UI_MENU_PAD_DEVICE_DESC] = "사용할 컨트롤러를 선택해요. 변경 사항은 바로 적용돼요.\n\n"
        "협동 플레이가 꺼져 있으면 새로 연결한 컨트롤러가 1P를 이어받을 수 있어요. 사용 중인 컨트롤러의 연결이 끊어지면 연결된 다른 컨트롤러가 이어받아요.\n\n"
        "직접 선택한 항목은 바로 적용돼요. 1인 플레이와 협동 플레이는 1P 지정을 따로 저장해요. "
        "자동은 사용 가능한 컨트롤러로 시작해요.\n\n"
        "키보드와 마우스는 계속 사용할 수 있어요.",
    [UI_MENU_COOP] = "협동 플레이",
    [UI_MENU_COOP_DESC] = "켜짐: 연결된 두 번째 컨트롤러로 2P를 플레이할 수 있어요.\n\n"
        "꺼짐: 새로 연결한 컨트롤러가 1P를 이어받을 수 있어요. 이미 연결된 컨트롤러는 다시 연결하거나 컨트롤러 장치에서 선택하세요.",
    [UI_MENU_PAD2_DEVICE] = "2P 컨트롤러",
    [UI_MENU_PAD2_DEVICE_DESC] = "자동은 사용 가능한 컨트롤러를 사용해요. 직접 지정하면 다른 컨트롤러로 1P를 플레이할 수 있을 때 "
        "그 컨트롤러를 2P용으로 확보해요. 두 지정이 같은 컨트롤러면 1P가 우선이에요.",
    [UI_MENU_PAD2_NEEDS_COOP] = "협동 플레이 필요",
    [UI_MENU_PAD_SHORTCUTS] = "컨트롤러 단축키",
    [UI_MENU_PAD_SHORTCUTS_DESC] = "켜짐: +와 -를 함께 누르거나 Guide/Home을 누르면 설정이 열리고, L3 + R3로 성능 오버레이를 순서대로 전환해요.\n\n꺼짐: 컨트롤러 단축키가 없고 모든 버튼이 게임으로 전달돼요(자체 단축키가 이 버튼들을 쓰는 Steam Deck에서 유용해요). 키보드 F1로는 계속 설정을 열 수 있어요.",
    [UI_MENU_PAD_FULLSCREEN_HOLD] = "전체 화면 길게 누르기 단축키",
    [UI_MENU_PAD_FULLSCREEN_HOLD_DESC] = "꺼짐: +와 -를 함께 누르면 설정이 열리거나 닫혀요.\n\n켜짐: +와 -를 0.5초 동안 길게 누르면 대신 전체 화면이 전환돼요.\n\nGuide/Home과 키보드 F1은 어느 모드에서나 사용할 수 있어요.",
    [UI_MENU_SHORTCUT_SETTINGS_COMBO_DESC] = "표시된 +와 - 버튼을 함께 누르면 설정이 열리거나 닫혀요.\n\n이 단축키는 현재 버튼 설정을 따라요.\n\n키보드에서는 F1이에요.",
    [UI_MENU_SHORTCUTS] = "단축키",
    [UI_MENU_SHORTCUT_READONLY] = "읽기 전용 단축키",
    [UI_MENU_SHORTCUT_SETTINGS] = "설정 메뉴 열기",
    [UI_MENU_SHORTCUT_SETTINGS_DESC] = "Guide 또는 Home 버튼을 누르면 설정이 열리거나 닫혀요.\n\n키보드에서는 F1이에요.\n\n클라이언트나 운영 체제가 이 버튼을 게임에 전달해야 해요.",
    [UI_MENU_SHORTCUT_FULLSCREEN] = "전체 화면 전환",
    [UI_MENU_SHORTCUT_FULLSCREEN_DESC] = "표시된 두 버튼을 함께 0.5초 동안 길게 누르면 전체 화면이 전환돼요.\n\n다시 사용하려면 두 버튼을 모두 놓으세요.\n\n키보드에서는 F11이에요.",
    [UI_MENU_SHORTCUT_PERFORMANCE] = "성능 정보 전환",
    [UI_MENU_SHORTCUT_PERFORMANCE_DESC] = "스틱 누르기 버튼 두 개를 함께 누르면 성능 정보가 꺼짐, FPS, 전체, 상세 분석 순으로 바뀌어요.\n\n이 단축키는 현재 스틱 누르기 설정을 따라요.\n\n키보드에서는 F10이에요.",
    [UI_MENU_PAD_CONNECTED] = "연결됨",
    [UI_MENU_PAD_WAITING] = "계속하려면 컨트롤러를 연결하세요",
    [UI_MENU_PAD_NONE] = "연결된 컨트롤러 없음",
    [UI_MENU_PAD_SAVED] = "저장된 컨트롤러",
    SWKBD("문자 입력", "이름을 입력하세요", "말", "확인", "취소", "컨트롤러: A 확인, B 취소"),

    [UI_MENU_TITLE] = "설정",
    [UI_MENU_TAB_DISPLAY] = "화면", [UI_MENU_TAB_GRAPHICS] = "그래픽",
    [UI_MENU_TAB_GAME] = "게임", [UI_MENU_TAB_SOUND] = "사운드",
    [UI_MENU_TAB_CONTROLS] = "조작", [UI_MENU_TAB_MENU] = "메뉴", [UI_MENU_TAB_ADVANCED] = "고급",
    [UI_MENU_TAB_AMIIBO] = "amiibo",
    [UI_MENU_CONTINUE] = "계속하기", [UI_MENU_QUIT] = "게임 종료",
    [UI_MENU_ON] = "켜짐", [UI_MENU_OFF] = "꺼짐", [UI_MENU_AUTO] = "자동", [UI_MENU_IS_DEFAULT] = "기본값",
    [UI_MENU_AFTER_RESTART] = "다시 시작해야 해요", [UI_MENU_SET_BY_ENV] = "환경 변수로 고정됨",
    [UI_MENU_SAVE_FAILED] = "설정을 저장하지 못했어요",
    [UI_MENU_VERSION] = "DKB Recomp %s, 게임 %s",
    [UI_MENU_SUPPORT] = "프로젝트 후원하기: ko-fi.com/lucasblippng",

    [UI_MENU_FULLSCREEN] = "전체 화면", [UI_MENU_FULLSCREEN_DESC] = "게임이 화면을 가득 채워요. F11로 전환할 수 있어요.",
    [UI_MENU_WINDOW_MODE] = "창 모드",
    [UI_MENU_WINDOW_MODE_DESC] = "F11을 누르면 창 모드와 마지막으로 사용한 전체 화면 모드 사이를 전환해요.",
    [UI_MENU_WINDOW_MODE_WINDOWED] = "창 모드", [UI_MENU_WINDOW_MODE_BORDERLESS] = "테두리 없는 창",
    [UI_MENU_WINDOW_MODE_FULLSCREEN] = "전체 화면",
    [UI_MENU_WINDOW_SIZE] = "창 크기", [UI_MENU_WINDOW_SIZE_DESC] = "창 모드에서 데스크톱 창의 크기를 정해요.",
    [UI_MENU_WINDOW_SIZE_CUSTOM] = "사용자 지정",
    [UI_MENU_WINDOWED_ONLY] = "창 모드에서만 사용할 수 있어요",
    [UI_MENU_PRESENT] = "프레임 동기화", [UI_MENU_PRESENT_DESC] = "VSync는 화면이 갱신될 때까지 기다려요.\n"
                             "Mailbox는 지원되는 경우 갱신할 때마다 가장 최근에 완성된 프레임을 표시해요.\n"
                             "Immediate는 프레임이 준비되는 즉시 보내며 화면 찢어짐이 생길 수 있어요.",
    [UI_MENU_PRESENT_MAILBOX] = "Mailbox", [UI_MENU_PRESENT_VSYNC] = "VSync", [UI_MENU_PRESENT_IMMEDIATE] = "Immediate",
    [UI_MENU_PRESENT_IN_USE] = "사용 중: %s",
    [UI_MENU_FRAME_GEN] = "프레임 생성 (실험적)",
    [UI_MENU_FRAME_GEN_DESC] = "게임의 프레임 사이사이에 생성한 프레임을 표시해 움직임을 더 부드럽게 해요. 대신 입력 지연이 조금 늘어나요. "
                               "빠른 움직임이나 카메라 전환에서는 화면이 깨져 보일 수 있어요.\n\n"
                               "꺼짐: 게임의 프레임만 표시하며 지연이 늘지 않아요. 자동: 화면이 갱신될 때마다 한 프레임씩 표시하며, "
                               "게임 프레임보다 한 프레임 늦게 표시해요. 2x~8x: 게임 프레임 하나당 그만큼의 프레임을 만들되, 화면이 표시할 수 있는 만큼까지만 만들어요.\n\n"
                               "프레임 동기화가 Mailbox 또는 Immediate여야 해요. "
                               "끊김이 생긴 뒤나 게임의 다음 프레임이 이미 기다리고 있을 때는 생성 프레임을 건너뛰어요.",
    [UI_MENU_FRAME_GEN_2X] = "2x", [UI_MENU_FRAME_GEN_3X] = "3x", [UI_MENU_FRAME_GEN_4X] = "4x", [UI_MENU_FRAME_GEN_5X] = "5x",
    [UI_MENU_FRAME_GEN_6X] = "6x", [UI_MENU_FRAME_GEN_7X] = "7x", [UI_MENU_FRAME_GEN_8X] = "8x",
    [UI_MENU_FRAME_GEN_VSYNC] = "VSync 사용 시 비활성",
    [UI_MENU_FRAME_GEN_BY] = "프레임 생성 방식",
    [UI_MENU_FRAME_GEN_BY_DESC] = "내장은 화면만으로 프레임을 만들어요. AMD FSR 3.1은 장면의 깊이와 움직임, 옵티컬 플로도 함께 사용하므로 "
                                  "GPU 시간이 더 들어요. NVIDIA DLSS는 같은 정보를 DLSS 프레임 생성에 사용하며, "
                                  "RTX 40 시리즈 이상이 필요해요(NGX가 결정하며 Windows 전용이에요). "
                                  "둘 다 2x 프레임만 만들어요.\n\n"
                                  "둘 다 3D를 출력 크기보다 작게 그리는 시간적 업스케일러(DLSS, FSR 3.1 또는 FSR 4)가 필요해요. "
                                  "만들 수 없는 프레임은 내장 방식으로 만들어요.\n\n"
                                  "AMD FSR 4 (ML)는 AMD의 머신러닝 프레임 생성으로 프레임을 만들며, 직접 가진 AMD 라이브러리로 "
                                  "만든 팩이 필요해요(docs/dkb-framegen.md). 같은 업스케일러가 필요하고, "
                                  "처음 선택한 뒤에는 다시 시작해야 해요.",
    [UI_MENU_FRAME_GEN_BUILTIN] = "내장", [UI_MENU_FRAME_GEN_FSR3] = "AMD FSR 3.1", [UI_MENU_FRAME_GEN_FSR4] = "AMD FSR 4 (ML)",
    [UI_MENU_FRAME_GEN_DLSS] = "NVIDIA DLSS",
    [UI_MENU_FRAME_GEN_BY_NEEDS] = "3D가 출력 크기보다 작은 DLSS, FSR 3.1 또는 FSR 4가 필요해요",
    [UI_MENU_MIRROR_BUDGET] = "미러 메모리 한도",
    [UI_MENU_MIRROR_BUDGET_DESC] = "게임 메모리의 복사본(GPU 메모리 모드: 미러)이 함께 차지하는 비디오 메모리의 상한이에요. 용량이 작은 그래픽 카드에서 텍스처가 쓸 공간을 남겨 두기 위한 거예요. "
                                   "자동은 카드 용량의 4분의 1(최대 3 GiB)까지 허용하고, 4.5 GiB 이하인 카드에서는 8분의 1까지 허용해요. "
                                   "복사본을 만들지 못한 메모리는 GPU가 시스템 메모리에서 대신 읽어요. 8 GB 이하 카드에서 시간이 지나면 게임이 느려질 때 시도해 보세요.",
    [UI_MENU_MIRROR_BUDGET_NONE] = "제한 없음", [UI_MENU_FMT_MIB] = "%s MiB",
    [UI_MENU_LOD_BIAS] = "업스케일링 시 텍스처 디테일 (실험적)",
    [UI_MENU_LOD_BIAS_AMD] = "AMD 규칙",
    [UI_MENU_LOD_BIAS_DESC] = "FSR 3.1, FSR 4 또는 DLSS를 쓰고 3D 장면 해상도가 전체가 아니면, 텍스처가 작은 화면 기준으로 선택되어 업스케일 후에도 흐릿하게 보여요.\n\n"
                              "꺼짐: 게임 자체의 텍스처 디테일이에요. 자동: 업스케일된 크기 기준으로 텍스처를 선택해 표면과 그 위의 글자가 더 선명해지지만, "
                              "가는 무늬가 더 일렁일 수 있어요. AMD 규칙: AMD의 FSR 문서에서 권장하는 대로 자동보다 한 단계 더 선명하며, "
                              "가는 무늬가 더 많이 일렁일 수 있어요. 게임 자체 업스케일러에서는 효과가 없어요.\n\n다시 시작하면 적용돼요.",
    [UI_MENU_GPU] = "그래픽 카드", [UI_MENU_GPU_DESC] = "게임을 실행할 그래픽 카드를 선택해요. 특정 카드를 써야 하는 경우가 아니면 자동으로 두세요.",
    [UI_MENU_GPU_AUTO] = "자동",
    [UI_MENU_PERF_OVERLAY] = "성능 오버레이",
    [UI_MENU_PERF_OVERLAY_DESC] = "오른쪽 위에 FPS를 표시해요. 카운터는 배경 없이 큰 숫자로 표시해요. 전체는 프레임 시간 그래프와 하드웨어 통계도 표시해요. "
                                  "상세 분석은 그래프의 각 프레임을 게임 자체 작업, GPU 프레임 준비, "
                                  "대기 대상별 대기 시간, 프레임 레이트 제한으로 나누어 보여 줘요. F10을 누르면 모드가 순서대로 바뀌어요.",
    [UI_MENU_PERF_OFF] = "꺼짐", [UI_MENU_PERF_FPS] = "FPS", [UI_MENU_PERF_FULL] = "전체", [UI_MENU_PERF_BREAKDOWN] = "상세 분석",
    [UI_MENU_PERF_COUNTER] = "카운터",
    // printf format of the overlay line in FPS mode: the frame rate
    [UI_PERF_LINE_FPS] = "%.0f fps",
    [UI_PERF_LINE_FPS_FG] = "%.0f fps (%.0f) FG",
    // the small label beside the number in Counter mode
    [UI_PERF_FPS_LABEL] = "FPS",
    [UI_MENU_RESOLUTION_GROUP] = "해상도",
    [UI_MENU_DISPLAY_OUTPUT] = "화면 출력",
    [UI_MENU_RENDER_OPTIONS] = "렌더링 옵션",
    [UI_MENU_OUTPUT_RES] = "렌더링 해상도",
    [UI_MENU_ULTRAWIDE] = "울트라와이드",
    [UI_MENU_ENABLE_ULTRAWIDE] = "울트라와이드 사용",
    [UI_MENU_ULTRAWIDE_DESC] = "21:9와 32:9 모니터에 맞게 게임 화면을 넓혀요.",
    [UI_MENU_WIDE_RES] = "렌더링 해상도",
    [UI_MENU_WIDE_RES_DESC] = "모니터에 맞게 확대·축소하기 전 게임 화면의 해상도를 정해요. "
                             "해상도가 높을수록 선명해 보일 수 있지만 GPU 성능과 비디오 메모리를 더 많이 써요.\n\n"
                             "21:9와 32:9 옵션을 쓰려면 울트라와이드를 켜세요.",
    [UI_MENU_HUD_POSITION] = "HUD 위치",
    [UI_MENU_HUD_POSITION_DESC] = "모서리 표시를 화면 가장자리 가까이에 두거나, 가운데 16:9 영역 안에 두어요. "
                                 "메뉴와 조준 표시는 가운데에 유지돼요.",
    [UI_MENU_HUD_EDGES] = "화면 가장자리", [UI_MENU_HUD_CENTERED] = "가운데 (16:9)",
    [UI_MENU_WIDE_DISABLED] = "먼저 울트라와이드를 켜세요",
    [UI_MENU_OUTPUT_RES_DESC] = "게임이 화면과 인터페이스를 그리는 크기예요. 1920 x 1080을 넘으면 게임에 "
                                "비디오 메모리와 GPU 시간이 더 필요해요. 더 넓은 크기(21:9)는 카메라 시야를 넓히고 "
                                "HUD를 화면 모서리로 옮겨요. 더 높은 크기(16:10, Steam Deck)는 HUD를 위쪽과 "
                                "아래쪽 가장자리로 옮겨요.",
    [UI_MENU_RENDER_SCALE] = "3D 렌더링 배율",
    [UI_MENU_RENDER_SCALE_DESC] = "게임 해상도에 대한 3D 장면의 크기예요. 게임의 FSR이 그 크기로 확대해요. "
                                  "100 %를 넘으면 들쭉날쭉한 가장자리가 부드러워지지만(슈퍼샘플링) GPU 부담이 커요.",
    [UI_MENU_RENDER_SCALE_GAME] = "게임 (83 %)",
    [UI_MENU_SCENE_RES] = "3D 장면 해상도",
    [UI_MENU_SCENE_RES_DESC] = "자동은 게임이 부하에 따라 3D 장면의 크기를 조절하게 하며, 보통 렌더링 해상도의 가로세로 각각 "
                               "3분의 2로 그린 뒤 확대해요. 전체는 3D 장면을 렌더링 해상도 그대로 그려요. "
                               "더 선명하지만 GPU 부담이 커지고, 업스케일러와 DLSS는 사용되지 않아요. 다음 시작 때 적용돼요.",
    [UI_MENU_SCENE_RES_AUTO] = "자동 (게임)", [UI_MENU_SCENE_RES_FULL] = "전체",
    [UI_MENU_UPSCALER] = "업스케일링 방식",
    [UI_MENU_UPSCALER_DESC] = "게임의 3D 장면을 확대하는 방식이에요. 게임 자체는 게임의 업스케일러를 그대로 써요. NVIDIA DLSS(Windows 또는 Linux 빌드, RTX GPU, "
                              "게임 옆에 모델 파일 필요: nvngx_dlss.dll, Linux에서는 libnvidia-ngx-dlss.so.<version>), AMD FSR 3.1, AMD FSR 4, Intel XeSS(dkb.exe 옆의 libxess.dll)는 이를 대체해요. DLSS는 다음 시작 때 적용돼요. "
                              "완성된 화면을 창에 맞추는 방식은 창 크기 조절 필터가 정해요.",
    [UI_MENU_UPSCALER_GAME] = "게임 자체", [UI_MENU_UPSCALER_DLSS] = "NVIDIA DLSS",
    [UI_MENU_UPSCALER_FSR3] = "AMD FSR 3.1", [UI_MENU_UPSCALER_FSR4] = "AMD FSR 4", [UI_MENU_UPSCALER_XESS] = "Intel XeSS",
    [UI_MENU_DLSS_NOT_IN_BUILD] = "DLSS는 Windows 또는 Linux 빌드가 필요해요",
    [UI_MENU_PRESET] = "성능 프리셋",
    [UI_MENU_PRESET_DESC] = "PC 사양 등급에 맞춰 렌더링 해상도, 업스케일러, 텍스처 압축, 프레임 생성을 정해요. "
                            "권장은 GPU 메모리, RAM, 프로세서 수를 보고 등급을 골라요. "
                            "직접 설정한 옵션은 프리셋보다 우선해요. 다음 시작 때 적용돼요.",
    [UI_MENU_PRESET_CUSTOM] = "사용자 지정", [UI_MENU_PRESET_RECOMMENDED] = "권장", [UI_MENU_PRESET_MINIMUM] = "1 최소",
    [UI_MENU_PRESET_LOW] = "2 낮음", [UI_MENU_PRESET_MEDIUM] = "3 보통", [UI_MENU_PRESET_HIGH] = "4 높음",
    [UI_MENU_PRESET_ULTRA] = "5 울트라",
    [UI_MENU_PRESET_DECK_ACTIVE] = "휴대용 프로필 사용 중",
    [UI_MENU_PRESET_DECK_DESC] = "휴대용 프로필(device_profile)이 자체 기본값을 적용해요. 개별 설정은 바꿀 수 있어요. "
                                 "성능 프리셋을 쓰려면 device_profile을 desktop으로 설정하고 다시 시작하세요.",
    [UI_MENU_DLSS_MODE] = "업스케일러 품질 모드",
    [UI_MENU_DLSS_MODE_DESC] = "DLSS, FSR 3.1 또는 FSR 4가 3D 장면을 얼마나 확대할지 정해요. DLAA는 출력 크기로 그리고, "
                               "울트라 성능은 그 3분의 1 크기로 그려요. 3D 장면 해상도가 자동일 때 사용돼요. 다음 시작 때 적용돼요.",
    [UI_MENU_DLSS_MODE_DLAA] = "DLAA (네이티브)", [UI_MENU_DLSS_MODE_QUALITY] = "품질",
    [UI_MENU_DLSS_MODE_BALANCED] = "균형", [UI_MENU_DLSS_MODE_PERFORMANCE] = "성능",
    [UI_MENU_DLSS_MODE_ULTRA_PERF] = "울트라 성능",
    [UI_MENU_DLSS_PRESET] = "DLSS 모델",
    [UI_MENU_DLSS_PRESET_DESC] = "업스케일에 쓸 DLSS 모델이에요. 자동은 트랜스포머 모델 K를 쓰고, 울트라 성능에서는 L을 써요. J와 K는 DLSS 4의 트랜스포머 모델, L과 M은 DLSS 4.5의 모델이에요. M은 더 선명하지만 GPU 시간이 K의 약 세 배 들어요. 다음 업스케일부터 적용돼요.",
    [UI_MENU_DLSS_PRE_TONEMAP] = "DLSS 톤매핑 전 처리",
    [UI_MENU_DLSS_PRE_TONEMAP_DESC] = "블룸, 글로우, 색 보정 전의 원본 3D 조명을 업스케일한 뒤, 그 효과들을 전체 화면 해상도에서 깔끔하게 적용해요. "
                                      "SDR과 HDR 모두에서 하이라이트 일렁임, 반짝임, 어두운 후광이 줄어들지만 GPU와 VRAM을 조금 더 써요.",
    [UI_MENU_DLSS_PRE_TONEMAP_DOF] = "배경 흐림 (DoF)",
    [UI_MENU_DLSS_PRE_TONEMAP_DOF_DESC] = "DLSS 톤매핑 전 처리가 켜져 있을 때, 게임의 일반 배경 흐림 효과를 언제 적용할지 정해요. "
                                          "DLSS 전은 게임의 순서를 유지하며 앞쪽 물체의 가장자리가 더 부드러워요. DLSS 후는 3D 세계를 먼저 선명하게 만든 뒤 전체 해상도에서 배경을 흐려요.",
    [UI_MENU_DLSS_PRE_TONEMAP_DOF_PRE] = "DLSS 전",
    [UI_MENU_DLSS_PRE_TONEMAP_DOF_POST] = "DLSS 후",
    [UI_MENU_FILTER] = "창 크기 조절 필터",
    [UI_MENU_FILTER_DESC] = "업스케일링 방식과 관계없이 완성된 화면을 창에 맞게 조절하는 방식이에요. 기본값인 AMD FSR 1은 "
                            "창이 화면보다 클 때 이전과 같이 AMD의 에지 적응형 업스케일러로 확대해요. "
                            "선형이 가장 단순하고 부드러워요. Catmull-Rom과 Lanczos는 가장자리를 더 선명하게 유지하며, Lanczos가 가장 선명해요. "
                            "이 세 가지는 어떤 창 크기에서든 선명도로 화면을 날카롭게 만들 수 있고, 게임 자체의 HDR 화면도 조절해요. "
                            "화면보다 작은 창에서는 창의 각 픽셀이 덮는 픽셀들을 기준으로 필터링해요.",
    [UI_MENU_FILTER_LINEAR] = "선형", [UI_MENU_FILTER_CATMULL_ROM] = "Catmull-Rom", [UI_MENU_FILTER_LANCZOS] = "Lanczos",
    [UI_MENU_FILTER_FSR1] = "AMD FSR 1",
    [UI_MENU_FILTER_SHARPNESS_ONLY] = "창 = 출력: 선명도에만 영향을 줘요",
    [UI_MENU_ASPECT] = "화면 비율 조절",
    [UI_MENU_ASPECT_DESC] = "기본값은 게임의 화면 비율을 유지하고 필요하면 검은 여백을 넣어요.\n"
                            "채우기는 창이나 화면 전체를 사용해요. 비율이 다를 때만 화면이 늘어나요.",
    [UI_MENU_ASPECT_FIT] = "기본값", [UI_MENU_ASPECT_STRETCH] = "채우기",
    [UI_MENU_FOV] = "시야각",
    [UI_MENU_FOV_DESC] = "카메라 시야를 원래 각도에 대한 백분율로 조절해요. 100%는 게임의 기본 시야예요.",
    [UI_MENU_SHARPNESS] = "선명도",
    [UI_MENU_SHARPNESS_DESC] = "완성된 화면을 창에 맞게 조절할 때 날카롭게 만들어요. AMD FSR 1에서는 확대할 때, "
                               "선형, Catmull-Rom, Lanczos에서는 출력 크기를 포함한 모든 창 크기에서 적용돼요. 0이면 꺼져요. "
                               "너무 높으면 가장자리에 후광이 보여요.",
    [UI_MENU_SHARPNESS_NO_EFFECT] = "이 조절 필터에서는 효과가 없어요. 다른 필터를 선택하세요",
    [UI_MENU_NO_UPSCALING] = "게임 화면이 더 작아야 해요",
    [UI_MENU_SMAA] = "안티앨리어싱",
    [UI_MENU_SMAA_DESC] = "게임 화면과 HUD의 들쭉날쭉한 가장자리를 부드럽게 해요. 높은 설정일수록 GPU 시간을 더 쓰며, FXAA가 가장 가볍고 가장 부드러워요.",
    [UI_MENU_SMAA_LOW] = "낮음", [UI_MENU_SMAA_MEDIUM] = "보통", [UI_MENU_SMAA_HIGH] = "높음", [UI_MENU_SMAA_FXAA] = "FXAA (가장 빠름)",
    [UI_MENU_AO] = "앰비언트 오클루전",
    [UI_MENU_AO_DESC] = "장면의 깊이를 바탕으로 모서리, 물체 아래, 홈에 은은한 접촉 그림자를 만들어요. 보통은 절반 해상도로 처리하고, 높음은 GPU 시간이 더 들어요.",
    [UI_MENU_DRAW_DISTANCE] = "장식물 표시 거리",
    [UI_MENU_DRAW_DISTANCE_DESC] = "풀, 잡초, 꽃, 작은 바위를 얼마나 멀리까지 그릴지 정해요. 낮출수록 CPU와 GPU 부담이 줄지만(거리를 절반으로 하면 그리기가 약 40퍼센트 줄어요) 장식물이 더 가까이에서 나타나요. 높이면 더 멀리까지 보여요.\n\n다시 시작하면 적용돼요.",
    [UI_MENU_SHADOW_HIGH] = "고해상도 그림자",
    [UI_MENU_SHADOW_HIGH_DESC] = "태양의 그림자를 가로세로 두 배(디테일 네 배)인 섀도 맵에 그려요. 그림자 가장자리가 더 선명하고 일렁임이 줄어들며, GPU 시간을 조금, 비디오 메모리를 약 50 MB 더 써요.\n\n다시 시작하면 적용돼요.",
    [UI_MENU_SHADOW_FAR] = "먼 그림자",
    [UI_MENU_SHADOW_FAR_DESC] = "태양 섀도 맵이 덮는 거리를 350미터에서 700미터로 두 배 늘려요. 같은 섀도 맵이 두 배 거리를 덮으므로 40미터 너머의 그림자는 더 흐려져요. 고해상도 그림자와 함께 쓰세요.\n\n다시 시작하면 적용돼요.",
    [UI_MENU_HUD_MINIMAL] = "최소 HUD",
    [UI_MENU_HUD_MINIMAL_DESC] = "카운터(골드, 칩, 아이템, 귀환 풍선, 생명 병)를 숨기고 하트, 목표, 안내 표시는 남겨요. 화면이 덜 복잡해지고 OLED와 플라즈마 화면의 번인 위험도 줄어요.\n\n다시 시작하면 적용돼요.",
    [UI_MENU_HUD_COUNTERS] = "HUD 카운터",
    [UI_MENU_HUD_COUNTERS_DESC] = "동적은 카운터(골드, 칩, 아이템, 귀환 풍선, 생명 병과 아드레날린 병, 대포 통)를 평소에는 흐려지게 하다가 숫자가 바뀌면 4초 동안 다시 표시해요. 숨김은 계속 숨겨요.\n\n바로 적용돼요.",
    [UI_MENU_HUD_OBJECTIVE] = "HUD 목표",
    [UI_MENU_HUD_OBJECTIVE_DESC] = "동적은 목표 줄을 평소에는 흐려지게 하다가 글이 바뀌면 8초 동안 다시 표시해요. 숨김은 계속 숨겨요.\n\n바로 적용돼요.",
    [UI_MENU_HUD_HEARTS] = "HUD 하트",
    [UI_MENU_HUD_HEARTS_DESC] = "동적은 하트를 평소에는 흐려지게 하다가 피해를 입으면 4초 동안, 체력이 낮은 동안에는 계속 표시해요. 숨김은 계속 숨겨요.\n\n바로 적용돼요.",
    [UI_MENU_HUD_SHOWN] = "표시",
    [UI_MENU_HUD_DYNAMIC] = "동적",
    [UI_MENU_HUD_HIDDEN] = "숨김",
    [UI_MENU_CRT] = "CRT 필터",
    [UI_MENU_CRT_DESC] = "게임 HUD를 포함한 완성된 화면을 CRT 화면처럼 보이게 해요. 이 메뉴와 오버레이는 그대로 깔끔하게 표시돼요. "
                         "바로 적용돼요.\n\n"
                         "꺼짐: 추가 패스와 추가 메모리가 없어요. Lottes 어퍼처 그릴: Timothy Lottes의 crt-lottes로, 평평한 어퍼처 그릴이에요"
                         "(PVM 같은 느낌이며 보정된 모델은 아니에요). Lottes 일반 TV: 같은 셰이더에 곡면, 섀도 마스크, 빔 "
                         "블룸을 더했어요. Hyllian Fast: Hyllian의 crt-hyllian-fast로, 주사선과 마젠타·녹색 마스크예요. zfast CRT: Greg Hogan의 "
                         "zfast로, 더 부드러운 주사선과 단색 어퍼처 마스크예요.\n\n"
                         "이 필터들은 SDR용이에요. 게임 자체 HDR에서는 건너뛰지만 선택은 유지돼요.",
    [UI_MENU_CRT_LOTTES_GRILLE] = "Lottes 어퍼처 그릴", [UI_MENU_CRT_LOTTES_TV] = "Lottes 일반 TV",
    [UI_MENU_CRT_HYLLIAN] = "Hyllian Fast", [UI_MENU_CRT_ZFAST] = "zfast CRT",
    [UI_MENU_CRT_NATIVE_HDR] = "게임 자체 HDR에서는 건너뜀",
    [UI_MENU_CRT_LINES] = "CRT 라인 수",
    [UI_MENU_CRT_LINES_DESC] = "렌더링 해상도가 아니라 화면이 그려지는 가상 CRT 화면의 라인 수예요. 최대 창 높이의 "
                               "절반이며, 가로는 화면 비율을 따라가요. 창 높이가 라인 수의 정수 배가 아니면 "
                               "모아레가 보일 수 있어요.",
    [UI_MENU_CRT_LINES_240] = "240", [UI_MENU_CRT_LINES_480] = "480", [UI_MENU_CRT_LINES_720] = "720",
    [UI_MENU_COLOR] = "색상",
    [UI_MENU_COLOR_PRESET] = "색상 프로필",
    [UI_MENU_COLOR_PRESET_DESC] = "게임 기본값은 원래 색상을 사용해요.\n선명함(OLED)은 대비와 색을 높여요.\n"
                                  "선명도 향상은 화면을 조금 더 밝고 생생하게 만들어요.\n\n"
                                  "슬라이더를 하나라도 조절하면 프로필이 사용자 지정으로 바뀌어요.",
    [UI_MENU_COLOR_DEFAULT] = "게임 기본값", [UI_MENU_COLOR_VIVID] = "선명함 (OLED)", [UI_MENU_COLOR_CLARITY] = "선명도 향상",
    [UI_MENU_COLOR_CUSTOM] = "사용자 지정",
    [UI_MENU_COLOR_BRIGHTNESS] = "밝기", [UI_MENU_COLOR_BRIGHTNESS_DESC] = "화면을 더 밝게 또는 어둡게 해요. 기본값은 0%예요.",
    [UI_MENU_COLOR_CONTRAST] = "대비",
    [UI_MENU_COLOR_CONTRAST_DESC] = "값이 높을수록 어두운 곳은 더 어둡게, 밝은 곳은 더 밝게 보여요. 기본값은 100%예요.",
    [UI_MENU_COLOR_SATURATION] = "채도",
    [UI_MENU_COLOR_SATURATION_DESC] = "값이 높을수록 색이 더 생생해져요. 기본값은 100%예요.",
    [UI_MENU_COLOR_GAMMA] = "감마",
    [UI_MENU_COLOR_GAMMA_DESC] = "1.00보다 낮으면 어두운 곳과 중간 톤이 밝아지고, 1.00보다 높으면 어두워져요.",
    [UI_MENU_HDR_GROUP] = "HDR (실험적)",
    [UI_MENU_HDR] = "HDR 출력",
    [UI_MENU_HDR_DESC] = "HDR 디스플레이에서 게임의 SDR 화면 속 밝은 부분을 더 밝게 해요.\n\n"
                         "먼저 시스템 디스플레이 설정에서 HDR을 켜세요.",
    [UI_MENU_HDR_NATIVE] = "게임 자체 HDR",
    [UI_MENU_HDR_NATIVE_DESC] = "업데이트 3.2.0의 게임 자체 HDR을 사용해요. 하이라이트는 최대 밝기 설정을 따르며 최대 1400 니트까지예요. "
                                "이 모드에서는 FSR 1, SMAA, 색상 조정을 사용할 수 없어요.",
    [UI_MENU_HDR_PEAK] = "최대 밝기",
    [UI_MENU_HDR_PEAK_DESC] = "가장 밝은 하이라이트를 모니터의 최대 밝기(니트)에 맞춰요.",
    [UI_MENU_HDR_GAME] = "게임 밝기",
    [UI_MENU_HDR_GAME_DESC] = "게임과 HUD에서 일반적인 흰색의 밝기를 정해요. 화면이 너무 어두워 보이면 높이세요.",
    [UI_MENU_HDR_UI] = "설정 메뉴 밝기",
    [UI_MENU_HDR_UI_DESC] = "이 설정 메뉴에서 흰색의 밝기를 정해요. 게임 HUD는 게임 밝기를 따라요.",

    [UI_MENU_FRAME_RATE_GROUP] = "프레임 레이트",
    [UI_MENU_FPS_LIMIT] = "프레임 레이트 제한",
    [UI_MENU_DKB_FPS_LIMIT_DESC] = "게임의 프레임 레이트 상한을 정해요. 모니터 주사율은 현재 디스플레이의 주사율을 사용해요.",
    [UI_MENU_FPS_LIMIT_DESC] = "게임이 초당 그리는 최대 프레임 수예요. 60 초과는 실험적이며 게임 속도가 "
                               "시계를 따르도록 해야 해요. 무제한은 실험적이에요.",
    [UI_MENU_FPS_30] = "30 FPS", [UI_MENU_FPS_40] = "40 FPS", [UI_MENU_FPS_45] = "45 FPS",
    [UI_MENU_FPS_60] = "60 FPS", [UI_MENU_FPS_90] = "90 FPS", [UI_MENU_FPS_120] = "120 FPS", [UI_MENU_FPS_144] = "144 FPS",
    // the monitor's refresh rate; printf format with the rate in Hz when it is known
    [UI_MENU_FPS_DISPLAY] = "모니터 주사율", [UI_MENU_FPS_DISPLAY_HZ] = "모니터 주사율 (%.0f Hz)",
    // the monitor's rate divided evenly (frame_rate.c match_hz); printf format with that frame rate when it is known
    [UI_MENU_FPS_MATCH] = "모니터에 맞춤", [UI_MENU_FPS_MATCH_HZ] = "모니터에 맞춤 (%.0f FPS)",
    [UI_MENU_FPS_UNLIMITED] = "무제한",
    [UI_MENU_FPS_NEEDS_REALTIME] = "\"더 높은 프레임 레이트 허용\"을 켜고 다시 시작하세요",
    [UI_MENU_REALTIME] = "게임 속도가 시계를 따름",
    [UI_MENU_REALTIME_DESC] = "게임을 실제 시간에 맞춰 진행해서, 느린 프레임이 있어도 게임이 느려지지 않아요.",
    [UI_MENU_DKB_REALTIME] = "더 높은 프레임 레이트 허용",
    [UI_MENU_DKB_REALTIME_DESC] = "60 FPS를 넘는 값을 포함해 프레임 레이트 제한 설정을 열어요. "
                                "FPS가 바뀌면 게임 타이밍도 맞춰져요. 이 모드는 실험적이에요.",
    [UI_MENU_ANTILAG] = "AMD Anti-Lag 2 (실험적)",
    [UI_MENU_ANTILAG_DESC] = "AMD GPU용이에요. 각 프레임을 가능한 한 늦게 시작해서 입력 지연을 줄여요. 드라이버가 "
                             "지원하는 경우에만 표시돼요.",
    [UI_MENU_REFLEX] = "NVIDIA Reflex",
    [UI_MENU_REFLEX_DESC] = "NVIDIA GPU용이에요. 각 프레임을 가능한 한 늦게 시작해서 입력 지연을 줄여요. 프레임 "
                            "생성과는 함께 쓰지 않아요. 드라이버가 지원하는 경우에만 표시돼요.",
    [UI_MENU_REFLEX2] = "NVIDIA Reflex 2 (Frame Warp)",
    [UI_MENU_REFLEX2_DESC] = "NVIDIA GPU용 (nvngx_latewarp.dll): 화면에 표시하기 직전에 최신 마우스 회전에 맞춰 각 프레임을 보정해요. Reflex 1과 함께 쓸 수 없고, 프레임 생성 중에는 쓰지 않아요.",
    [UI_MENU_REFLEX_ON] = "켜짐", [UI_MENU_REFLEX_BOOST] = "켜짐 + Boost",
    [UI_MENU_CLOTH_REALTIME] = "천을 시계에 맞춤",
    [UI_MENU_CLOTH_REALTIME_DESC] = "천과 머리카락도 실제 시간에 맞춰 움직여요.",
    [UI_MENU_HIGHFPS_FIX] = "높은 프레임 레이트 수정",
    [UI_MENU_HIGHFPS_FIX_DESC] = "초당 30프레임을 넘으면 이상하게 움직이는 물리 현상과, 60을 넘으면 투명하거나 보이지 않게 남는 오브젝트를 바로잡아요.",
    [UI_MENU_GAME_LANG] = "게임 언어", [UI_MENU_GAME_LANG_DESC] = "게임의 글과 음성에 쓰는 언어예요.",
    [UI_MENU_GAME_LANG_AUTO] = "자동",
    [UI_MENU_OPERATION_MODE] = "본체 모드",
    [UI_MENU_OPERATION_MODE_DESC] = "게임이 사용할 Switch 모드를 선택해요. TV 모드는 TV용 프로필이고, 휴대 모드는 휴대용 프로필을 사용해요.",
    [UI_MENU_MODE_DOCKED] = "TV 모드", [UI_MENU_MODE_HANDHELD] = "휴대 모드",
    [UI_MENU_ASSUME_FOCUS] = "백그라운드에서 계속 실행",
    [UI_MENU_ASSUME_FOCUS_DESC] = "다른 창을 사용하는 동안에도 게임을 계속 실행해요. 끄면 다른 창으로 전환할 때 일시 정지돼요.\n\n"
                                  "로딩 중에 일시 정지하면 로딩이 끝나지 않을 수 있어요.",

    [UI_MENU_AMIIBO_FOLDER] = "amiibo 폴더",
    [UI_MENU_AMIIBO_FOLDER_DESC] = "아래 목록에 표시할 amiibo 폴더의 하위 폴더예요.",
    [UI_MENU_AMIIBO_TOP] = "최상위 폴더",
    [UI_MENU_AMIIBO] = "리더에 대는 amiibo",
    [UI_MENU_AMIIBO_DESC] = "게임이 amiibo를 스캔하라고 할 때 찾는 amiibo예요. 선택한 뒤 게임의 amiibo "
                            "옵션을 쓰거나 amiibo를 요구하는 캐릭터에게 말을 걸어 보세요. 게임이 확인할 때마다 스캔돼요.\n\n"
                            "없음: 게임에는 NFC 리더가 없다고 알려요.",
    [UI_MENU_AMIIBO_NONE] = "없음",
    [UI_MENU_AMIIBO_EMPTY] = "amiibo 파일이 아직 없어요. 아래의 amiibo 폴더를 열고 직접 만든 태그 덤프(.bin 또는 "
                             "Flipper .nfc)를 넣으세요. 하위 폴더에 넣어도 돼요. 몇 초 안에 여기에 표시돼요.",
    [UI_MENU_AMIIBO_OPEN] = "amiibo 파일",
    [UI_MENU_AMIIBO_OPEN_DO] = "폴더 열기",
    [UI_MENU_AMIIBO_OPEN_DESC] = "amiibo 파일을 읽어 오는 폴더를 열어서 파일을 추가하거나 삭제할 수 있어요. "
                                 "설치 프로그램의 홈 화면에서도 파일이나 폴더 전체를 복사해 넣을 수 있어요.\n\n"
                                 "dkb.ini의 amiibo_dir로 다른 폴더를 지정할 수 있어요.",

    [UI_MENU_VOLUME] = "음량", [UI_MENU_VOLUME_DESC] = "게임 전체 음량을 조절해요. 0%로 하면 게임이 음소거돼요.", [UI_MENU_MUSIC_VOLUME] = "음악 음량", [UI_MENU_MUSIC_VOLUME_DESC] = "위의 음량 안에서 음악만 조절해요. 0이면 음악이 꺼지고 효과음과 음성은 그대로예요.",
    [UI_MENU_AUDIO_CHANNELS] = "오디오 출력",
    [UI_MENU_AUDIO_CHANNELS_DESC] = "스테레오 또는 5.1 서라운드를 선택해요. 자동은 기본 오디오 장치가 6채널 이상을 지원하면 5.1을 사용해요.",
    [UI_MENU_CHANNELS_AUTO] = "자동", [UI_MENU_CHANNELS_STEREO] = "스테레오", [UI_MENU_CHANNELS_51] = "5.1 서라운드",

    [UI_MENU_CONTROLLER] = "컨트롤러", [UI_MENU_MOUSE_KEYBOARD] = "마우스 및 키보드",
    [UI_MENU_MOTION] = "모션 컨트롤", [UI_MENU_MOTION_DESC] = "컨트롤러의 자이로스코프로 조준해요.",
    [UI_MENU_GYRO_CALIBRATION] = "자이로 편차 보정",
    [UI_MENU_GYRO_CALIBRATION_DESC] = "아래 보정 항목으로 측정한 컨트롤러의 정지 상태 편차를 빼요. "
                                      "이 설정을 꺼도 측정값은 저장된 채로 남아요.",
    [UI_MENU_GYRO_CALIBRATE] = "자이로 보정",
    [UI_MENU_GYRO_CALIBRATE_DESC] = "자이로스코프의 정지 상태 편차를 측정해서 제거해요. 컨트롤러를 내려놓거나 "
                                    "2초 동안 움직이지 않게 잡고 계세요.",
    [UI_MENU_GYRO_CALIBRATE_WAIT] = "보정하는 중...",
    [UI_MENU_GYRO_CALIBRATED] = "%s, 보정됨",
    [UI_MENU_GYRO_CALIBRATE_FAILED] = "보정하지 못했어요",
    [UI_MENU_GYRO_CALIBRATE_MOVED] = "컨트롤러가 움직였어요. 가만히 잡고 다시 시도하세요",
    [UI_MENU_GYRO_AUTO_BIAS] = "정지 중 자이로 편차 학습",
    [UI_MENU_GYRO_AUTO_BIAS_DESC] = "컨트롤러가 탁자 위에 가만히 놓여 있을 때마다 자이로에 남은 편차를 "
                                    "학습해서 빼요. 보정한 뒤에도 조준이 천천히 흘러가는 경우에 쓰세요. "
                                    "손에 든 컨트롤러에서는 학습하지 않아요. 실험적 기능이에요.",
    [UI_MENU_RUMBLE_STRENGTH] = "진동 세기",
    [UI_MENU_RUMBLE_STRENGTH_DESC] = "컨트롤러가 진동하는 세기예요.",
    [UI_MENU_RUMBLE_CURVE] = "진동 곡선",
    [UI_MENU_RUMBLE_CURVE_DESC] = "값을 낮추면 약한 진동도 더 잘 느껴져요.",
    [UI_MENU_RUMBLE_TRIGGERS] = "트리거 진동 (Xbox)",
    [UI_MENU_RUMBLE_TRIGGERS_DESC] = "지원되는 Xbox 컨트롤러의 트리거 진동을 켜요.",
    [UI_MENU_RENHDRUM] = "정밀 햅틱 (RenHDrum)",
    [UI_MENU_RENHDRUM_DESC] = "DualSense, Switch Pro, Xbox 컨트롤러에서 RenHDrum으로 게임의 HD 진동을 재생해요. 자동은 RenHDrum 라이브러리가 게임 옆에 있으면 사용해요(설치 프로그램이 내려받아요). 꺼짐은 절대 불러오지 않아요. 예를 들어 서드파티 Switch Pro 패드가 제대로 동작하지 않을 때 쓰세요. 다음 시작 때 적용돼요.",
    [UI_MENU_RENHDRUM_SPEAKER] = "컨트롤러 스피커 음량 (DualSense)",
    [UI_MENU_RENHDRUM_SPEAKER_DESC] = "RenHDrum의 정밀 햅틱이 사용하는 DualSense 컨트롤러 스피커의 음량이에요. 0%로 하면 햅틱 진동과 어댑티브 트리거는 유지한 채 컨트롤러 스피커만 음소거돼요.",
    [UI_MENU_SWITCH2] = "Switch 2 컨트롤러 (Bluetooth)",
    [UI_MENU_SWITCH2_DESC] = "Bluetooth로 연결한 Joy-Con 2와 Pro Controller 2를 HD 진동과 함께 사용해요. 페어링하려면 게임을 연 상태에서 Sync 버튼을 길게 누르세요. 그 뒤에는 아무 버튼이나 누르면 다시 연결돼요. USB로 연결하면 이 설정 없이도 동작해요. 다음 시작 때 적용돼요.",
    [UI_MENU_PAD_LIBUSB] = "Switch 2 컨트롤러 (USB / libusb)",
    [UI_MENU_PAD_LIBUSB_DESC] = "Steam 없이 USB로 Switch 2 컨트롤러와 Nintendo GameCube 어댑터를 깨우는 SDL의 libusb 백엔드를 제어해요. 자동은 Windows에서 시작할 때 이미 연결된 경우에만 켜서, 일부 XInput 컨트롤러에서 멈추는 문제를 피해요. 켜짐은 핫플러그를 위해 계속 켜 두고, 꺼짐은 libusb를 불러오지 않아요. 다음 시작 때 적용돼요.",
    [UI_MENU_PAD_LAYOUT] = "버튼 배치",
    [UI_MENU_PAD_LAYOUT_DESC] = "실제 얼굴 버튼의 배치를 선택해요. 자동은 오른쪽 버튼에 A가 적혀 있으면 "
                                "Switch 배치를 쓰고, 그렇지 않으면 A/B와 X/Y를 바꿔요.\n\n"
                                "Switch 배치는 A를 오른쪽에, X를 위쪽에 둬요. A/B 및 X/Y 바꾸기는 A를 아래쪽에, "
                                "X를 왼쪽에 두면서 평소의 글자 안내는 그대로 유지해요.\n\n"
                                "Switch 배치 + 글자 바꾸기는 Switch의 버튼 위치를 유지하면서 다시 시작한 뒤 글자 안내에서 "
                                "A/B와 X/Y를 바꿔요. PlayStation 기호는 시작할 때의 배치를 따라요.",
    [UI_MENU_PAD_LAYOUT_AUTO] = "자동", [UI_MENU_PAD_LAYOUT_NINTENDO] = "Switch 배치",
    [UI_MENU_PAD_LAYOUT_XBOX] = "A/B 및 X/Y 바꾸기", [UI_MENU_PAD_LAYOUT_XBOX_PROMPTS] = "Switch 배치 + 글자 바꾸기",
    [UI_MENU_PAD_LAYOUT_IN_USE] = "사용 중: %s",
    [UI_MENU_PAD_LAYOUT_PROMPTS_MISSING] = "안내 파일이 없어요. 설치 프로그램을 다시 실행하세요",
    [UI_MENU_PAD_LAYOUT_PROMPTS_RESTART] = "다시 시작하면 안내가 바뀌어요",
    [UI_MENU_DKB_PAD_LAYOUT_RESTART_DETAIL] = "선택한 배치에 맞게 화면의 버튼 안내를 바꾸려면 게임을 다시 시작하세요.",
    [UI_MENU_PAD_PROMPTS] = "버튼 안내 스타일",
    [UI_MENU_DKB_PAD_LAYOUT_DESC] = "Switch 배치는 A를 오른쪽에, X를 위쪽에 둬요. "
                                    "A/B 및 X/Y 바꾸기는 A를 아래쪽에, X를 왼쪽에 둬요. 조작은 "
                                    "바로 바뀌고, 화면의 버튼 안내는 다시 시작하면 바뀌어요.",
    [UI_MENU_PAD_PROMPTS_DESC] = "화면에 표시할 버튼 아이콘을 선택해요. Nintendo와 Xbox는 각자의 글자를 써요. "
                                "PlayStation은 기호를 써요. 자동은 시작할 때 PlayStation 컨트롤러를 감지해요. "
                                "모든 안내 스타일은 다시 시작하면 적용돼요.",
    [UI_MENU_PAD_PROMPTS_NINTENDO] = "Nintendo", [UI_MENU_PAD_PROMPTS_XBOX] = "Xbox",
    [UI_MENU_PAD_PROMPTS_PLAYSTATION] = "PlayStation",
    [UI_MENU_PAD_PROMPTS_KEYBOARD] = "키보드",
    [UI_MENU_PAD_PROMPTS_KEYBOARD_SETUP] = "키보드 안내를 쓰려면 설치 프로그램을 다시 실행해야 해요(또는 tools/dkb_ps_prompts.py --keyboard)",
    [UI_MENU_STICK_DEADZONE] = "스틱 데드존",
    [UI_MENU_STICK_DEADZONE_DESC] = "스틱을 얼마나 움직여야 입력으로 인식할지 정해요. 캐릭터나 카메라가 저절로 움직이면 높이세요.",
    [UI_MENU_TRIGGER_THRESHOLD] = "트리거 인식 기준",
    [UI_MENU_TRIGGER_THRESHOLD_DESC] = "ZL과 ZR을 얼마나 눌러야 눌린 것으로 인식할지 정해요. 낮을수록 빨리 반응해요.",
    [UI_MENU_PAD_BACKGROUND] = "백그라운드 컨트롤러 입력",
    [UI_MENU_PAD_BACKGROUND_DESC] = "켜짐: 다른 창이 앞에 있어도 컨트롤러로 계속 플레이할 수 있어요.\n\n"
                                   "꺼짐: 게임 창이 다시 앞으로 올 때까지 키보드처럼 컨트롤러 입력을 무시해요. "
                                   "창이 돌아왔을 때 누르고 있던 버튼은 뗄 때 한 번 입력된 것으로 처리해요.",
    [UI_MENU_MOUSE_CAMERA] = "마우스 직접 카메라",
    [UI_MENU_MOUSE_CAMERA_DESC] = "마우스를 움직이면 추적 카메라가 바로 돌아가요. 다른 카메라 모드에서는 마우스 움직임을 스틱 입력으로 처리해요.",
    [UI_MENU_MOUSE_SENS] = "마우스 감도",
    [UI_MENU_MOUSE_SENS_DESC] = "마우스를 움직일 때 카메라가 얼마나 돌아갈지 정해요.",

    [UI_BINDS_HELP_KEYS] = "항목을 클릭하거나 Enter를 누른 다음 키나 마우스 버튼을 누르세요. Delete 또는 Backspace로 지울 수 있어요. "
                           "이미 사용 중인 키는 새 동작으로 옮겨져요.",
    [UI_BINDS_HELP_PAD] = "항목에서 A를 누른 다음 컨트롤러 버튼을 누르세요. X로 지울 수 있어요. 이미 사용 중인 버튼은 "
                          "서로 바뀌어요. 왼쪽 스틱은 이동, 오른쪽 스틱은 카메라예요.",
    [UI_BINDS_COL_KEY1] = "기본", [UI_BINDS_COL_KEY2] = "보조",
    [UI_BINDS_GROUP_BUTTONS] = "버튼", [UI_BINDS_GROUP_MOVE] = "이동", [UI_BINDS_GROUP_CAMERA] = "카메라",
    [UI_BINDS_PRESS_KEY] = "%s에 사용할 키나 마우스 버튼을 누르세요",
    [UI_BINDS_PRESS_PAD] = "%s에 사용할 컨트롤러 버튼을 누르세요",
    [UI_BINDS_CANCEL_HINT] = "Esc로 취소하거나 %d초 기다리세요",
    [UI_BINDS_TAKEN] = "%s을(를) %s에서 가져왔어요", [UI_BINDS_SWAPPED] = "%s와(과) %s을(를) 바꿨어요",
    [UI_BINDS_SET] = "설정 대상", [UI_BINDS_SET_PLAY] = "플레이", [UI_BINDS_SET_MAP] = "지도",
    [UI_BINDS_SET_DESC] = "플레이는 일반 설정이에요. 지도는 3D 지도 화면이 열려 있는 동안에만 적용되는 두 번째 설정이에요.",
    [UI_BINDS_HELP_MAP] = "지도가 열려 있는 동안에만 적용돼요. \"플레이와 동일\"로 남겨 둔 항목은 플레이 설정을 그대로 써요. "
                          "Delete 또는 Backspace로 항목을 플레이 설정으로 되돌려요. 지도 항목에 지정한 키는 거기 있는 다른 항목에서 빼앗아 와요.",
    [UI_BINDS_SAME] = "플레이와 동일",
    [UI_BINDS_RESET] = "모든 키 설정 초기화",
    [UI_BINDS_RESET_DESC] = "기본 키와 컨트롤러 버튼으로 되돌려요. 위의 버튼 배치가 다시 적용돼요. 다시 지정한 컨트롤러 버튼은 이 초기화 전까지 지정한 그대로 유지돼요.",
    [UI_BIND_A] = "A", [UI_BIND_B] = "B", [UI_BIND_X] = "X", [UI_BIND_Y] = "Y",
    [UI_BIND_LCLICK] = "왼쪽 스틱 누르기", [UI_BIND_RCLICK] = "오른쪽 스틱 누르기", [UI_BIND_L] = "L",
    [UI_BIND_R] = "R", [UI_BIND_ZL] = "ZL", [UI_BIND_ZR] = "ZR", [UI_BIND_PLUS] = "+", [UI_BIND_MINUS] = "-",
    [UI_BIND_LEFT] = "방향 버튼 왼쪽", [UI_BIND_UP] = "방향 버튼 위", [UI_BIND_RIGHT] = "방향 버튼 오른쪽",
    [UI_BIND_DOWN] = "방향 버튼 아래",
    [UI_BIND_LSTICK_LEFT] = "왼쪽으로 이동", [UI_BIND_LSTICK_UP] = "앞으로 이동", [UI_BIND_LSTICK_RIGHT] = "오른쪽으로 이동",
    [UI_BIND_LSTICK_DOWN] = "뒤로 이동",
    [UI_BIND_RSTICK_LEFT] = "카메라 왼쪽", [UI_BIND_RSTICK_UP] = "카메라 위", [UI_BIND_RSTICK_RIGHT] = "카메라 오른쪽",
    [UI_BIND_RSTICK_DOWN] = "카메라 아래",
    [UI_BIND_DESC_A] = "조사하기, 줍기, 말 걸기.", [UI_BIND_DESC_B] = "달리기, 취소, 뒤로 가기.",
    [UI_BIND_DESC_X] = "점프.", [UI_BIND_DESC_Y] = "공격.", [UI_BIND_DESC_LCLICK] = "웅크리기.",
    [UI_BIND_DESC_RCLICK] = "1인칭 시점.", [UI_BIND_DESC_L] = "능력.",
    [UI_BIND_DESC_R] = "무기 던지기.", [UI_BIND_DESC_ZL] = "방패, 락온.", [UI_BIND_DESC_ZR] = "활.",
    [UI_BIND_DESC_PLUS] = "메뉴, 소지품.", [UI_BIND_DESC_MINUS] = "지도.",
    [UI_BIND_DESC_DPAD] = "빠른 선택.",
    [UI_BIND_DESC_MOVE] = "왼쪽 스틱처럼 DK를 움직여요. 컨트롤러의 왼쪽 스틱도 항상 사용할 수 있어요.",
    [UI_BIND_DESC_CAMERA] = "오른쪽 스틱처럼 카메라를 돌려요. 마우스와 컨트롤러의 오른쪽 스틱도 항상 "
                            "사용할 수 있어요.",
    [UI_DKB_BIND_A] = "점프. 메뉴에서는 선택을 확인해요.",
    [UI_DKB_BIND_B] = "아래로 펀치. 메뉴에서는 뒤로 가요.",
    [UI_DKB_BIND_X] = "위로 펀치.",
    [UI_DKB_BIND_Y] = "앞으로 펀치하거나 들고 있는 덩어리를 휘둘러요.",
    [UI_DKB_BIND_LCLICK] = "바난자 조작 설정에서 지정한 왼쪽 스틱 누르기 동작을 사용해요.",
    [UI_DKB_BIND_RCLICK] = "바난자 조작 설정에서 지정한 오른쪽 스틱 누르기 동작을 사용해요.",
    [UI_DKB_BIND_L] = "길게 누르면 휘파람을 불어 목표까지의 경로를 보여 줘요.",
    [UI_DKB_BIND_R] = "핸드 슬랩으로 근처의 아이템을 모으고 숨겨진 오브젝트를 드러내요.",
    [UI_DKB_BIND_ZL] = "앞으로 구르거나, 덩어리를 들고 있을 때는 터프 서프를 해요.",
    [UI_DKB_BIND_ZR] = "지형 덩어리를 붙잡거나, 들고 있는 덩어리를 던져요.",
    [UI_DKB_BIND_PLUS] = "일시 정지 메뉴를 열어요.",
    [UI_DKB_BIND_MINUS] = "지도를 열어요.",
    [UI_DKB_BIND_LEFT] = "이전에 해금한 바난자 폼으로 바꿔요.",
    [UI_DKB_BIND_UP] = "스킬 메뉴를 열어요.",
    [UI_DKB_BIND_RIGHT] = "다음에 해금한 바난자 폼으로 바꿔요.",
    [UI_DKB_BIND_DOWN] = "가능할 때 포토 모드를 열어요.",
    [UI_DKB_BIND_MOVE] = "동키콩을 이 방향으로 움직여요.",
    [UI_DKB_BIND_CAMERA] = "카메라를 이 방향으로 돌려요.",
    [UI_KEY_SPACE] = "스페이스", [UI_KEY_TAB] = "Tab", [UI_KEY_LSHIFT] = "왼쪽 Shift", [UI_KEY_LCTRL] = "왼쪽 Ctrl",
    [UI_KEY_UP] = "위쪽 화살표", [UI_KEY_DOWN] = "아래쪽 화살표", [UI_KEY_LEFT] = "왼쪽 화살표",
    [UI_KEY_RIGHT] = "오른쪽 화살표",
    [UI_KEY_MOUSE_L] = "마우스 왼쪽", [UI_KEY_MOUSE_R] = "마우스 오른쪽", [UI_KEY_MOUSE_M] = "마우스 가운데",
    [UI_KEY_MOUSE_X1] = "마우스 4", [UI_KEY_MOUSE_X2] = "마우스 5",
    [UI_KEY_ENTER] = "Enter", [UI_KEY_BACKSPACE] = "Backspace", [UI_KEY_RSHIFT] = "오른쪽 Shift",
    [UI_KEY_RCTRL] = "오른쪽 Ctrl", [UI_KEY_LALT] = "Alt", [UI_KEY_CAPSLOCK] = "Caps Lock", [UI_KEY_INSERT] = "Insert",
    [UI_KEY_DELETE] = "Delete", [UI_KEY_HOME] = "Home", [UI_KEY_END] = "End", [UI_KEY_PAGEUP] = "Page Up",
    [UI_KEY_PAGEDOWN] = "Page Down", [UI_KEY_NUM_FMT] = "Num %s",
    [UI_KEY_WHEEL_UP] = "휠 위로", [UI_KEY_WHEEL_DOWN] = "휠 아래로",
    [UI_PAD_SOUTH] = "아래쪽 버튼", [UI_PAD_EAST] = "오른쪽 버튼", [UI_PAD_WEST] = "왼쪽 버튼",
    [UI_PAD_NORTH] = "위쪽 버튼", [UI_PAD_LSTICK] = "왼쪽 스틱", [UI_PAD_RSTICK] = "오른쪽 스틱",
    [UI_PAD_L] = "왼쪽 범퍼", [UI_PAD_R] = "오른쪽 범퍼", [UI_PAD_START] = "시작", [UI_PAD_BACK] = "뒤로",
    [UI_PAD_DPAD_LEFT] = "방향 버튼 왼쪽", [UI_PAD_DPAD_UP] = "방향 버튼 위", [UI_PAD_DPAD_RIGHT] = "방향 버튼 오른쪽",
    [UI_PAD_DPAD_DOWN] = "방향 버튼 아래", [UI_PAD_ZL] = "왼쪽 트리거", [UI_PAD_ZR] = "오른쪽 트리거",
    [UI_PAD_LPADDLE1] = "왼쪽 후면 버튼", [UI_PAD_RPADDLE1] = "오른쪽 후면 버튼",
    [UI_PAD_LPADDLE2] = "왼쪽 후면 버튼 2", [UI_PAD_RPADDLE2] = "오른쪽 후면 버튼 2", [UI_PAD_TOUCHPAD] = "터치패드",
    [UI_PAD_CROSS] = "엑스", [UI_PAD_CIRCLE] = "동그라미", [UI_PAD_SQUARE] = "네모", [UI_PAD_TRIANGLE] = "세모",

    [UI_MENU_MENU_LANG] = "설정 언어", [UI_MENU_MENU_LANG_DESC] = "설정 메뉴와 성능 오버레이에 쓰는 언어를 정해요. 시스템 기본값은 "
                             "시스템 언어를 메뉴가 지원하면 그 언어를, 아니면 영어를 사용해요.",
    [UI_MENU_MENU_LANG_AUTO] = "시스템 기본값",
    [UI_MENU_THEME] = "메뉴 테마", [UI_MENU_THEME_DK] = "동키콩", [UI_MENU_THEME_CLASSIC] = "클래식",
    [UI_MENU_THEME_DESC] = "동키콩 테마 또는 클래식 녹색·금색 테마를 선택해요.",
    [UI_MENU_HINT] = "시작 안내", [UI_MENU_HINT_TEXT] = "F1 또는 - + +: 설정 및 게임 종료",
    [UI_MENU_STALE_BUILD] = "이 게임은 %s(으)로 빌드되었지만 설치 프로그램은 %s이에요. 게임을 업데이트하려면 설치 프로그램을 다시 실행하세요.",
    [UI_MENU_HINT_DESC] = "게임을 시작할 때 설정 메뉴를 여는 방법을 몇 초 동안 보여 줘요.",

    [UI_MENU_ADV_WARNING] = "이 설정들은 테스트와 문제 해결용이에요. 이유를 알 때만 바꾸세요.",
    [UI_MENU_GROUP_SCHED] = "스케줄링", [UI_MENU_GROUP_SHADERS] = "셰이더와 파이프라인",
    [UI_MENU_GROUP_TEXMEM] = "텍스처와 메모리", [UI_MENU_GROUP_FIXES] = "렌더링 수정",
    [UI_MENU_GROUP_VULKAN] = "Vulkan", [UI_MENU_GROUP_DIAG] = "진단",
    [UI_MENU_ASYNC_PREEMPT] = "가상 코어 선점",
    [UI_MENU_ASYNC_PREEMPT_DESC] = "같은 가상 코어에서 게임 스레드가 다른 스레드를 중단시킬 수 있게 해요.",
    [UI_MENU_PREEMPT_OFF] = "꺼짐", [UI_MENU_PREEMPT_ON] = "켜짐", [UI_MENU_PREEMPT_INHERIT] = "상속만",
    [UI_MENU_REPLAY_ASYNC] = "별도 스레드에서 GPU 프레임 준비",
    [UI_MENU_REPLAY_ASYNC_DESC] = "게임 스레드 대신 별도 스레드에서 GPU용 프레임을 준비해요. 지연이 최대 한 프레임 늘어나요.",
    [UI_MENU_REPLAY_THREADS] = "큰 렌더 패스 기록 스레드",
    [UI_MENU_REPLAY_THREADS_DESC] = "큰 렌더 패스의 그리기를 이 수만큼의 스레드로 동시에 기록해요. 자동은 논리 프로세서가 12개 이상이면 6개, 6~11개이면 4개의 스레드를 써요(AMD에서는 측정이 이루어진 정식 드라이버 또는 RADV의 전용 카드에서만). 꺼짐은 한 스레드에서 기록해요. 코어가 많은 CPU에서 붐비는 구역이 더 빨라져요.",
    [UI_MENU_TIMER_1MS] = "1 ms Windows 타이머",
    [UI_MENU_TIMER_1MS_DESC] = "시스템 타이머 해상도를 1 ms로 높여 프레임 간격을 더 안정적으로 만들어요.",
    [UI_MENU_PIPE_WAIT] = "대기 중인 그리기 처리",
    [UI_MENU_PIPE_WAIT_DESC] = "기본값은 대기 중인 그리기를 위한 전용 작업자를 두는 현재 스케줄링을 유지해요. 이전 방식(그리기)은 예전 스케줄링을 써요.",
    [UI_MENU_PIPE_WAIT_DEFAULT] = "기본값", [UI_MENU_PIPE_WAIT_DRAW] = "이전 방식 (그리기)",
    [UI_MENU_PIPE_SKIP] = "파이프라인 빌드 중 건너뛰는 그리기",
    [UI_MENU_PIPE_SKIP_DESC] = "파이프라인을 기다리지 않고 건너뛸 그리기를 정해요.",
    [UI_MENU_PIPE_SKIP_STRICT] = "엄격", [UI_MENU_PIPE_SKIP_ANY] = "모두",
    [UI_MENU_PIPE_SKIP_FULLSCREEN] = "전체 화면 패스",
    [UI_MENU_LIB_PREBUILD] = "스테이지 라이브러리 사전 빌드",
    [UI_MENU_LIB_PREBUILD_DESC] = "셰이더 스테이지 라이브러리를 백그라운드에서 미리 빌드해요.",
    [UI_MENU_LIB_PREBUILD_THREADS] = "스테이지 라이브러리 사전 빌드 스레드",
    [UI_MENU_LIB_PREBUILD_THREADS_DESC] = "사전 빌드에 쓰는 스레드 수예요. 자동은 CPU에 맞춰 수를 정해요.",
    [UI_MENU_PIPE_PREBUILD] = "파이프라인 사전 빌드",
    [UI_MENU_PIPE_PREBUILD_DESC] = "알려진 파이프라인을 미리 빌드해요.",
    [UI_MENU_PREWARM_XLATE] = "변환기 예열",
    [UI_MENU_PREWARM_XLATE_DESC] = "시작할 때 알려진 셰이더를 변환하는 스레드예요. 자동은 CPU 스레드의 절반을 쓰며 최대 16개예요.",
    [UI_MENU_GPL] = "그래픽스 파이프라인 라이브러리",
    [UI_MENU_GPL_DESC] = "Vulkan 파이프라인 라이브러리 확장을 사용해요. 드라이버에서 문제가 생기면 끄세요.",
    [UI_MENU_ASTC] = "ASTC 텍스처 디코딩", [UI_MENU_ASTC_DESC] = "압축된 ASTC 텍스처를 어디에서 디코딩할지 정해요.",
    [UI_MENU_ASTC_AUTO] = "자동", [UI_MENU_ASTC_GPU] = "GPU 셰이더", [UI_MENU_ASTC_NATIVE] = "네이티브",
    [UI_MENU_ASTC_CPU] = "CPU",
    [UI_MENU_MEMORY] = "GPU 메모리 모드", [UI_MENU_MEMORY_DESC] = "게임 메모리를 GPU와 공유하는 방식이에요.",
    [UI_MENU_MEMORY_AUTO] = "자동", [UI_MENU_MEMORY_IMPORT] = "가져오기", [UI_MENU_MEMORY_MIRROR] = "미러",
    [UI_MENU_MEMORY_VERIFY] = "검증",
    [UI_MENU_TEX_ALIAS] = "텍스처 에일리어싱", [UI_MENU_TEX_ALIAS_DESC] = "사용 중인 텍스처의 메모리 위에 새 텍스처를 만들면 빈 상태가 아니라 기존 내용으로 시작해요.",
    [UI_MENU_TEX_VRAM_PRESSURE] = "텍스처 메모리 한도", [UI_MENU_TEX_VRAM_PRESSURE_DESC] = "비디오 메모리 사용률이 이 비율(퍼센트)을 넘으면 게임이 해제한 텍스처를 버려요(다시 쓸 때 저장소에서 불러와요). 0이면 그대로 둬요.",
    [UI_MENU_ASTC_BC] = "ASTC를 BC3로 압축", [UI_MENU_ASTC_BC_DESC] = "GPU 디코더 사용 시 디코딩된 ASTC 텍스처를 BC3로 다시 인코딩해 비디오 메모리를 4분의 1로 줄여요. 4 GB 이하 GPU용이며 텍스처가 조금 더 깍두기처럼 보여요.",
    [UI_MENU_LOD_GUARD] = "LOD 보호", [UI_MENU_LOD_GUARD_DESC] = "GPU가 읽기 전에 게임이 디테일 단계(LOD) 데이터를 다 다시 쓸 때까지 기다려서, 오브젝트가 엉뚱한 곳에서 번쩍이거나 먼 배경이 한 프레임 동안 평평하게 보이는 현상을 막아요.",
    [UI_MENU_FIX_C0] = "상수 버퍼 수정",
    [UI_MENU_FIX_C0_DESC] = "드라이버 예약 상수 뱅크 c0(저장소 크기, 디스패치 크기, 포인트 크기, 기준 인스턴스)을 0으로 읽는 대신 채워 줘요.",
    [UI_MENU_FIX_ZERO] = "새 GPU 메모리 0으로 채우기",
    [UI_MENU_FIX_ZERO_DESC] = "Switch 메모리처럼 새 GPU 메모리 풀을 0으로 채운 상태로 시작해요.",
    [UI_MENU_LIST_RESTART] = "리스트에서 프리미티브 재시작",
    [UI_MENU_LIST_RESTART_DESC] = "Switch처럼 게임의 프리미티브 재시작을 삼각형 리스트 그리기에도 적용해요. 끄면 재시작 인덱스가 정점으로 그려져서, 예를 들어 지도에서 길게 늘어난 삼각형이 나타나요. primitiveTopologyListRestart를 지원하는 GPU가 필요해요.",
    [UI_MENU_BIND_SKIP] = "반복 바인딩 건너뛰기",
    [UI_MENU_BIND_SKIP_DESC] = "최적화: 바뀌지 않은 바인딩을 건너뛰어요.",
    [UI_MENU_SHADER_MEMO] = "셰이더 메모", [UI_MENU_SHADER_MEMO_DESC] = "최적화: 셰이더 조회 결과를 기억해요.",
    [UI_MENU_PIPE_MEMO] = "파이프라인 메모", [UI_MENU_PIPE_MEMO_DESC] = "최적화: 상태가 반복되면 이전 그리기의 파이프라인을 다시 사용해요.",
    [UI_MENU_TEX_MEMO] = "텍스처 바인딩 메모", [UI_MENU_TEX_MEMO_DESC] = "최적화: 그리기 사이에 텍스처 디스크립터를 기억해요.",
    [UI_MENU_DESC_TEMPLATE] = "디스크립터 템플릿",
    [UI_MENU_DESC_TEMPLATE_DESC] = "최적화: 디스크립터를 한꺼번에 갱신해요.",
    [UI_MENU_PUSH_SKIP] = "반복 푸시 상수 건너뛰기",
    [UI_MENU_PUSH_SKIP_DESC] = "최적화: 바뀌지 않은 푸시 상수를 건너뛰어요.",
    [UI_MENU_SPLIT_DRAWS] = "GPU 조기 제출",
    [UI_MENU_SPLIT_DRAWS_DESC] = "패스 사이에서 그리기 N번마다 GPU 작업을 나누어 제출해서 GPU가 더 일찍 시작하게 해요. 0이면 꺼져요.",
    [UI_MENU_VK_VALIDATION] = "검증 레이어",
    [UI_MENU_VK_VALIDATION_DESC] = "모든 Vulkan 호출을 검사하며 게임이 많이 느려져요.",
    [UI_MENU_VK_VALIDATION_MISSING] = "검증 레이어가 설치되어 있지 않아요.",
    [UI_MENU_VK_DYN_VERTEX] = "동적 정점 상태",
    [UI_MENU_VK_DYN_VERTEX_DESC] = "동적 정점 입력을 강제로 켜거나 꺼요. 기본값은 GPU에 따라 달라요.",
    [UI_MENU_VK_DYN_A2C] = "동적 알파 투 커버리지",
    [UI_MENU_VK_DYN_A2C_DESC] = "동적 알파 투 커버리지를 강제로 켜거나 꺼요. 기본값: RDNA 2 이하용 AMD 드라이버에서는 "
                                "켜면 캐릭터가 검게 그려져서 꺼짐, 그 외에는 켜짐이에요.",
    [UI_MENU_VK_SUBGROUP_PIN] = "서브그룹 크기 고정", [UI_MENU_VK_SUBGROUP_PIN_DESC] = "셰이더 서브그룹 크기를 고정해요.",
    [UI_MENU_TRACE] = "성능 로그", [UI_MENU_TRACE_DESC] = "프레임 타이밍을 파일에 기록해요.",
    [UI_MENU_FLIGHT] = "플라이트 레코더",
    [UI_MENU_FLIGHT_DESC] = "짧은 기록을 유지하다가 프레임이 멈추면 저장해요.",
    [UI_MENU_FLIGHT_SPIKE_MS] = "멈춤 기준 (ms)",
    [UI_MENU_FLIGHT_SPIKE_MS_DESC] = "멈춤으로 간주하는 프레임 시간이에요.",
    [UI_MENU_INPUT_RECORD] = "입력 기록",
    [UI_MENU_INPUT_RECORD_DESC] = "버그 보고용으로 입력을 파일에 기록해요.",
    [UI_MENU_OPEN_LOG] = "로그 폴더 열기", [UI_MENU_OPEN_LOG_DESC] = "로그 파일이 있는 폴더를 보여 줘요.",
    [UI_MENU_COPY_INFO] = "시스템 정보 복사",
    [UI_MENU_COPY_INFO_DESC] = "GPU, 드라이버, CPU, RAM, 변경한 설정을 클립보드에 복사해요.",
    [UI_MENU_SAVE_REPORT] = "버그 리포트 저장",
    [UI_MENU_SAVE_REPORT_DESC] = "시스템 정보, 로그, 설정이 담긴 zip 파일을 dkb.exe 옆의 reports 폴더에 저장하고 보여 줘요. GitHub 이슈에 첨부하세요.",
    [UI_MENU_SAVE_REPORT_DONE] = "저장했어요",
    [UI_MENU_COPY_INFO_DONE] = "복사했어요", [UI_MENU_ACTION_FAILED] = "실패했어요",
    [UI_MENU_RESET] = "모든 설정을 기본값으로 초기화", [UI_MENU_RESET_DESC] = "모든 탭에 적용돼요.",
    [UI_MENU_RESET_CONFIRM] = "모든 설정을 기본값으로 되돌릴까요?", [UI_MENU_RESET_YES] = "초기화",
    [UI_MENU_RESET_NO] = "취소",
    [UI_MENU_TAB_MODS] = "모드",
    [UI_MENU_MODS_NOTE] = "변경 사항은 다음 시작 때 적용돼요. 모드를 클릭하거나 A를 누르면 켜거나 끌 수 있고, 왼쪽과 오른쪽으로 순서를 옮길 수 있어요. 두 모드가 같은 파일을 쓰면 먼저 오는 모드가 우선해요.",
    [UI_MENU_MODS_EMPTY] = "모드가 아직 없어요. dkb.exe 옆의 mods 폴더 안에 모드마다 폴더를 하나씩 만들어 넣고(아래의 모드 폴더 열기) 게임을 다시 시작하세요. docs/mods.md를 참고하세요.",
    [UI_MENU_MODS_OFF] = "모드가 꺼져 있어요 (DKB_ROMFS_MODS=0).",
    [UI_MENU_MODS_OPEN] = "모드 폴더 열기",
    [UI_MENU_MODS_OPEN_DESC] = "dkb.exe 옆의 mods 폴더를 보여 주며, 없으면 만들어요.",
    [UI_MENU_MODS_LOOSE] = "개별 파일",
    [UI_MENU_MODS_BY] = "제작: %s", [UI_MENU_MODS_FILES] = "파일 %u개",
    [UI_MENU_MODS_OVERRIDDEN] = "상위 모드에 덮어쓰여진 파일 %u개",
    [UI_MENU_MODS_PATCHES] = "코드 패치는 설치 프로그램이 필요해요",
    [UI_MENU_MODS_DETAIL] = "교체 %u개, 추가 %u개. 폴더: %s (%s 구조).",
    [UI_MENU_TAB_DEBUG] = "디버그",
    [UI_MENU_DBG_NOTE] = "테스트와 버그 보고용이에요. dkb.ini에서 debug_menu가 켜져 있어서(또는 DKB_DEBUG_MENU=1) 표시돼요. 여기서 스위치를 바꾸면 게임이 느려지거나 불안정해질 수 있어요.",
    [UI_MENU_DBG_GROUP_LIVE] = "실시간 수치",
    [UI_MENU_DBG_GROUP_SWITCHES] = "디버그 스위치",
    [UI_MENU_DBG_GROUP_ACTIONS] = "리포트",
    [UI_MENU_DBG_FPS] = "프레임 레이트",
    [UI_MENU_DBG_FRAME] = "프레임 시간",
    [UI_MENU_DBG_REPLAY] = "리플레이 시간",
    [UI_MENU_DBG_DRAWS] = "프레임당 그리기 수",
    [UI_MENU_DBG_PIPES_BUILT] = "빌드된 파이프라인",
    [UI_MENU_DBG_PIPES_QUEUED] = "대기 중인 파이프라인",
    [UI_MENU_DBG_PIPES_DESC] = "이번 세션에서 이 탭을 처음 연 뒤로 빌드된 그래픽스 파이프라인 수예요(이 탭이나 전체 오버레이가 표시되는 동안 집계해요).",
    [UI_MENU_DBG_COUNTER_DESC] = "읽기 전용이에요. 이 탭이 열려 있는 동안 갱신돼요.",
    [UI_MENU_DBG_STALLS] = "정지 횟수",
    [UI_MENU_DBG_STALLS_DESC] = "정지 덤프 시간 동안 표시된 프레임이 없다고 정지 감시기가 판단한 횟수예요. 각각 로그에 덤프가 남아요.",
    [UI_MENU_DBG_PROFILE] = "기기 프로필",
    [UI_MENU_DBG_MODS] = "활성 모드",
    [UI_MENU_DBG_BUILD] = "게임 버전",
    [UI_MENU_DBG_FIX_VS_FAULT] = "라이트 쿼드 건너뛰기",
    [UI_MENU_DBG_FIX_VS_FAULT_ALL] = "모든 GPU",
    [UI_MENU_DBG_FIX_VS_FAULT_DESC] = "스노 월드 하강 구간에서 NVIDIA GPU에 오류를 일으키는 정점 스테이지를 건너뛰어요(docs/dkb-testing.md). 모든 GPU는 어디서나 건너뛰며, AMD 기기의 장치 손실과 비교할 때 써요.",
    [UI_MENU_DBG_STALL_DUMP] = "정지 덤프 시간",
    [UI_MENU_DBG_STALL_DUMP_DESC] = "표시된 프레임이 없는 채로 이 시간(초)이 지나면 로그에 스케줄러 덤프를 남겨요. 0이면 꺼져요.",

    [UI_MENU_OV_FPS] = "%.0f FPS", [UI_MENU_OV_FPS_FG] = "%.0f (%.0f) FG", [UI_MENU_OV_FRAME_MS] = "%.1f ms", [UI_MENU_OV_GAME_PCT] = "게임 %.0f%%",
    [UI_MENU_OV_MAX_MS] = "최대 %.1f ms",
    [UI_MENU_OV_GPU] = "GPU", [UI_MENU_OV_CPU] = "CPU", [UI_MENU_OV_RAM] = "RAM", [UI_MENU_OV_VRAM] = "VRAM",
    [UI_MENU_OV_TEMP] = "온도", [UI_MENU_OV_POWER] = "전력", [UI_MENU_OV_CLOCK] = "클럭",
    [UI_MENU_OV_NONE] = "-",
    [UI_MENU_OV_REPLAY] = "GPU 프레임 준비", [UI_MENU_OV_GPU_TIME] = "프레임당 GPU 사용 시간",
    [UI_MENU_OV_PIPE_WAIT] = "파이프라인 대기",
    [UI_MENU_OV_SHADER_WAIT] = "셰이더 대기", [UI_MENU_OV_TEX_UPLOADS] = "텍스처 업로드",
    [UI_MENU_OV_PART_GAME] = "게임", [UI_MENU_OV_PART_TEX] = "텍스처 대기", [UI_MENU_OV_PART_FENCE] = "GPU 대기",
    [UI_MENU_OV_PART_PRESENT] = "표시 대기", [UI_MENU_OV_PART_PACE] = "프레임 제한",
    [UI_MENU_OV_FMT_PCT] = "%.0f%%", [UI_MENU_OV_FMT_TEMP] = "%.0f °C", [UI_MENU_OV_FMT_POWER] = "%.0f W",
    [UI_MENU_OV_FMT_MHZ] = "%.0f MHz", [UI_MENU_OV_FMT_GB] = "%.1f GB", [UI_MENU_OV_FMT_GB_OF] = "/ %.1f GB",
    [UI_MENU_OV_GAME_GB] = "게임 %.1f GB", [UI_MENU_OV_FMT_MS] = "%.2f ms", [UI_MENU_OV_PER_FRAME] = "프레임당 %.1f",
    [UI_MENU_OV_WINDOW] = "창", [UI_MENU_OV_OUTPUT] = "게임 화면", [UI_MENU_OV_SCENE] = "3D 장면",
    [UI_MENU_OV_SCALING] = "크기 조절", [UI_MENU_OV_LIMIT] = "프레임 제한", [UI_MENU_OV_PRESENT] = "표시 방식",
    [UI_MENU_OV_GAME_TIMING] = "게임 타이밍",
    [UI_MENU_OV_FMT_SIZE] = "%ux%u", [UI_MENU_OV_FMT_SCENE] = "%ux%u, %.0f%%",
    [UI_MENU_OV_FMT_UPSCALE] = "%ux%u -> %ux%u",
    [UI_MENU_OV_NO_UPSCALER] = "업스케일러 없음",
    [UI_MENU_OV_FMT_SHARP] = "%s, 선명도 %d%%", [UI_MENU_OV_SCALE_NONE] = "없음 (1:1)",
    [UI_MENU_OV_SCALE_BILINEAR] = "바이리니어",
};

// Polish menu text.
static const char *const text_pl[UI_TEXT_COUNT] = {
    [UI_MENU_SPLASH_STARTING] = "URUCHAMIANIE", [UI_MENU_SPLASH_SHADERS] = "PRZYGOTOWANIE SHADERÓW",
    [UI_MENU_SPLASH_PIPELINES] = "TWORZENIE POTOKÓW", [UI_MENU_SPLASH_GAME] = "URUCHAMIANIE GRY",
    [UI_MENU_SPLASH_COUNT_SHADERS] = "%s z %s shaderów", [UI_MENU_SPLASH_COUNT_PIPELINES] = "%s z %s potoków",
    [UI_MENU_SPLASH_LEFT_SECONDS] = "jeszcze ok. %d s tego etapu",
    [UI_MENU_SPLASH_LEFT_MINUTES] = "jeszcze ok. %d min tego etapu",
    [UI_MENU_SPLASH_VERSION] = "v%s  \xc2\xb7  gra %s",
    [UI_MENU_SPLASH_TIP_FULLSCREEN] = "F11 przełącza między oknem a pełnym ekranem.",
    [UI_MENU_SPLASH_TIP_SETTINGS] = "W grze F1 lub Esc otwiera ustawienia, podobnie jak przycisk Home na kontrolerze.",
    [UI_MENU_SPLASH_TIP_OVERLAY] = "W grze F10 pokazuje nakładkę z wydajnością.",
    [UI_MENU_SPLASH_TIP_GRAPHICS] = "Skalowanie obrazu i HDR znajdziesz na karcie Grafika w ustawieniach.",
    [UI_MENU_SPLASH_TIP_FRAME_RATE] = "Limit liczby klatek i generowanie klatek znajdziesz na karcie Ekran w ustawieniach.",
    [UI_MENU_SPLASH_TIP_REMAP] = "Przyciski i klawisze można zmienić na karcie Sterowanie w ustawieniach.",
    [UI_MENU_SPLASH_TIP_KEPT] = "To, co zostanie teraz przygotowane, jest zapamiętywane, więc kolejne uruchomienia będą szybsze.",
    [UI_MENU_SPLASH_TIP_TABS] = "W ustawieniach Q i E przełączają karty.",
    [UI_MENU_PAD_DEVICE] = "Urządzenie sterujące", [UI_MENU_PAD_DEVICE_AUTO_FMT] = "Automatycznie: %s",
    [UI_MENU_PAD_DEVICE_DESC] = "Wybierz, którego kontrolera używać. Zmiany działają od razu.\n\n"
        "Gdy tryb kooperacji jest wyłączony, nowo podłączone kontrolery mogą przejąć Gracza 1. Jeśli aktywny kontroler zostanie odłączony, "
        "przejmie go inny dostępny kontroler.\n\n"
        "Ręczny wybór działa od razu. Gra jednoosobowa i kooperacja zapisują osobne przypisania Gracza 1. "
        "Tryb automatyczny zaczyna od dostępnego kontrolera.\n\n"
        "Klawiatura i mysz pozostają dostępne.",
    [UI_MENU_COOP] = "Kooperacja",
    [UI_MENU_COOP_DESC] = "Włączone: drugi podłączony kontroler może grać jako Gracz 2.\n\n"
        "Wyłączone: nowo podłączony kontroler może przejąć Gracza 1. Podłącz ponownie kontroler, który jest już podłączony, "
        "albo wybierz go w opcji Urządzenie sterujące.",
    [UI_MENU_PAD2_DEVICE] = "Kontroler Gracza 2",
    [UI_MENU_PAD2_DEVICE_DESC] = "Tryb automatyczny używa dostępnego kontrolera. Ręczne przypisanie rezerwuje ten kontroler dla Gracza 2, "
        "gdy inny kontroler może grać jako Gracz 1. Gracz 1 ma pierwszeństwo, jeśli oba przypisania wskazują ten sam kontroler.",
    [UI_MENU_PAD2_NEEDS_COOP] = "Wymaga kooperacji",
    [UI_MENU_PAD_SHORTCUTS] = "Skróty kontrolera",
    [UI_MENU_PAD_SHORTCUTS_DESC] = "Włączone: Plus + Minus lub Guide/Home otwiera ustawienia, a L3 + R3 przełącza tryby nakładki z wydajnością.\n\n"
        "Wyłączone: kontroler nie ma skrótów i każdy przycisk trafia do gry (przydatne na Steam Deck, którego własne skróty używają tych przycisków). "
        "Klawisz F1 na klawiaturze nadal otwiera ustawienia.",
    [UI_MENU_PAD_FULLSCREEN_HOLD] = "Skrót pełnego ekranu z przytrzymaniem",
    [UI_MENU_PAD_FULLSCREEN_HOLD_DESC] = "Wyłączone: Plus + Minus otwiera lub zamyka ustawienia.\n\n"
        "Włączone: przytrzymaj Plus + Minus przez 0,5 sekundy, aby przełączyć pełny ekran.\n\n"
        "Guide/Home i klawisz F1 na klawiaturze działają w obu trybach.",
    [UI_MENU_SHORTCUT_SETTINGS_COMBO_DESC] = "Naciśnij jednocześnie oba pokazane przypisania Plus i Minus, aby otworzyć lub zamknąć ustawienia.\n\n"
        "Ten skrót podąża za bieżącymi przypisaniami przycisków.\n\nOdpowiednik na klawiaturze: F1.",
    [UI_MENU_SHORTCUTS] = "Skróty",
    [UI_MENU_SHORTCUT_READONLY] = "Skróty tylko do odczytu",
    [UI_MENU_SHORTCUT_SETTINGS] = "Otwórz menu ustawień",
    [UI_MENU_SHORTCUT_SETTINGS_DESC] = "Naciśnij przycisk Guide lub Home, aby otworzyć lub zamknąć ustawienia.\n\n"
        "Odpowiednik na klawiaturze: F1.\n\nAplikacja lub system operacyjny musi przekazać ten przycisk do gry.",
    [UI_MENU_SHORTCUT_FULLSCREEN] = "Przełącz pełny ekran",
    [UI_MENU_SHORTCUT_FULLSCREEN_DESC] = "Przytrzymaj jednocześnie oba pokazane przyciski przez 0,5 sekundy, aby przełączyć pełny ekran.\n\n"
        "Puść oba przyciski, zanim powtórzysz.\n\nOdpowiednik na klawiaturze: F11.",
    [UI_MENU_SHORTCUT_PERFORMANCE] = "Przełącz dane o wydajności",
    [UI_MENU_SHORTCUT_PERFORMANCE_DESC] = "Naciśnij jednocześnie oba przypisania kliknięcia gałki, aby przełączać dane o wydajności: "
        "Wył., FPS, Pełne, a potem Podział.\n\nTen skrót podąża za bieżącymi przypisaniami kliknięcia gałki.\n\nOdpowiednik na klawiaturze: F10.",
    [UI_MENU_PAD_CONNECTED] = "Podłączony",
    [UI_MENU_PAD_WAITING] = "Podłącz kontroler, aby wznowić",
    [UI_MENU_PAD_NONE] = "Brak podłączonego kontrolera",
    [UI_MENU_PAD_SAVED] = "Zapisany kontroler",
    SWKBD("Wprowadzanie tekstu", "Wpisz imię", "Koń", "OK", "Anuluj", "Kontroler: A = OK, B = Anuluj"),

    [UI_MENU_TITLE] = "Ustawienia",
    [UI_MENU_TAB_DISPLAY] = "Ekran", [UI_MENU_TAB_GRAPHICS] = "Grafika",
    [UI_MENU_TAB_GAME] = "Gra", [UI_MENU_TAB_SOUND] = "Dźwięk",
    [UI_MENU_TAB_CONTROLS] = "Sterowanie", [UI_MENU_TAB_MENU] = "Menu", [UI_MENU_TAB_ADVANCED] = "Zaawansowane",
    [UI_MENU_TAB_AMIIBO] = "Amiibo",
    [UI_MENU_CONTINUE] = "Kontynuuj", [UI_MENU_QUIT] = "Zakończ grę",
    [UI_MENU_ON] = "Wł.", [UI_MENU_OFF] = "Wył.", [UI_MENU_AUTO] = "Automatycznie", [UI_MENU_IS_DEFAULT] = "Domyślne",
    [UI_MENU_AFTER_RESTART] = "Wymaga ponownego uruchomienia", [UI_MENU_SET_BY_ENV] = "Zablokowane przez zmienną środowiskową",
    [UI_MENU_SAVE_FAILED] = "nie udało się zapisać ustawień",
    [UI_MENU_VERSION] = "DKB Recomp %s, gra %s",
    [UI_MENU_SUPPORT] = "Wesprzyj projekt: ko-fi.com/lucasblippng",

    [UI_MENU_FULLSCREEN] = "Pełny ekran", [UI_MENU_FULLSCREEN_DESC] = "Wypełnia ekran grą; przełącza go F11.",
    [UI_MENU_WINDOW_MODE] = "Tryb okna",
    [UI_MENU_WINDOW_MODE_DESC] = "F11 przełącza między trybem okna a ostatnio użytym trybem pełnoekranowym.",
    [UI_MENU_WINDOW_MODE_WINDOWED] = "Okno", [UI_MENU_WINDOW_MODE_BORDERLESS] = "Okno bez ramki",
    [UI_MENU_WINDOW_MODE_FULLSCREEN] = "Pełny ekran",
    [UI_MENU_WINDOW_SIZE] = "Rozmiar okna", [UI_MENU_WINDOW_SIZE_DESC] = "Ustawia rozmiar okna na pulpicie w trybie okna.",
    [UI_MENU_WINDOW_SIZE_CUSTOM] = "Własny",
    [UI_MENU_WINDOWED_ONLY] = "Dostępne tylko w trybie okna",
    [UI_MENU_PRESENT] = "Synchronizacja klatek", [UI_MENU_PRESENT_DESC] = "VSync czeka na odświeżenie ekranu.\n"
                             "Mailbox pokazuje przy każdym odświeżeniu ostatnią ukończoną klatkę, jeśli jest obsługiwany.\n"
                             "Immediate wysyła klatki od razu po ich ukończeniu i może powodować rozrywanie obrazu.",
    [UI_MENU_PRESENT_MAILBOX] = "Mailbox", [UI_MENU_PRESENT_VSYNC] = "VSync", [UI_MENU_PRESENT_IMMEDIATE] = "Immediate",
    [UI_MENU_PRESENT_IN_USE] = "w użyciu: %s",
    [UI_MENU_FRAME_GEN] = "Generowanie klatek (eksperymentalne)",
    [UI_MENU_FRAME_GEN_DESC] = "Pokazuje wygenerowane klatki między każdymi dwiema klatkami gry, co daje płynniejszy ruch kosztem niewielkiego opóźnienia sterowania. "
                               "Szybki ruch i cięcia kamery mogą powodować artefakty.\n\n"
                               "Wył.: tylko klatki samej gry, bez dodatkowego opóźnienia. Automatycznie: jedna klatka na każde odświeżenie ekranu, "
                               "pokazywana o jedną klatkę gry później. Od 2x do 8x: tyle klatek na każdą klatkę gry, ale nie więcej, niż może pokazać ekran.\n\n"
                               "Wymaga ustawienia synchronizacji klatek na Mailbox lub Immediate. "
                               "Wygenerowane klatki są pomijane po zacięciu oraz gdy następna klatka gry już czeka.",
    [UI_MENU_FRAME_GEN_2X] = "2x", [UI_MENU_FRAME_GEN_3X] = "3x", [UI_MENU_FRAME_GEN_4X] = "4x", [UI_MENU_FRAME_GEN_5X] = "5x",
    [UI_MENU_FRAME_GEN_6X] = "6x", [UI_MENU_FRAME_GEN_7X] = "7x", [UI_MENU_FRAME_GEN_8X] = "8x",
    [UI_MENU_FRAME_GEN_VSYNC] = "nieaktywne z VSync",
    [UI_MENU_FRAME_GEN_BY] = "Generowanie klatek realizuje",
    [UI_MENU_FRAME_GEN_BY_DESC] = "Wbudowane tworzy klatki wyłącznie na podstawie obrazu. AMD FSR 3.1 korzysta też z głębi i ruchu sceny "
                                  "oraz z przepływu optycznego, co zajmuje więcej czasu GPU. NVIDIA DLSS używa tych samych danych z DLSS Frame Generation, "
                                  "na RTX 40 lub nowszej (decyduje NGX; tylko Windows). "
                                  "Oba tworzą wyłącznie klatki 2x.\n\n"
                                  "Oba wymagają skalowania czasowego (DLSS, FSR 3.1 lub FSR 4) z grafiką 3D rysowaną poniżej rozmiaru wyjściowego; "
                                  "klatkę, której nie potrafią utworzyć, tworzy metoda wbudowana.\n\n"
                                  "AMD FSR 4 (ML) tworzy je za pomocą generowania klatek AMD opartego na uczeniu maszynowym, z pakietu, który przygotowujesz "
                                  "z własnej kopii biblioteki AMD (docs/dkb-framegen.md). Wymaga tego samego skalowania oraz "
                                  "ponownego uruchomienia po pierwszym wyborze.",
    [UI_MENU_FRAME_GEN_BUILTIN] = "Wbudowane", [UI_MENU_FRAME_GEN_FSR3] = "AMD FSR 3.1", [UI_MENU_FRAME_GEN_FSR4] = "AMD FSR 4 (ML)",
    [UI_MENU_FRAME_GEN_DLSS] = "NVIDIA DLSS",
    [UI_MENU_FRAME_GEN_BY_NEEDS] = "wymaga DLSS, FSR 3.1 lub FSR 4 z grafiką 3D poniżej rozmiaru wyjściowego",
    [UI_MENU_MIRROR_BUDGET] = "Limit pamięci lustrzanej",
    [UI_MENU_MIRROR_BUDGET_DESC] = "Górna granica pamięci wideo, jaką łącznie zajmują kopie pamięci gry (tryb pamięci GPU: Mirror), "
                                   "aby na małej karcie zostało miejsce na tekstury. "
                                   "Automatycznie pozwala na jedną czwartą karty, najwyżej 3 GiB, a na karcie z 4,5 GiB lub mniej na jedną ósmą. "
                                   "Kopia, której pamięć odmówiła, jest czytana przez GPU z pamięci systemowej. "
                                   "Wypróbuj to, gdy gra zwalnia po pewnym czasie na karcie z 8 GB pamięci lub mniej.",
    [UI_MENU_MIRROR_BUDGET_NONE] = "Bez limitu", [UI_MENU_FMT_MIB] = "%s MiB",
    [UI_MENU_LOD_BIAS] = "Szczegółowość tekstur przy skalowaniu (eksperymentalne)",
    [UI_MENU_LOD_BIAS_AMD] = "Reguła AMD",
    [UI_MENU_LOD_BIAS_DESC] = "Gdy używasz FSR 3.1, FSR 4 lub DLSS, a rozdzielczość sceny 3D nie jest pełna, tekstury są dobierane do małego obrazu "
                              "i po skalowaniu pozostają miękkie.\n\n"
                              "Wył.: szczegółowość tekstur z samej gry. Automatycznie: tekstury są dobierane do rozmiaru po skalowaniu, więc powierzchnie "
                              "i tekst na nich są ostrzejsze; drobne wzory mogą bardziej migotać. Reguła AMD: o jeden stopień ostrzej niż Automatycznie, "
                              "zgodnie z zaleceniami dokumentacji AMD FSR; drobne wzory mogą migotać jeszcze bardziej. "
                              "Nie działa ze skalowaniem samej gry.\n\nZmiana zadziała po ponownym uruchomieniu.",
    [UI_MENU_GPU] = "Karta graficzna", [UI_MENU_GPU_DESC] = "Wybierz, która karta graficzna uruchamia grę. Używaj opcji Automatycznie, chyba że musisz wskazać konkretną kartę.",
    [UI_MENU_GPU_AUTO] = "Automatycznie",
    [UI_MENU_PERF_OVERLAY] = "Nakładka z wydajnością",
    [UI_MENU_PERF_OVERLAY_DESC] = "Pokazuje FPS w prawym górnym rogu. Licznik pokazuje go jako dużą liczbę bez tła. Pełne dodatkowo pokazuje wykres czasu klatki "
                                  "i statystyki sprzętu. Podział rozbija na wykresie każdą klatkę na części: pracę samej gry, przygotowanie klatki dla GPU, "
                                  "oczekiwania według tego, na co czekano, oraz limit liczby klatek. Naciśnij F10, aby przełączać tryby.",
    [UI_MENU_PERF_OFF] = "Wył.", [UI_MENU_PERF_FPS] = "FPS", [UI_MENU_PERF_FULL] = "Pełne", [UI_MENU_PERF_BREAKDOWN] = "Podział",
    [UI_MENU_PERF_COUNTER] = "Licznik",
    // printf format of the overlay line in FPS mode: the frame rate
    [UI_PERF_LINE_FPS] = "%.0f fps",
    [UI_PERF_LINE_FPS_FG] = "%.0f fps (%.0f) FG",
    // the small label beside the number in Counter mode
    [UI_PERF_FPS_LABEL] = "FPS",
    [UI_MENU_RESOLUTION_GROUP] = "Rozdzielczość",
    [UI_MENU_DISPLAY_OUTPUT] = "Wyjście obrazu",
    [UI_MENU_RENDER_OPTIONS] = "Opcje renderowania",
    [UI_MENU_OUTPUT_RES] = "Rozdzielczość renderowania",
    [UI_MENU_ULTRAWIDE] = "Ultraszeroki",
    [UI_MENU_ENABLE_ULTRAWIDE] = "Włącz tryb ultraszeroki",
    [UI_MENU_ULTRAWIDE_DESC] = "Poszerza widok gry dla ekranów 21:9 i 32:9.",
    [UI_MENU_WIDE_RES] = "Rozdzielczość renderowania",
    [UI_MENU_WIDE_RES_DESC] = "Ustawia rozdzielczość obrazu gry, zanim zostanie przeskalowany do twojego ekranu. "
                             "Wyższe rozdzielczości mogą wyglądać ostrzej, ale zużywają więcej mocy GPU i pamięci wideo.\n\n"
                             "Włącz tryb ultraszeroki, aby zobaczyć opcje 21:9 i 32:9.",
    [UI_MENU_HUD_POSITION] = "Położenie interfejsu",
    [UI_MENU_HUD_POSITION_DESC] = "Umieść wskaźniki w rogach przy krawędziach ekranu albo zachowaj je w wyśrodkowanym obszarze 16:9. "
                                 "Menu i znaczniki celowania pozostają na środku.",
    [UI_MENU_HUD_EDGES] = "Krawędzie ekranu", [UI_MENU_HUD_CENTERED] = "Wyśrodkowane (16:9)",
    [UI_MENU_WIDE_DISABLED] = "Najpierw włącz tryb ultraszeroki",
    [UI_MENU_OUTPUT_RES_DESC] = "Rozmiar, w jakim gra rysuje obraz i interfejs. Powyżej 1920 x 1080 gra potrzebuje "
                                "więcej pamięci wideo i czasu GPU. Szerszy rozmiar (21:9) poszerza widok kamery i przenosi "
                                "interfejs w rogi ekranu; wyższy (16:10, Steam Deck) przenosi go przy górną "
                                "i dolną krawędź.",
    [UI_MENU_RENDER_SCALE] = "Skala renderowania 3D",
    [UI_MENU_RENDER_SCALE_DESC] = "Rozmiar sceny 3D względem rozdzielczości gry; FSR gry skaluje ją do "
                                  "tego rozmiaru. Powyżej 100 % wygładza poszarpane krawędzie (supersampling) kosztem dużej mocy GPU.",
    [UI_MENU_RENDER_SCALE_GAME] = "Gra (83 %)",
    [UI_MENU_SCENE_RES] = "Rozdzielczość sceny 3D",
    [UI_MENU_SCENE_RES_DESC] = "Auto pozwala grze skalować scenę 3D zależnie od obciążenia, zwykle do dwóch trzecich rozdzielczości renderowania "
                               "w każdym wymiarze, a potem ją powiększyć. Pełna rysuje scenę 3D w całej rozdzielczości renderowania: "
                               "ostrzejszy obraz kosztem większego obciążenia GPU, a skalowanie i DLSS nie są używane. Zmiana zadziała przy następnym uruchomieniu.",
    [UI_MENU_SCENE_RES_AUTO] = "Auto (gra)", [UI_MENU_SCENE_RES_FULL] = "Pełna",
    [UI_MENU_UPSCALER] = "Metoda skalowania",
    [UI_MENU_UPSCALER_DESC] = "Co powiększa scenę 3D gry. Własna gry zachowuje skalowanie z gry. NVIDIA DLSS (kompilacja dla Windows lub Linuksa, GPU RTX, "
                              "jego model obok gry: nvngx_dlss.dll, a w Linuksie libnvidia-ngx-dlss.so.<wersja>), AMD FSR 3.1, AMD FSR 4 i Intel XeSS (libxess.dll obok dkb.exe) je zastępują; DLSS zadziała przy następnym uruchomieniu. "
                              "To, jak gotowy obraz jest potem dopasowywany do okna, określa filtr skalowania okna.",
    [UI_MENU_UPSCALER_GAME] = "Własna gry", [UI_MENU_UPSCALER_DLSS] = "NVIDIA DLSS",
    [UI_MENU_UPSCALER_FSR3] = "AMD FSR 3.1", [UI_MENU_UPSCALER_FSR4] = "AMD FSR 4", [UI_MENU_UPSCALER_XESS] = "Intel XeSS",
    [UI_MENU_DLSS_NOT_IN_BUILD] = "DLSS wymaga kompilacji dla Windows lub Linuksa",
    [UI_MENU_PRESET] = "Profil wydajności",
    [UI_MENU_PRESET_DESC] = "Ustawia rozdzielczość renderowania, skalowanie, kompresję tekstur i generowanie klatek "
                            "dla danej klasy komputera. Zalecany dobiera poziom na podstawie pamięci GPU, RAM i liczby rdzeni procesora. "
                            "Opcje ustawione ręcznie mają pierwszeństwo przed profilem. Zmiana zadziała przy następnym uruchomieniu.",
    [UI_MENU_PRESET_CUSTOM] = "Własny", [UI_MENU_PRESET_RECOMMENDED] = "Zalecany", [UI_MENU_PRESET_MINIMUM] = "1 Minimalny",
    [UI_MENU_PRESET_LOW] = "2 Niski", [UI_MENU_PRESET_MEDIUM] = "3 Średni", [UI_MENU_PRESET_HIGH] = "4 Wysoki",
    [UI_MENU_PRESET_ULTRA] = "5 Ultra",
    [UI_MENU_PRESET_DECK_ACTIVE] = "Aktywny profil konsoli przenośnej",
    [UI_MENU_PRESET_DECK_DESC] = "Profil konsoli przenośnej (device_profile) wprowadza własne wartości domyślne. Możesz dostosować poszczególne ustawienia. "
                                 "Aby używać profili wydajności, ustaw device_profile na desktop i uruchom ponownie.",
    [UI_MENU_DLSS_MODE] = "Tryb jakości skalowania",
    [UI_MENU_DLSS_MODE_DESC] = "O ile DLSS, FSR 3.1 lub FSR 4 powiększa scenę 3D: DLAA rysuje ją w rozmiarze wyjściowym, "
                               "Ultra Performance w jednej trzeciej tego rozmiaru. Używane, gdy rozdzielczość sceny 3D to Auto. Zmiana zadziała przy następnym uruchomieniu.",
    [UI_MENU_DLSS_MODE_DLAA] = "DLAA (natywna)", [UI_MENU_DLSS_MODE_QUALITY] = "Jakość",
    [UI_MENU_DLSS_MODE_BALANCED] = "Zrównoważony", [UI_MENU_DLSS_MODE_PERFORMANCE] = "Wydajność",
    [UI_MENU_DLSS_MODE_ULTRA_PERF] = "Ultra Performance",
    [UI_MENU_DLSS_PRESET] = "Model DLSS",
    [UI_MENU_DLSS_PRESET_DESC] = "Który model DLSS skaluje obraz. Automatycznie używa modelu transformer K, a w trybie Ultra Performance L. J i K to modele transformer z DLSS 4, L i M z DLSS 4.5; M jest ostrzejszy, ale zajmuje około trzy razy więcej czasu GPU niż K. Zmiana zadziała przy następnym skalowaniu.",
    [UI_MENU_DLSS_PRE_TONEMAP] = "DLSS przed tonemappingiem",
    [UI_MENU_DLSS_PRE_TONEMAP_DESC] = "Skaluje surowe oświetlenie 3D przed bloom, poświatą i korekcją barw, a potem stosuje te efekty czysto w pełnej rozdzielczości ekranu. "
                                      "Ogranicza migotanie blasków, iskrzenie i ciemne obwódki zarówno w SDR, jak i HDR, kosztem nieco większego użycia GPU i VRAM.",
    [UI_MENU_DLSS_PRE_TONEMAP_DOF] = "Rozmycie tła (DoF)",
    [UI_MENU_DLSS_PRE_TONEMAP_DOF_DESC] = "Gdy włączone jest DLSS przed tonemappingiem, wybiera moment zwykłego rozmycia tła w grze. "
                                          "Przed DLSS zachowuje kolejność z gry i daje gładsze krawędzie pierwszego planu; Po DLSS najpierw wyostrza świat 3D, a tło rozmywa w pełnej rozdzielczości.",
    [UI_MENU_DLSS_PRE_TONEMAP_DOF_PRE] = "Przed DLSS",
    [UI_MENU_DLSS_PRE_TONEMAP_DOF_POST] = "Po DLSS",
    [UI_MENU_FILTER] = "Filtr skalowania okna",
    [UI_MENU_FILTER_DESC] = "Jak gotowy obraz jest skalowany do okna, przy dowolnej metodzie skalowania. AMD FSR 1, ustawienie domyślne, "
                            "powiększa obraz skalerem AMD dostosowanym do krawędzi, gdy okno jest większe od obrazu, tak jak dotąd. "
                            "Liniowy jest najprostszy i najmiększy; Catmull-Rom i Lanczos zachowują ostrzejsze krawędzie, Lanczos najbardziej. "
                            "Te trzy wyostrzają też obraz suwakiem Ostrość przy dowolnym rozmiarze okna i skalują własny obraz HDR gry. "
                            "Okno mniejsze od obrazu jest filtrowane po pikselach, które obejmuje każdy piksel okna.",
    [UI_MENU_FILTER_LINEAR] = "Liniowy", [UI_MENU_FILTER_CATMULL_ROM] = "Catmull-Rom", [UI_MENU_FILTER_LANCZOS] = "Lanczos",
    [UI_MENU_FILTER_FSR1] = "AMD FSR 1",
    [UI_MENU_FILTER_SHARPNESS_ONLY] = "okno = wyjście: ma znaczenie tylko dla ostrości",
    [UI_MENU_ASPECT] = "Skalowanie obrazu",
    [UI_MENU_ASPECT_DESC] = "Domyślne zachowuje proporcje gry i w razie potrzeby dodaje czarne pasy.\n"
                            "Rozciągnij wypełnia całe okno lub ekran. Obraz jest rozciągany tylko wtedy, gdy proporcje się różnią.",
    [UI_MENU_ASPECT_FIT] = "Domyślne", [UI_MENU_ASPECT_STRETCH] = "Rozciągnij",
    [UI_MENU_FOV] = "Pole widzenia",
    [UI_MENU_FOV_DESC] = "Dostosowuje widok kamery jako procent pierwotnego kąta. 100% to domyślny widok gry.",
    [UI_MENU_SHARPNESS] = "Ostrość",
    [UI_MENU_SHARPNESS_DESC] = "Wyostrza gotowy obraz podczas skalowania do okna: z AMD FSR 1 tam, gdzie powiększa, oraz "
                               "z filtrem Liniowy, Catmull-Rom lub Lanczos przy dowolnym rozmiarze okna, także równym wyjściu. 0 wyłącza wyostrzanie. "
                               "Zbyt duża wartość powoduje widoczne obwódki wokół krawędzi.",
    [UI_MENU_SHARPNESS_NO_EFFECT] = "bez efektu z tym filtrem skalowania: wybierz inny",
    [UI_MENU_NO_UPSCALING] = "Wymaga mniejszego obrazu gry",
    [UI_MENU_SMAA] = "Antyaliasing",
    [UI_MENU_SMAA_DESC] = "Wygładza poszarpane krawędzie w obrazie gry i interfejsie. Wyższe ustawienia zajmują więcej czasu GPU; FXAA jest najtańszy i najmiększy.",
    [UI_MENU_SMAA_LOW] = "Niski", [UI_MENU_SMAA_MEDIUM] = "Średni", [UI_MENU_SMAA_HIGH] = "Wysoki", [UI_MENU_SMAA_FXAA] = "FXAA (najszybszy)",
    [UI_MENU_AO] = "Okluzja otoczenia",
    [UI_MENU_AO_DESC] = "Miękkie cienie kontaktowe w narożnikach, pod przedmiotami i w zagłębieniach, obliczane z głębi sceny. Średni działa w połowie rozdzielczości; Wysoki zajmuje więcej czasu GPU.",
    [UI_MENU_DRAW_DISTANCE] = "Odległość dekoracji",
    [UI_MENU_DRAW_DISTANCE_DESC] = "Jak daleko rysowane są trawa, chwasty, kwiaty i małe kamienie. Niższa wartość mniej obciąża CPU i GPU (przy połowie odległości około 40 procent mniej wywołań rysowania), a dekoracje pojawiają się bliżej; wyższa pokazuje je dalej.\n\nZmiana zadziała po ponownym uruchomieniu.",
    [UI_MENU_SHADOW_HIGH] = "Cienie w wysokiej rozdzielczości",
    [UI_MENU_SHADOW_HIGH_DESC] = "Rysuje cienie słońca w mapie cieni dwa razy szerszej i wyższej (cztery razy więcej szczegółów): ostrzejsze krawędzie cieni i mniej migotania, za cenę odrobiny czasu GPU i około 50 MB więcej pamięci wideo.\n\nZmiana zadziała po ponownym uruchomieniu.",
    [UI_MENU_SHADOW_FAR] = "Dalekie cienie",
    [UI_MENU_SHADOW_FAR_DESC] = "Podwaja odległość, którą obejmuje mapa cieni słońca, z 350 do 700 metrów. Ta sama mapa cieni obejmuje wtedy dwa razy większy dystans, więc cienie dalej niż 40 metrów stają się miększe: połącz to z cieniami w wysokiej rozdzielczości.\n\nZmiana zadziała po ponownym uruchomieniu.",
    [UI_MENU_HUD_MINIMAL] = "Minimalny interfejs",
    [UI_MENU_HUD_MINIMAL_DESC] = "Ukrywa liczniki (złoto, żetony, przedmioty, balony powrotu i butelki życia), a zostawia serca, cel i podpowiedzi, dzięki czemu na ekranie jest mniej elementów i mniejsze ryzyko wypalenia ekranów OLED i plazmowych.\n\nZmiana zadziała po ponownym uruchomieniu.",
    [UI_MENU_HUD_COUNTERS] = "Liczniki interfejsu",
    [UI_MENU_HUD_COUNTERS_DESC] = "Dynamiczne wygasza liczniki (złoto, żetony, przedmioty, balony powrotu, butelki życia i adrenaliny, beczki z armatami) i przywraca każdy na 4 sekundy, gdy zmieni się jego wartość. Ukryte wyłącza je na stałe.\n\nZmiana działa od razu.",
    [UI_MENU_HUD_OBJECTIVE] = "Cel w interfejsie",
    [UI_MENU_HUD_OBJECTIVE_DESC] = "Dynamiczne wygasza linię celu i przywraca ją na 8 sekund, gdy zmieni się jej tekst. Ukryte wyłącza ją na stałe.\n\nZmiana działa od razu.",
    [UI_MENU_HUD_HEARTS] = "Serca w interfejsie",
    [UI_MENU_HUD_HEARTS_DESC] = "Dynamiczne wygasza serca i przywraca je na 4 sekundy po otrzymaniu obrażeń oraz tak długo, jak zdrowie jest niskie. Ukryte wyłącza je na stałe.\n\nZmiana działa od razu.",
    [UI_MENU_HUD_SHOWN] = "Widoczne",
    [UI_MENU_HUD_DYNAMIC] = "Dynamiczne",
    [UI_MENU_HUD_HIDDEN] = "Ukryte",
    [UI_MENU_CRT] = "Filtr CRT",
    [UI_MENU_CRT_DESC] = "Nadaje gotowemu obrazowi, razem z interfejsem gry, wygląd ekranu CRT. To menu i nakładka pozostają czyste. "
                         "Zmiana działa od razu.\n\n"
                         "Wył.: bez dodatkowych przebiegów i dodatkowej pamięci. Lottes aperture grille: crt-lottes Timothy'ego Lottesa, płaska krata apertury "
                         "(wygląd zbliżony do PVM, nie skalibrowany model). Lottes consumer TV: ten sam shader, zakrzywiony, z maską cieni i poświatą "
                         "wiązki. Hyllian Fast: crt-hyllian-fast Hylliana, linie skanowania oraz maska w kolorach magenta i zieleni. zfast CRT: zfast Grega Hogana, "
                         "miększe linie skanowania i jednobarwna maska apertury.\n\n"
                         "To filtry SDR: z własnym HDR gry są pomijane, a wybór zostaje zapamiętany.",
    [UI_MENU_CRT_LOTTES_GRILLE] = "Lottes aperture grille", [UI_MENU_CRT_LOTTES_TV] = "Lottes consumer TV",
    [UI_MENU_CRT_HYLLIAN] = "Hyllian Fast", [UI_MENU_CRT_ZFAST] = "zfast CRT",
    [UI_MENU_CRT_NATIVE_HDR] = "pomijany z własnym HDR gry",
    [UI_MENU_CRT_LINES] = "Linie CRT",
    [UI_MENU_CRT_LINES_DESC] = "Liczba linii wirtualnego ekranu CRT, na którym rysowany jest obraz; nie jest to rozdzielczość renderowania. Najwyżej połowa "
                               "wysokości okna; szerokość wynika z proporcji obrazu. Wysokość okna niebędąca wielokrotnością "
                               "liczby linii może powodować efekt mory.",
    [UI_MENU_CRT_LINES_240] = "240", [UI_MENU_CRT_LINES_480] = "480", [UI_MENU_CRT_LINES_720] = "720",
    [UI_MENU_COLOR] = "Kolory",
    [UI_MENU_COLOR_PRESET] = "Profil kolorów",
    [UI_MENU_COLOR_PRESET_DESC] = "Domyślny z gry używa oryginalnych kolorów.\nIntensywny (OLED) zwiększa kontrast i nasycenie.\n"
                                  "Wyrazisty czyni obraz nieco jaśniejszym i żywszym.\n\n"
                                  "Zmiana dowolnego suwaka przełącza profil na Własny.",
    [UI_MENU_COLOR_DEFAULT] = "Domyślny z gry", [UI_MENU_COLOR_VIVID] = "Intensywny (OLED)", [UI_MENU_COLOR_CLARITY] = "Wyrazisty",
    [UI_MENU_COLOR_CUSTOM] = "Własny",
    [UI_MENU_COLOR_BRIGHTNESS] = "Jasność", [UI_MENU_COLOR_BRIGHTNESS_DESC] = "Rozjaśnia lub przyciemnia obraz. Wartość domyślna to 0%.",
    [UI_MENU_COLOR_CONTRAST] = "Kontrast",
    [UI_MENU_COLOR_CONTRAST_DESC] = "Wyższe wartości przyciemniają ciemne obszary i rozjaśniają jasne. Wartość domyślna to 100%.",
    [UI_MENU_COLOR_SATURATION] = "Nasycenie",
    [UI_MENU_COLOR_SATURATION_DESC] = "Wyższe wartości sprawiają, że kolory są żywsze. Wartość domyślna to 100%.",
    [UI_MENU_COLOR_GAMMA] = "Gamma",
    [UI_MENU_COLOR_GAMMA_DESC] = "Poniżej 1,00 rozjaśnia cienie i półcienie. Powyżej 1,00 je przyciemnia.",
    [UI_MENU_HDR_GROUP] = "HDR (eksperymentalne)",
    [UI_MENU_HDR] = "Wyjście HDR",
    [UI_MENU_HDR_DESC] = "Rozjaśnia światła w obrazie SDR gry na ekranie HDR.\n\n"
                         "Najpierw włącz HDR w ustawieniach ekranu systemu.",
    [UI_MENU_HDR_NATIVE] = "Własny HDR gry",
    [UI_MENU_HDR_NATIVE_DESC] = "Używa własnego HDR gry w aktualizacji 3.2.0. Światła podążają za jasnością szczytową do 1400 nitów. "
                                "Ten tryb wyłącza FSR 1, SMAA i korekty kolorów.",
    [UI_MENU_HDR_PEAK] = "Jasność szczytowa",
    [UI_MENU_HDR_PEAK_DESC] = "Ustaw najjaśniejsze światła tak, aby odpowiadały jasności szczytowej twojego ekranu w nitach.",
    [UI_MENU_HDR_GAME] = "Jasność gry",
    [UI_MENU_HDR_GAME_DESC] = "Ustawia jasność zwykłej bieli w grze i interfejsie. Zwiększ ją, jeśli obraz wydaje się zbyt ciemny.",
    [UI_MENU_HDR_UI] = "Jasność menu ustawień",
    [UI_MENU_HDR_UI_DESC] = "Ustawia jasność bieli w tym menu ustawień. Interfejs gry podąża za jasnością gry.",

    [UI_MENU_FRAME_RATE_GROUP] = "Liczba klatek",
    [UI_MENU_FPS_LIMIT] = "Limit liczby klatek",
    [UI_MENU_DKB_FPS_LIMIT_DESC] = "Ogranicza liczbę klatek gry. Odświeżanie monitora używa bieżącej częstotliwości odświeżania twojego ekranu.",
    [UI_MENU_FPS_LIMIT_DESC] = "Największa liczba klatek na sekundę, jaką rysuje gra. Powyżej 60 jest eksperymentalne i wymaga opcji Szybkość gry "
                               "podąża za zegarem. Bez limitu jest eksperymentalne.",
    [UI_MENU_FPS_30] = "30 FPS", [UI_MENU_FPS_40] = "40 FPS", [UI_MENU_FPS_45] = "45 FPS",
    [UI_MENU_FPS_60] = "60 FPS", [UI_MENU_FPS_90] = "90 FPS", [UI_MENU_FPS_120] = "120 FPS", [UI_MENU_FPS_144] = "144 FPS",
    // the monitor's refresh rate; printf format with the rate in Hz when it is known
    [UI_MENU_FPS_DISPLAY] = "Odświeżanie monitora", [UI_MENU_FPS_DISPLAY_HZ] = "Odświeżanie monitora (%.0f Hz)",
    // the monitor's rate divided evenly (frame_rate.c match_hz); printf format with that frame rate when it is known
    [UI_MENU_FPS_MATCH] = "Dopasuj do monitora", [UI_MENU_FPS_MATCH_HZ] = "Dopasuj do monitora (%.0f FPS)",
    [UI_MENU_FPS_UNLIMITED] = "Bez limitu",
    [UI_MENU_FPS_NEEDS_REALTIME] = "Włącz „Zezwól na wyższą liczbę klatek” i uruchom ponownie",
    [UI_MENU_REALTIME] = "Szybkość gry podąża za zegarem",
    [UI_MENU_REALTIME_DESC] = "Posuwa grę naprzód według czasu rzeczywistego, więc wolna klatka nie spowalnia gry.",
    [UI_MENU_DKB_REALTIME] = "Zezwól na wyższą liczbę klatek",
    [UI_MENU_DKB_REALTIME_DESC] = "Odblokowuje ustawienie Limit liczby klatek, w tym wartości powyżej 60 FPS. "
                                "Czas gry dostosowuje się do zmian FPS. Ten tryb jest eksperymentalny.",
    [UI_MENU_ANTILAG] = "AMD Anti-Lag 2 (eksperymentalne)",
    [UI_MENU_ANTILAG_DESC] = "GPU AMD: każda klatka zaczyna się możliwie jak najpóźniej, co zmniejsza opóźnienie sterowania. Pokazywane tylko tam, gdzie "
                             "obsługuje to sterownik.",
    [UI_MENU_REFLEX] = "NVIDIA Reflex",
    [UI_MENU_REFLEX_DESC] = "GPU NVIDIA: każda klatka zaczyna się możliwie jak najpóźniej, co zmniejsza opóźnienie sterowania. Nieużywane z generowaniem "
                            "klatek. Pokazywane tylko tam, gdzie obsługuje to sterownik.",
    [UI_MENU_REFLEX2] = "NVIDIA Reflex 2 (Frame Warp)",
    [UI_MENU_REFLEX2_DESC] = "GPU NVIDIA (nvngx_latewarp.dll): tuż przed wyświetleniem przekształca każdą klatkę według najnowszego obrotu myszą. Wyklucza Reflex 1; nieużywane z generowaniem klatek.",
    [UI_MENU_REFLEX_ON] = "Wł.", [UI_MENU_REFLEX_BOOST] = "Wł. + Boost",
    [UI_MENU_CLOTH_REALTIME] = "Materiał według zegara",
    [UI_MENU_CLOTH_REALTIME_DESC] = "Posuwa materiały i włosy również według czasu rzeczywistego.",
    [UI_MENU_HIGHFPS_FIX] = "Poprawki dla wysokiej liczby klatek",
    [UI_MENU_HIGHFPS_FIX_DESC] = "Naprawia fizykę, która zachowuje się źle powyżej 30 klatek na sekundę, oraz obiekty, które pozostają przezroczyste lub niewidoczne powyżej 60.",
    [UI_MENU_GAME_LANG] = "Język gry", [UI_MENU_GAME_LANG_DESC] = "Język tekstów i głosów w grze.",
    [UI_MENU_GAME_LANG_AUTO] = "Automatycznie",
    [UI_MENU_OPERATION_MODE] = "Tryb konsoli",
    [UI_MENU_OPERATION_MODE_DESC] = "Wybierz, którego trybu Switch używa gra. Zadokowany to profil telewizora. Przenośny używa profilu konsoli przenośnej.",
    [UI_MENU_MODE_DOCKED] = "Zadokowany", [UI_MENU_MODE_HANDHELD] = "Przenośny",
    [UI_MENU_ASSUME_FOCUS] = "Działaj w tle",
    [UI_MENU_ASSUME_FOCUS_DESC] = "Gra działa dalej, gdy używasz innego okna. Wyłącz, aby wstrzymać grę po przełączeniu się na inne okno.\n\n"
                                  "Wstrzymanie w trakcie wczytywania może uniemożliwić jego ukończenie.",

    [UI_MENU_AMIIBO_FOLDER] = "Folder amiibo",
    [UI_MENU_AMIIBO_FOLDER_DESC] = "Który podfolder twojego folderu amiibo pokazuje poniższa lista.",
    [UI_MENU_AMIIBO_TOP] = "Folder główny",
    [UI_MENU_AMIIBO] = "Amiibo przy czytniku",
    [UI_MENU_AMIIBO_DESC] = "Amiibo, które gra znajdzie, gdy poprosi o zeskanowanie figurki. Wybierz je, a potem użyj opcji amiibo w grze "
                            "albo porozmawiaj z postacią, która o nie prosi; jest skanowane za każdym razem, gdy gra go szuka.\n\n"
                            "Brak: gra dowiaduje się, że nie ma czytnika NFC.",
    [UI_MENU_AMIIBO_NONE] = "Brak",
    [UI_MENU_AMIIBO_EMPTY] = "Nie ma jeszcze plików amiibo. Otwórz poniżej folder amiibo i umieść w nim własne zrzuty tagów "
                             "(.bin lub Flipper .nfc), jeśli chcesz, w podfolderach. Pojawią się tutaj w ciągu kilku sekund.",
    [UI_MENU_AMIIBO_OPEN] = "Pliki amiibo",
    [UI_MENU_AMIIBO_OPEN_DO] = "Otwórz folder",
    [UI_MENU_AMIIBO_OPEN_DESC] = "Otwiera folder, z którego wczytywane są pliki amiibo, abyś mógł je dodawać lub usuwać. "
                                 "Ekran główny programu instalacyjnego też potrafi skopiować do niego pliki lub cały folder.\n\n"
                                 "amiibo_dir w dkb.ini wskazuje inny folder.",

    [UI_MENU_VOLUME] = "Głośność", [UI_MENU_VOLUME_DESC] = "Reguluje ogólną głośność gry. Ustaw 0%, aby wyciszyć grę.", [UI_MENU_MUSIC_VOLUME] = "Głośność muzyki", [UI_MENU_MUSIC_VOLUME_DESC] = "Sama muzyka, w ramach powyższej głośności. Przy 0 muzyka jest wyłączona, a efekty i głosy pozostają.",
    [UI_MENU_AUDIO_CHANNELS] = "Wyjście dźwięku",
    [UI_MENU_AUDIO_CHANNELS_DESC] = "Wybierz stereo lub dźwięk przestrzenny 5.1. Automatycznie używa 5.1, gdy twoje domyślne urządzenie audio obsługuje co najmniej sześć kanałów.",
    [UI_MENU_CHANNELS_AUTO] = "Automatycznie", [UI_MENU_CHANNELS_STEREO] = "Stereo", [UI_MENU_CHANNELS_51] = "Dźwięk przestrzenny 5.1",

    [UI_MENU_CONTROLLER] = "Kontroler", [UI_MENU_MOUSE_KEYBOARD] = "Mysz i klawiatura",
    [UI_MENU_MOTION] = "Sterowanie ruchem", [UI_MENU_MOTION_DESC] = "Celowanie żyroskopem kontrolera.",
    [UI_MENU_GYRO_CALIBRATION] = "Kalibracja odchylenia żyroskopu",
    [UI_MENU_GYRO_CALIBRATION_DESC] = "Odejmuje dryf kontrolera w spoczynku, zmierzony za pomocą wiersza kalibracji "
                                      "poniżej. Zmierzone wartości pozostają zapisane po wyłączeniu tej opcji.",
    [UI_MENU_GYRO_CALIBRATE] = "Skalibruj żyroskop",
    [UI_MENU_GYRO_CALIBRATE_DESC] = "Mierzy dryf żyroskopu w spoczynku i go usuwa. Połóż kontroler albo "
                                    "trzymaj go nieruchomo przez dwie sekundy.",
    [UI_MENU_GYRO_CALIBRATE_WAIT] = "Kalibracja...",
    [UI_MENU_GYRO_CALIBRATED] = "%s, skalibrowano",
    [UI_MENU_GYRO_CALIBRATE_FAILED] = "Kalibracja nie powiodła się",
    [UI_MENU_GYRO_CALIBRATE_MOVED] = "Kontroler się poruszył: trzymaj go nieruchomo i spróbuj ponownie",
    [UI_MENU_GYRO_AUTO_BIAS] = "Uczenie dryfu żyroskopu w spoczynku",
    [UI_MENU_GYRO_AUTO_BIAS_DESC] = "Uczy się dryfu żyroskopu, gdy kontroler leży nieruchomo na "
                                    "stole, i go odejmuje. Przydatne, gdy celowanie powoli się przesuwa nawet po "
                                    "kalibracji. Kontroler trzymany w ręku nie jest brany pod uwagę. Eksperymentalne.",
    [UI_MENU_RUMBLE_STRENGTH] = "Siła wibracji",
    [UI_MENU_RUMBLE_STRENGTH_DESC] = "Jak mocno wibruje kontroler.",
    [UI_MENU_RUMBLE_CURVE] = "Krzywa wibracji",
    [UI_MENU_RUMBLE_CURVE_DESC] = "Niższe wartości ułatwiają wyczucie delikatnych wibracji.",
    [UI_MENU_RUMBLE_TRIGGERS] = "Wibracje spustów (Xbox)",
    [UI_MENU_RUMBLE_TRIGGERS_DESC] = "Włącza wibracje w spustach obsługiwanych kontrolerów Xbox.",
    [UI_MENU_RENHDRUM] = "Szczegółowa wibracja (RenHDrum)",
    [UI_MENU_RENHDRUM_DESC] = "Odtwarza wibracje HD z gry przez RenHDrum na kontrolerach DualSense, Switch Pro i Xbox. Automatycznie używa biblioteki RenHDrum, gdy leży obok gry (instalator ją pobiera); Wył. nigdy jej nie ładuje, na przykład gdy zewnętrzny pad Switch Pro działa nieprawidłowo. Zmiana zadziała przy następnym uruchomieniu.",
    [UI_MENU_RENHDRUM_SPEAKER] = "Głośność głośnika kontrolera (DualSense)",
    [UI_MENU_RENHDRUM_SPEAKER_DESC] = "Głośność głośnika kontrolera DualSense używanego przez szczegółową wibrację RenHDrum. Ustaw 0%, aby wyciszyć głośnik kontrolera, zachowując wibracje haptyczne i adaptacyjne spusty.",
    [UI_MENU_SWITCH2] = "Kontrolery Switch 2 (Bluetooth)",
    [UI_MENU_SWITCH2_DESC] = "Joy-Con 2 i Pro Controller 2 przez Bluetooth, z wibracją HD. Aby sparować kontroler, przytrzymaj jego przycisk Sync przy otwartej grze; potem ponownie połączy go dowolny przycisk. Przez USB działają bez tego ustawienia. Zmiana zadziała przy następnym uruchomieniu.",
    [UI_MENU_PAD_LIBUSB] = "Kontrolery Switch 2 (USB / libusb)",
    [UI_MENU_PAD_LIBUSB_DESC] = "Steruje backendem libusb w SDL, który wybudza kontrolery Switch 2 i adaptery Nintendo GameCube przez USB bez Steama. Automatycznie włącza go w Windows tylko wtedy, gdy któreś z tych urządzeń jest już podłączone przy uruchomieniu, co zapobiega zawieszeniom z niektórymi kontrolerami XInput; Wł. zostawia go włączonego dla podłączania w trakcie pracy; Wył. nigdy nie ładuje libusb. Zmiana zadziała przy następnym uruchomieniu.",
    [UI_MENU_PAD_LAYOUT] = "Układ przycisków",
    [UI_MENU_PAD_LAYOUT_DESC] = "Wybierz fizyczny układ przycisków akcji. Automatycznie używa układu Switch, gdy prawy "
                                "przycisk jest oznaczony literą A, a w przeciwnym razie zamienia A/B i X/Y.\n\n"
                                "Układ Switch umieszcza A po prawej, a X u góry. Zamień A/B i X/Y umieszcza A na dole "
                                "i X po lewej, zachowując zwykłe podpowiedzi z literami.\n\n"
                                "Układ Switch + zamienione litery zachowuje pozycje przycisków Switch i po ponownym uruchomieniu zamienia A/B i X/Y "
                                "w podpowiedziach z literami. Symbole PlayStation podążają za układem z chwili uruchomienia.",
    [UI_MENU_PAD_LAYOUT_AUTO] = "Automatycznie", [UI_MENU_PAD_LAYOUT_NINTENDO] = "Układ Switch",
    [UI_MENU_PAD_LAYOUT_XBOX] = "Zamień A/B i X/Y", [UI_MENU_PAD_LAYOUT_XBOX_PROMPTS] = "Układ Switch + zamienione litery",
    [UI_MENU_PAD_LAYOUT_IN_USE] = "w użyciu: %s",
    [UI_MENU_PAD_LAYOUT_PROMPTS_MISSING] = "brak plików podpowiedzi: uruchom instalator ponownie",
    [UI_MENU_PAD_LAYOUT_PROMPTS_RESTART] = "Podpowiedzi zmienią się po ponownym uruchomieniu",
    [UI_MENU_DKB_PAD_LAYOUT_RESTART_DETAIL] = "Uruchom grę ponownie, aby podpowiedzi przycisków na ekranie odpowiadały wybranemu układowi.",
    [UI_MENU_PAD_PROMPTS] = "Styl podpowiedzi przycisków",
    [UI_MENU_DKB_PAD_LAYOUT_DESC] = "Układ Switch umieszcza A po prawej, a X u góry. "
                                    "Zamień A/B i X/Y umieszcza A na dole, a X po lewej. Sterowanie zmienia się "
                                    "od razu. Podpowiedzi na ekranie zmienią się po ponownym uruchomieniu.",
    [UI_MENU_PAD_PROMPTS_DESC] = "Wybierz ikony przycisków na ekranie. Nintendo i Xbox używają swoich liter. "
                                "PlayStation używa symboli. Automatycznie wykrywa kontrolery PlayStation przy uruchomieniu. "
                                "Wszystkie style podpowiedzi zadziałają po ponownym uruchomieniu.",
    [UI_MENU_PAD_PROMPTS_NINTENDO] = "Nintendo", [UI_MENU_PAD_PROMPTS_XBOX] = "Xbox",
    [UI_MENU_PAD_PROMPTS_PLAYSTATION] = "PlayStation",
    [UI_MENU_PAD_PROMPTS_KEYBOARD] = "Klawiatura",
    [UI_MENU_PAD_PROMPTS_KEYBOARD_SETUP] = "Podpowiedzi klawiatury wymagają ponownego uruchomienia instalatora (lub tools/dkb_ps_prompts.py --keyboard)",
    [UI_MENU_STICK_DEADZONE] = "Martwa strefa gałek",
    [UI_MENU_STICK_DEADZONE_DESC] = "Ustawia, jak daleko musi się wychylić dowolna gałka, aby wychylenie zostało zarejestrowane. Zwiększ, jeśli postać lub kamera dryfuje.",
    [UI_MENU_TRIGGER_THRESHOLD] = "Próg spustów",
    [UI_MENU_TRIGGER_THRESHOLD_DESC] = "Jak mocno trzeba nacisnąć ZL i ZR, aby uznać je za wciśnięte. Niższa wartość reaguje szybciej.",
    [UI_MENU_PAD_BACKGROUND] = "Wejście kontrolera w tle",
    [UI_MENU_PAD_BACKGROUND_DESC] = "Wł.: kontroler nadal działa, gdy na wierzchu jest inne okno.\n\n"
                                   "Wył.: gra ignoruje kontroler, dopóki jej okno nie wróci na wierzch, tak samo jak w przypadku klawiatury. "
                                   "Przyciski wciśnięte w chwili powrotu okna liczą się dopiero po puszczeniu.",
    [UI_MENU_MOUSE_CAMERA] = "Bezpośrednie sterowanie kamerą myszą",
    [UI_MENU_MOUSE_CAMERA_DESC] = "Ruch myszy bezpośrednio obraca kamerę podążającą. W pozostałych trybach kamery ruch myszy jest traktowany jak ruch gałki.",
    [UI_MENU_MOUSE_SENS] = "Czułość myszy",
    [UI_MENU_MOUSE_SENS_DESC] = "Ustawia, jak bardzo obraca się kamera po ruszeniu myszą.",

    [UI_BINDS_HELP_KEYS] = "Kliknij przypisanie lub naciśnij Enter, a potem naciśnij klawisz lub przycisk myszy. Delete lub Backspace je usuwa. "
                           "Klawisz, który jest już używany, zostaje przeniesiony do nowej akcji.",
    [UI_BINDS_HELP_PAD] = "Naciśnij A na przypisaniu, a potem przycisk kontrolera. X je usuwa. Przyciski, które są już używane, "
                          "zamieniają się miejscami. Lewa gałka porusza, a prawa steruje kamerą.",
    [UI_BINDS_COL_KEY1] = "Główne", [UI_BINDS_COL_KEY2] = "Dodatkowe",
    [UI_BINDS_GROUP_BUTTONS] = "Przyciski", [UI_BINDS_GROUP_MOVE] = "Ruch", [UI_BINDS_GROUP_CAMERA] = "Kamera",
    [UI_BINDS_PRESS_KEY] = "Naciśnij klawisz lub przycisk myszy dla: %s",
    [UI_BINDS_PRESS_PAD] = "Naciśnij przycisk kontrolera dla: %s",
    [UI_BINDS_CANCEL_HINT] = "Esc anuluje lub poczekaj %d s",
    [UI_BINDS_TAKEN] = "%s zabrano z: %s", [UI_BINDS_SWAPPED] = "%s zamieniono z: %s",
    [UI_BINDS_SET] = "Przypisania dla", [UI_BINDS_SET_PLAY] = "Gra", [UI_BINDS_SET_MAP] = "Mapa",
    [UI_BINDS_SET_DESC] = "Gra to zwykły zestaw. Mapa to drugi zestaw, który obowiązuje tylko przy otwartym ekranie mapy 3D.",
    [UI_BINDS_HELP_MAP] = "Obowiązują tylko przy otwartej mapie. Wiersz z ustawieniem „Jak w grze” zachowuje przypisanie z gry; "
                          "Delete lub Backspace przywraca je w danym wierszu. Klawisz przypisany wierszowi mapy zostaje odebrany pozostałym wierszom tam.",
    [UI_BINDS_SAME] = "Jak w grze",
    [UI_BINDS_RESET] = "Zresetuj wszystkie przypisania",
    [UI_BINDS_RESET_DESC] = "Powrót do domyślnych klawiszy i przycisków kontrolera. Układ przycisków powyżej znów obowiązuje: przypisane na nowo przyciski kontrolera zostają tam, gdzie je ustawiono, aż do tego resetu.",
    [UI_BIND_A] = "A", [UI_BIND_B] = "B", [UI_BIND_X] = "X", [UI_BIND_Y] = "Y",
    [UI_BIND_LCLICK] = "Kliknięcie lewej gałki", [UI_BIND_RCLICK] = "Kliknięcie prawej gałki", [UI_BIND_L] = "L",
    [UI_BIND_R] = "R", [UI_BIND_ZL] = "ZL", [UI_BIND_ZR] = "ZR", [UI_BIND_PLUS] = "Plus", [UI_BIND_MINUS] = "Minus",
    [UI_BIND_LEFT] = "Krzyżak w lewo", [UI_BIND_UP] = "Krzyżak w górę", [UI_BIND_RIGHT] = "Krzyżak w prawo",
    [UI_BIND_DOWN] = "Krzyżak w dół",
    [UI_BIND_LSTICK_LEFT] = "Ruch w lewo", [UI_BIND_LSTICK_UP] = "Ruch do przodu", [UI_BIND_LSTICK_RIGHT] = "Ruch w prawo",
    [UI_BIND_LSTICK_DOWN] = "Ruch do tyłu",
    [UI_BIND_RSTICK_LEFT] = "Kamera w lewo", [UI_BIND_RSTICK_UP] = "Kamera w górę", [UI_BIND_RSTICK_RIGHT] = "Kamera w prawo",
    [UI_BIND_RSTICK_DOWN] = "Kamera w dół",
    [UI_BIND_DESC_A] = "Interakcja, podnoszenie, rozmowa.", [UI_BIND_DESC_B] = "Bieg, anulowanie, powrót.",
    [UI_BIND_DESC_X] = "Skok.", [UI_BIND_DESC_Y] = "Atak.", [UI_BIND_DESC_LCLICK] = "Kucanie.",
    [UI_BIND_DESC_RCLICK] = "Widok z pierwszej osoby.", [UI_BIND_DESC_L] = "Umiejętności.",
    [UI_BIND_DESC_R] = "Rzut bronią.", [UI_BIND_DESC_ZL] = "Tarcza, namierzanie.", [UI_BIND_DESC_ZR] = "Łuk.",
    [UI_BIND_DESC_PLUS] = "Menu, ekwipunek.", [UI_BIND_DESC_MINUS] = "Mapa.",
    [UI_BIND_DESC_DPAD] = "Szybki wybór.",
    [UI_BIND_DESC_MOVE] = "Porusza DK jak lewa gałka. Lewa gałka kontrolera zawsze działa również.",
    [UI_BIND_DESC_CAMERA] = "Obraca kamerę jak prawa gałka. Mysz i prawa gałka kontrolera zawsze "
                            "działają również.",
    [UI_DKB_BIND_A] = "Skok. Zatwierdza wybór w menu.",
    [UI_DKB_BIND_B] = "Cios w dół. Cofa w menu.",
    [UI_DKB_BIND_X] = "Cios w górę.",
    [UI_DKB_BIND_Y] = "Cios do przodu lub zamach trzymanym fragmentem.",
    [UI_DKB_BIND_LCLICK] = "Użyj akcji kliknięcia lewej gałki przypisanej w sterowaniu Bananzy.",
    [UI_DKB_BIND_RCLICK] = "Użyj akcji kliknięcia prawej gałki przypisanej w sterowaniu Bananzy.",
    [UI_DKB_BIND_L] = "Przytrzymaj, aby gwizdnąć i pokazać drogę do celu.",
    [UI_DKB_BIND_R] = "Użyj Klapnięcia dłonią, aby zebrać pobliskie przedmioty i odkryć ukryte obiekty.",
    [UI_DKB_BIND_ZL] = "Turlaj się do przodu albo surfuj po gruncie, trzymając fragment terenu.",
    [UI_DKB_BIND_ZR] = "Chwyć fragment terenu lub rzuć trzymany fragment.",
    [UI_DKB_BIND_PLUS] = "Otwórz menu pauzy.",
    [UI_DKB_BIND_MINUS] = "Otwórz mapę.",
    [UI_DKB_BIND_LEFT] = "Przełącz na poprzednią odblokowaną formę Bananzy.",
    [UI_DKB_BIND_UP] = "Otwórz menu umiejętności.",
    [UI_DKB_BIND_RIGHT] = "Przełącz na następną odblokowaną formę Bananzy.",
    [UI_DKB_BIND_DOWN] = "Otwórz tryb fotograficzny, gdy jest dostępny.",
    [UI_DKB_BIND_MOVE] = "Poruszaj Donkey Konga w tym kierunku.",
    [UI_DKB_BIND_CAMERA] = "Obracaj kamerę w tym kierunku.",
    [UI_KEY_SPACE] = "Spacja", [UI_KEY_TAB] = "Tab", [UI_KEY_LSHIFT] = "Lewy Shift", [UI_KEY_LCTRL] = "Lewy Ctrl",
    [UI_KEY_UP] = "Strzałka w górę", [UI_KEY_DOWN] = "Strzałka w dół", [UI_KEY_LEFT] = "Strzałka w lewo",
    [UI_KEY_RIGHT] = "Strzałka w prawo",
    [UI_KEY_MOUSE_L] = "Lewy przycisk myszy", [UI_KEY_MOUSE_R] = "Prawy przycisk myszy", [UI_KEY_MOUSE_M] = "Środkowy przycisk myszy",
    [UI_KEY_MOUSE_X1] = "Przycisk myszy 4", [UI_KEY_MOUSE_X2] = "Przycisk myszy 5",
    [UI_KEY_ENTER] = "Enter", [UI_KEY_BACKSPACE] = "Backspace", [UI_KEY_RSHIFT] = "Prawy Shift",
    [UI_KEY_RCTRL] = "Prawy Ctrl", [UI_KEY_LALT] = "Alt", [UI_KEY_CAPSLOCK] = "Caps Lock", [UI_KEY_INSERT] = "Insert",
    [UI_KEY_DELETE] = "Delete", [UI_KEY_HOME] = "Home", [UI_KEY_END] = "End", [UI_KEY_PAGEUP] = "Page Up",
    [UI_KEY_PAGEDOWN] = "Page Down", [UI_KEY_NUM_FMT] = "Num %s",
    [UI_KEY_WHEEL_UP] = "Kółko w górę", [UI_KEY_WHEEL_DOWN] = "Kółko w dół",
    [UI_PAD_SOUTH] = "Dolny przycisk", [UI_PAD_EAST] = "Prawy przycisk", [UI_PAD_WEST] = "Lewy przycisk",
    [UI_PAD_NORTH] = "Górny przycisk", [UI_PAD_LSTICK] = "Lewa gałka", [UI_PAD_RSTICK] = "Prawa gałka",
    [UI_PAD_L] = "Lewy bumper", [UI_PAD_R] = "Prawy bumper", [UI_PAD_START] = "Start", [UI_PAD_BACK] = "Wstecz",
    [UI_PAD_DPAD_LEFT] = "Krzyżak w lewo", [UI_PAD_DPAD_UP] = "Krzyżak w górę", [UI_PAD_DPAD_RIGHT] = "Krzyżak w prawo",
    [UI_PAD_DPAD_DOWN] = "Krzyżak w dół", [UI_PAD_ZL] = "Lewy spust", [UI_PAD_ZR] = "Prawy spust",
    [UI_PAD_LPADDLE1] = "Lewy przycisk z tyłu", [UI_PAD_RPADDLE1] = "Prawy przycisk z tyłu",
    [UI_PAD_LPADDLE2] = "Lewy przycisk z tyłu 2", [UI_PAD_RPADDLE2] = "Prawy przycisk z tyłu 2", [UI_PAD_TOUCHPAD] = "Panel dotykowy",
    [UI_PAD_CROSS] = "Krzyżyk", [UI_PAD_CIRCLE] = "Kółko", [UI_PAD_SQUARE] = "Kwadrat", [UI_PAD_TRIANGLE] = "Trójkąt",

    [UI_MENU_MENU_LANG] = "Język ustawień", [UI_MENU_MENU_LANG_DESC] = "Ustawia język menu ustawień i nakładki z wydajnością. Domyślny systemowy podąża za "
                             "językiem systemu, jeśli menu go zawiera, a w przeciwnym razie używa angielskiego.",
    [UI_MENU_MENU_LANG_AUTO] = "Domyślny systemowy",
    [UI_MENU_THEME] = "Motyw menu", [UI_MENU_THEME_DK] = "Donkey Kong", [UI_MENU_THEME_CLASSIC] = "Klasyczny",
    [UI_MENU_THEME_DESC] = "Wybierz motyw Donkey Konga lub klasyczny motyw zielono-złoty.",
    [UI_MENU_HINT] = "Podpowiedź przy uruchomieniu", [UI_MENU_HINT_TEXT] = "F1 lub Minus + Plus: ustawienia i Zakończ grę",
    [UI_MENU_STALE_BUILD] = "Ta gra została zbudowana z wersją %s; instalator ma wersję %s. Uruchom instalator ponownie, aby zaktualizować grę.",
    [UI_MENU_HINT_DESC] = "Przez kilka sekund po uruchomieniu gry pokazuje, jak otworzyć menu ustawień.",

    [UI_MENU_ADV_WARNING] = "Te ustawienia służą do testów i rozwiązywania problemów. Zmieniaj je tylko wtedy, gdy wiesz, po co.",
    [UI_MENU_GROUP_SCHED] = "Szeregowanie", [UI_MENU_GROUP_SHADERS] = "Shadery i potoki",
    [UI_MENU_GROUP_TEXMEM] = "Tekstury i pamięć", [UI_MENU_GROUP_FIXES] = "Poprawki renderowania",
    [UI_MENU_GROUP_VULKAN] = "Vulkan", [UI_MENU_GROUP_DIAG] = "Diagnostyka",
    [UI_MENU_ASYNC_PREEMPT] = "Wywłaszczanie rdzenia wirtualnego",
    [UI_MENU_ASYNC_PREEMPT_DESC] = "Pozwala wątkowi gry przerwać inny wątek na tym samym rdzeniu wirtualnym.",
    [UI_MENU_PREEMPT_OFF] = "Wył.", [UI_MENU_PREEMPT_ON] = "Wł.", [UI_MENU_PREEMPT_INHERIT] = "Tylko dziedziczenie",
    [UI_MENU_REPLAY_ASYNC] = "Przygotowanie klatek GPU we własnym wątku",
    [UI_MENU_REPLAY_ASYNC_DESC] = "Przygotowuje klatki dla GPU w osobnym wątku zamiast w wątku gry. Dodaje do jednej klatki opóźnienia.",
    [UI_MENU_REPLAY_THREADS] = "Wątki zapisujące duże przebiegi renderowania",
    [UI_MENU_REPLAY_THREADS_DESC] = "Zapisuje wywołania rysowania dużych przebiegów renderowania w tylu wątkach naraz. Automatycznie używa 6 wątków przy 12 lub więcej procesorach logicznych i 4 przy 6 do 11 (na AMD tylko karty dedykowane, na sterowniku własnościowym lub RADV, gdzie to zmierzono); Wył. zapisuje je w jednym wątku. Szybsze w ruchliwych miejscach na procesorach z wieloma rdzeniami.",
    [UI_MENU_TIMER_1MS] = "Zegar Windows 1 ms",
    [UI_MENU_TIMER_1MS_DESC] = "Zwiększa rozdzielczość zegara systemowego do 1 ms, aby tempo klatek było równiejsze.",
    [UI_MENU_PIPE_WAIT] = "Obsługa oczekujących wywołań rysowania",
    [UI_MENU_PIPE_WAIT_DESC] = "Domyślna zachowuje obecne szeregowanie z zarezerwowanym wątkiem dla oczekujących wywołań rysowania; Stara (draw) używa poprzedniego szeregowania.",
    [UI_MENU_PIPE_WAIT_DEFAULT] = "Domyślna", [UI_MENU_PIPE_WAIT_DRAW] = "Stara (draw)",
    [UI_MENU_PIPE_SKIP] = "Wywołania rysowania pomijane w trakcie budowy potoku",
    [UI_MENU_PIPE_SKIP_DESC] = "Które wywołania rysowania są odrzucane zamiast czekać na swój potok.",
    [UI_MENU_PIPE_SKIP_STRICT] = "Ścisłe", [UI_MENU_PIPE_SKIP_ANY] = "Dowolne",
    [UI_MENU_PIPE_SKIP_FULLSCREEN] = "Przebiegi pełnoekranowe",
    [UI_MENU_LIB_PREBUILD] = "Wstępna budowa bibliotek etapów",
    [UI_MENU_LIB_PREBUILD_DESC] = "Buduje biblioteki etapów shaderów z wyprzedzeniem, w tle.",
    [UI_MENU_LIB_PREBUILD_THREADS] = "Wątki wstępnej budowy bibliotek etapów",
    [UI_MENU_LIB_PREBUILD_THREADS_DESC] = "Liczba wątków użytych do wstępnej budowy; Automatycznie dobiera liczbę na podstawie procesora.",
    [UI_MENU_PIPE_PREBUILD] = "Wstępna budowa potoków",
    [UI_MENU_PIPE_PREBUILD_DESC] = "Buduje znane potoki z wyprzedzeniem.",
    [UI_MENU_PREWARM_XLATE] = "Wstępne rozgrzanie tłumacza",
    [UI_MENU_PREWARM_XLATE_DESC] = "Wątki tłumaczące znane shadery przy starcie; Automatycznie bierze połowę wątków procesora, najwyżej 16.",
    [UI_MENU_GPL] = "Biblioteka potoków graficznych",
    [UI_MENU_GPL_DESC] = "Używa rozszerzenia bibliotek potoków Vulkan; wyłącz, jeśli sterownik działa z nim nieprawidłowo.",
    [UI_MENU_ASTC] = "Dekodowanie tekstur ASTC", [UI_MENU_ASTC_DESC] = "Gdzie dekodowane są skompresowane tekstury ASTC.",
    [UI_MENU_ASTC_AUTO] = "Automatycznie", [UI_MENU_ASTC_GPU] = "Shader GPU", [UI_MENU_ASTC_NATIVE] = "Natywnie",
    [UI_MENU_ASTC_CPU] = "CPU",
    [UI_MENU_MEMORY] = "Tryb pamięci GPU", [UI_MENU_MEMORY_DESC] = "Jak pamięć gry jest współdzielona z GPU.",
    [UI_MENU_MEMORY_AUTO] = "Automatycznie", [UI_MENU_MEMORY_IMPORT] = "Import", [UI_MENU_MEMORY_MIRROR] = "Mirror",
    [UI_MENU_MEMORY_VERIFY] = "Verify",
    [UI_MENU_TEX_ALIAS] = "Aliasowanie tekstur", [UI_MENU_TEX_ALIAS_DESC] = "Nowa tekstura utworzona w pamięci istniejącej tekstury zaczyna z jej zawartością zamiast z pustą.",
    [UI_MENU_TEX_VRAM_PRESSURE] = "Limit pamięci tekstur", [UI_MENU_TEX_VRAM_PRESSURE_DESC] = "Procent pamięci wideo, powyżej którego tekstury zwolnione przez grę są porzucane (wracają z dysku, gdy znów są potrzebne). 0 je zachowuje.",
    [UI_MENU_ASTC_BC] = "Kompresuj ASTC do BC3", [UI_MENU_ASTC_BC_DESC] = "Z dekoderem GPU: koduje zdekodowane tekstury ASTC ponownie do BC3, co zajmuje jedną czwartą pamięci wideo. Dla GPU z 4 GB pamięci lub mniej; tekstury wyglądają nieco bardziej blokowo.",
    [UI_MENU_LOD_GUARD] = "Ochrona LOD", [UI_MENU_LOD_GUARD_DESC] = "Zapobiega miganiu obiektów w złym miejscu lub płaskiemu tłu w oddali przez jedną klatkę, czekając, aż gra skończy przepisywać dane poziomu szczegółowości, zanim odczyta je GPU.",
    [UI_MENU_FIX_C0] = "Poprawka bufora stałych",
    [UI_MENU_FIX_C0_DESC] = "Wypełnia zarezerwowany przez sterownik bank stałych c0 (rozmiary pamięci, rozmiar dispatchu, rozmiar punktu, instancja bazowa) zamiast odczytywać zera.",
    [UI_MENU_FIX_ZERO] = "Zeruj nową pamięć GPU",
    [UI_MENU_FIX_ZERO_DESC] = "Nowe pule pamięci GPU zaczynają wypełnione zerami, tak jak pamięć Switcha.",
    [UI_MENU_LIST_RESTART] = "Restart prymitywów na listach",
    [UI_MENU_LIST_RESTART_DESC] = "Stosuje restart prymitywów z gry do wywołań rysowania list trójkątów, tak jak robi to Switch. Bez tego indeksy restartu są rysowane jako wierzchołki: długie rozciągnięte trójkąty, na przykład na mapie. Wymaga GPU z primitiveTopologyListRestart.",
    [UI_MENU_BIND_SKIP] = "Pomijaj powtórzone powiązania",
    [UI_MENU_BIND_SKIP_DESC] = "Optymalizacja: pomija powiązania, które się nie zmieniły.",
    [UI_MENU_SHADER_MEMO] = "Pamięć podręczna shaderów", [UI_MENU_SHADER_MEMO_DESC] = "Optymalizacja: zapamiętuje wyszukiwania shaderów.",
    [UI_MENU_PIPE_MEMO] = "Pamięć podręczna potoków", [UI_MENU_PIPE_MEMO_DESC] = "Optymalizacja: używa ponownie potoku poprzedniego wywołania rysowania, gdy jego stan się powtarza.",
    [UI_MENU_TEX_MEMO] = "Pamięć podręczna powiązań tekstur", [UI_MENU_TEX_MEMO_DESC] = "Optymalizacja: zapamiętuje deskryptory tekstur między wywołaniami rysowania.",
    [UI_MENU_DESC_TEMPLATE] = "Szablony deskryptorów",
    [UI_MENU_DESC_TEMPLATE_DESC] = "Optymalizacja: aktualizuje deskryptory zbiorczo.",
    [UI_MENU_PUSH_SKIP] = "Pomijaj powtórzone push constants",
    [UI_MENU_PUSH_SKIP_DESC] = "Optymalizacja: pomija push constants, które się nie zmieniły.",
    [UI_MENU_SPLIT_DRAWS] = "Wcześniejsze przekazanie pracy do GPU",
    [UI_MENU_SPLIT_DRAWS_DESC] = "Przekazuje pracę GPU porcjami co N wywołań rysowania między przebiegami, aby GPU zaczynało wcześniej; 0 to wyłącza.",
    [UI_MENU_VK_VALIDATION] = "Warstwa walidacji",
    [UI_MENU_VK_VALIDATION_DESC] = "Sprawdza każde wywołanie Vulkan i mocno spowalnia grę.",
    [UI_MENU_VK_VALIDATION_MISSING] = "Warstwa walidacji nie jest zainstalowana.",
    [UI_MENU_VK_DYN_VERTEX] = "Dynamiczny stan wierzchołków",
    [UI_MENU_VK_DYN_VERTEX_DESC] = "Wymusza włączenie lub wyłączenie dynamicznego wejścia wierzchołków; wartość domyślna zależy od GPU.",
    [UI_MENU_VK_DYN_A2C] = "Dynamiczne alpha to coverage",
    [UI_MENU_VK_DYN_A2C_DESC] = "Wymusza włączenie lub wyłączenie dynamicznego alpha to coverage. Domyślnie: wyłączone na sterowniku AMD dla RDNA 2 i "
                                "starszych, który z tą opcją rysuje postacie na czarno, a gdzie indziej włączone.",
    [UI_MENU_VK_SUBGROUP_PIN] = "Przypnij rozmiar subgrupy", [UI_MENU_VK_SUBGROUP_PIN_DESC] = "Ustala rozmiar subgrupy shadera.",
    [UI_MENU_TRACE] = "Dziennik wydajności", [UI_MENU_TRACE_DESC] = "Zapisuje czasy klatek do pliku.",
    [UI_MENU_FLIGHT] = "Rejestrator lotu",
    [UI_MENU_FLIGHT_DESC] = "Przechowuje krótką historię i zapisuje ją, gdy klatka się zawiesi.",
    [UI_MENU_FLIGHT_SPIKE_MS] = "Próg zawieszenia (ms)",
    [UI_MENU_FLIGHT_SPIKE_MS_DESC] = "Czas klatki uznawany za zawieszenie.",
    [UI_MENU_INPUT_RECORD] = "Nagrywanie wejścia",
    [UI_MENU_INPUT_RECORD_DESC] = "Zapisuje twoje działania na wejściu do pliku na potrzeby zgłoszeń błędów.",
    [UI_MENU_OPEN_LOG] = "Otwórz folder dzienników", [UI_MENU_OPEN_LOG_DESC] = "Pokazuje folder z plikami dziennika.",
    [UI_MENU_COPY_INFO] = "Kopiuj informacje o systemie",
    [UI_MENU_COPY_INFO_DESC] = "Kopiuje do schowka informacje o GPU, sterowniku, CPU, RAM i zmienionych ustawieniach.",
    [UI_MENU_SAVE_REPORT] = "Zapisz zgłoszenie błędu",
    [UI_MENU_SAVE_REPORT_DESC] = "Zapisuje archiwum zip z informacjami o systemie, dziennikami i ustawieniami w folderze reports obok dkb.exe i je pokazuje. Dołącz je do zgłoszenia na GitHubie.",
    [UI_MENU_SAVE_REPORT_DONE] = "Zapisano",
    [UI_MENU_COPY_INFO_DONE] = "Skopiowano", [UI_MENU_ACTION_FAILED] = "nie udało się",
    [UI_MENU_RESET] = "Przywróć wszystkie ustawienia domyślne", [UI_MENU_RESET_DESC] = "Dotyczy wszystkich kart.",
    [UI_MENU_RESET_CONFIRM] = "Przywrócić wartość domyślną każdego ustawienia?", [UI_MENU_RESET_YES] = "Przywróć",
    [UI_MENU_RESET_NO] = "Anuluj",
    [UI_MENU_TAB_MODS] = "Mody",
    [UI_MENU_MODS_NOTE] = "Zmiany zadziałają przy następnym uruchomieniu. Kliknij mod lub naciśnij A, aby go włączyć lub wyłączyć; lewo i prawo zmieniają jego miejsce w kolejności, a pierwszy mod wygrywa tam, gdzie dwa mają ten sam plik.",
    [UI_MENU_MODS_EMPTY] = "Nie ma jeszcze modów. Umieść każdy mod w osobnym folderze wewnątrz folderu mods obok dkb.exe (Otwórz folder modów poniżej), a potem uruchom grę ponownie. Zobacz docs/mods.md.",
    [UI_MENU_MODS_OFF] = "Mody są wyłączone (DKB_ROMFS_MODS=0).",
    [UI_MENU_MODS_OPEN] = "Otwórz folder modów",
    [UI_MENU_MODS_OPEN_DESC] = "Pokazuje folder mods obok dkb.exe i tworzy go, jeśli go brakuje.",
    [UI_MENU_MODS_LOOSE] = "Luźne pliki",
    [UI_MENU_MODS_BY] = "autor: %s", [UI_MENU_MODS_FILES] = "plików: %u",
    [UI_MENU_MODS_OVERRIDDEN] = "%u nadpisanych przez wyższe mody",
    [UI_MENU_MODS_PATCHES] = "łatki kodu wymagają instalatora",
    [UI_MENU_MODS_DETAIL] = "%u zastępuje, %u dodaje. Folder: %s (układ %s).",
    [UI_MENU_TAB_DEBUG] = "Debugowanie",
    [UI_MENU_DBG_NOTE] = "Do testów i zgłoszeń błędów: pokazane, bo debug_menu jest włączone w dkb.ini (lub DKB_DEBUG_MENU=1). Zmiana przełącznika tutaj może spowolnić grę lub zmniejszyć jej stabilność.",
    [UI_MENU_DBG_GROUP_LIVE] = "Liczby na żywo",
    [UI_MENU_DBG_GROUP_SWITCHES] = "Przełączniki debugowania",
    [UI_MENU_DBG_GROUP_ACTIONS] = "Raport",
    [UI_MENU_DBG_FPS] = "Liczba klatek",
    [UI_MENU_DBG_FRAME] = "Czas klatki",
    [UI_MENU_DBG_REPLAY] = "Czas odtwarzania",
    [UI_MENU_DBG_DRAWS] = "Wywołań rysowania na klatkę",
    [UI_MENU_DBG_PIPES_BUILT] = "Zbudowane potoki",
    [UI_MENU_DBG_PIPES_QUEUED] = "Potoki w kolejce",
    [UI_MENU_DBG_PIPES_DESC] = "Potoki graficzne zbudowane od pierwszego otwarcia tej karty w tej sesji (liczniki działają, gdy ta karta lub pełna nakładka jest pokazana).",
    [UI_MENU_DBG_COUNTER_DESC] = "Tylko do odczytu; odświeżane, gdy ta karta jest otwarta.",
    [UI_MENU_DBG_STALLS] = "Zacięcia",
    [UI_MENU_DBG_STALLS_DESC] = "Ile razy watchdog zacięć nie wykrył żadnej wyświetlonej klatki przez czas zrzutu zacięcia; każde ma zrzut w dzienniku.",
    [UI_MENU_DBG_PROFILE] = "Profil urządzenia",
    [UI_MENU_DBG_MODS] = "Aktywne mody",
    [UI_MENU_DBG_BUILD] = "Wersja gry",
    [UI_MENU_DBG_FIX_VS_FAULT] = "Pomijanie Light-quad",
    [UI_MENU_DBG_FIX_VS_FAULT_ALL] = "Wszystkie GPU",
    [UI_MENU_DBG_FIX_VS_FAULT_DESC] = "Pominięcie etapu wierzchołków, który powoduje błąd na GPU NVIDIA podczas zejścia w Snow World (docs/dkb-testing.md). Wszystkie GPU uruchamia je wszędzie, aby porównać utratę urządzenia na AMD.",
    [UI_MENU_DBG_STALL_DUMP] = "Czas zrzutu zacięcia",
    [UI_MENU_DBG_STALL_DUMP_DESC] = "Sekundy bez wyświetlonej klatki, po których dziennik dostaje zrzut harmonogramu. 0 to wyłącza.",

    [UI_MENU_OV_FPS] = "%.0f FPS", [UI_MENU_OV_FPS_FG] = "%.0f (%.0f) FG", [UI_MENU_OV_FRAME_MS] = "%.1f ms", [UI_MENU_OV_GAME_PCT] = "gra %.0f%%",
    [UI_MENU_OV_MAX_MS] = "maks. %.1f ms",
    [UI_MENU_OV_GPU] = "GPU", [UI_MENU_OV_CPU] = "CPU", [UI_MENU_OV_RAM] = "RAM", [UI_MENU_OV_VRAM] = "VRAM",
    [UI_MENU_OV_TEMP] = "Temperatura", [UI_MENU_OV_POWER] = "Moc", [UI_MENU_OV_CLOCK] = "Taktowanie",
    [UI_MENU_OV_NONE] = "-",
    [UI_MENU_OV_REPLAY] = "Przygotowanie klatki GPU", [UI_MENU_OV_GPU_TIME] = "Zajętość GPU na klatkę",
    [UI_MENU_OV_PIPE_WAIT] = "Oczekiwanie na potoki",
    [UI_MENU_OV_SHADER_WAIT] = "Oczekiwanie na shadery", [UI_MENU_OV_TEX_UPLOADS] = "Wysyłanie tekstur",
    [UI_MENU_OV_PART_GAME] = "Gra", [UI_MENU_OV_PART_TEX] = "Oczekiwanie na tekstury", [UI_MENU_OV_PART_FENCE] = "Oczekiwanie na GPU",
    [UI_MENU_OV_PART_PRESENT] = "Oczekiwanie na wyświetlenie", [UI_MENU_OV_PART_PACE] = "Limit klatek",
    [UI_MENU_OV_FMT_PCT] = "%.0f%%", [UI_MENU_OV_FMT_TEMP] = "%.0f °C", [UI_MENU_OV_FMT_POWER] = "%.0f W",
    [UI_MENU_OV_FMT_MHZ] = "%.0f MHz", [UI_MENU_OV_FMT_GB] = "%.1f GB", [UI_MENU_OV_FMT_GB_OF] = "/ %.1f GB",
    [UI_MENU_OV_GAME_GB] = "gra %.1f GB", [UI_MENU_OV_FMT_MS] = "%.2f ms", [UI_MENU_OV_PER_FRAME] = "%.1f na klatkę",
    [UI_MENU_OV_WINDOW] = "Okno", [UI_MENU_OV_OUTPUT] = "Obraz gry", [UI_MENU_OV_SCENE] = "Scena 3D",
    [UI_MENU_OV_SCALING] = "Skalowanie", [UI_MENU_OV_LIMIT] = "Limit klatek", [UI_MENU_OV_PRESENT] = "Wyświetlanie",
    [UI_MENU_OV_GAME_TIMING] = "Czas gry",
    [UI_MENU_OV_FMT_SIZE] = "%ux%u", [UI_MENU_OV_FMT_SCENE] = "%ux%u, %.0f%%",
    [UI_MENU_OV_FMT_UPSCALE] = "%ux%u -> %ux%u",
    [UI_MENU_OV_NO_UPSCALER] = "bez skalowania",
    [UI_MENU_OV_FMT_SHARP] = "%s, ostrość %d%%", [UI_MENU_OV_SCALE_NONE] = "brak (1:1)",
    [UI_MENU_OV_SCALE_BILINEAR] = "dwuliniowe",
};

// Thai menu text.
static const char *const text_th[UI_TEXT_COUNT] = {
    [UI_MENU_SPLASH_STARTING] = "กำลังเริ่มต้น", [UI_MENU_SPLASH_SHADERS] = "กำลังเตรียมเชเดอร์",
    [UI_MENU_SPLASH_PIPELINES] = "กำลังสร้างไปป์ไลน์", [UI_MENU_SPLASH_GAME] = "กำลังเริ่มเกม",
    [UI_MENU_SPLASH_COUNT_SHADERS] = "เชเดอร์ %s จาก %s", [UI_MENU_SPLASH_COUNT_PIPELINES] = "ไปป์ไลน์ %s จาก %s",
    [UI_MENU_SPLASH_LEFT_SECONDS] = "ขั้นตอนนี้เหลืออีกประมาณ %d วินาที",
    [UI_MENU_SPLASH_LEFT_MINUTES] = "ขั้นตอนนี้เหลืออีกประมาณ %d นาที",
    [UI_MENU_SPLASH_VERSION] = "v%s  \xc2\xb7  เกม %s",
    [UI_MENU_SPLASH_TIP_FULLSCREEN] = "กด F11 เพื่อสลับระหว่างโหมดหน้าต่างกับเต็มจอ",
    [UI_MENU_SPLASH_TIP_SETTINGS] = "ในเกม กด F1 หรือ Esc เพื่อเปิดการตั้งค่า หรือจะกดปุ่ม Home บนจอยก็ได้",
    [UI_MENU_SPLASH_TIP_OVERLAY] = "ในเกม กด F10 เพื่อแสดงข้อมูลประสิทธิภาพ",
    [UI_MENU_SPLASH_TIP_GRAPHICS] = "ตัวขยายภาพและ HDR อยู่ในแท็บกราฟิกของการตั้งค่า",
    [UI_MENU_SPLASH_TIP_FRAME_RATE] = "ขีดจำกัดเฟรมเรตและการสร้างเฟรมอยู่ในแท็บการแสดงผลของการตั้งค่า",
    [UI_MENU_SPLASH_TIP_REMAP] = "ปรับปุ่มและคีย์ใหม่ได้ในแท็บควบคุมของการตั้งค่า",
    [UI_MENU_SPLASH_TIP_KEPT] = "สิ่งที่เตรียมไว้ตอนนี้จะถูกเก็บไว้ ครั้งต่อไปจึงเริ่มได้เร็วขึ้น",
    [UI_MENU_SPLASH_TIP_TABS] = "ในการตั้งค่า กด Q และ E เพื่อสลับระหว่างแท็บ",
    [UI_MENU_PAD_DEVICE] = "อุปกรณ์ควบคุม", [UI_MENU_PAD_DEVICE_AUTO_FMT] = "อัตโนมัติ: %s",
    [UI_MENU_PAD_DEVICE_DESC] = "เลือกคอนโทรลเลอร์ที่จะใช้ การเปลี่ยนแปลงมีผลทันที\n\n"
        "เมื่อปิดโหมดเล่นร่วม คอนโทรลเลอร์ที่เพิ่งเชื่อมต่อจะรับช่วงเป็นผู้เล่น 1 ได้ หากคอนโทรลเลอร์ที่ใช้อยู่หลุดการเชื่อมต่อ "
        "คอนโทรลเลอร์อื่นที่พร้อมใช้งานจะเข้ามาแทน\n\n"
        "ตัวเลือกที่เลือกเองมีผลทันที โหมดเล่นคนเดียวและโหมดเล่นร่วมจะบันทึกการกำหนดผู้เล่น 1 แยกกัน "
        "อัตโนมัติจะเริ่มด้วยคอนโทรลเลอร์ที่พร้อมใช้งาน\n\n"
        "ยังใช้คีย์บอร์ดและเมาส์ได้ตามปกติ",
    [UI_MENU_COOP] = "เล่นร่วม",
    [UI_MENU_COOP_DESC] = "เปิด: คอนโทรลเลอร์ตัวที่สองที่เชื่อมต่ออยู่เล่นเป็นผู้เล่น 2 ได้\n\n"
        "ปิด: คอนโทรลเลอร์ที่เพิ่งเชื่อมต่อจะรับช่วงเป็นผู้เล่น 1 ได้ ให้เชื่อมต่อคอนโทรลเลอร์ที่เชื่อมต่ออยู่ใหม่ หรือเลือกในอุปกรณ์ควบคุม",
    [UI_MENU_PAD2_DEVICE] = "คอนโทรลเลอร์ผู้เล่น 2",
    [UI_MENU_PAD2_DEVICE_DESC] = "อัตโนมัติจะใช้คอนโทรลเลอร์ที่พร้อมใช้งาน หากกำหนดเอง จะสงวนคอนโทรลเลอร์นั้นไว้ให้ผู้เล่น 2 "
        "เมื่อมีคอนโทรลเลอร์อื่นเล่นเป็นผู้เล่น 1 ได้ หากกำหนดคอนโทรลเลอร์ตัวเดียวกันทั้งสองฝั่ง ผู้เล่น 1 จะมาก่อน",
    [UI_MENU_PAD2_NEEDS_COOP] = "ต้องเปิดโหมดเล่นร่วม",
    [UI_MENU_PAD_SHORTCUTS] = "ปุ่มลัดคอนโทรลเลอร์",
    [UI_MENU_PAD_SHORTCUTS_DESC] = "เปิด: กด Plus + Minus หรือปุ่ม Guide/Home เพื่อเปิดการตั้งค่า กด L3 + R3 เพื่อเปลี่ยนโหมดข้อมูลประสิทธิภาพ\n\n"
        "ปิด: คอนโทรลเลอร์ไม่มีปุ่มลัด และทุกปุ่มจะส่งไปที่เกม (มีประโยชน์บน Steam Deck ซึ่งปุ่มลัดของตัวเครื่องใช้ปุ่มเหล่านี้) "
        "ยังกด F1 บนคีย์บอร์ดเพื่อเปิดการตั้งค่าได้",
    [UI_MENU_PAD_FULLSCREEN_HOLD] = "ปุ่มลัดกดค้างเพื่อเต็มจอ",
    [UI_MENU_PAD_FULLSCREEN_HOLD_DESC] = "ปิด: กด Plus + Minus เพื่อเปิดหรือปิดการตั้งค่า\n\n"
        "เปิด: กด Plus + Minus ค้างไว้ 0.5 วินาทีเพื่อสลับเต็มจอแทน\n\n"
        "ปุ่ม Guide/Home และ F1 บนคีย์บอร์ดยังใช้ได้ทั้งสองโหมด",
    [UI_MENU_SHORTCUT_SETTINGS_COMBO_DESC] = "กดปุ่ม Plus และ Minus ที่แสดงอยู่พร้อมกันเพื่อเปิดหรือปิดการตั้งค่า\n\n"
        "ปุ่มลัดนี้เปลี่ยนตามการกำหนดปุ่มปัจจุบัน\n\nปุ่มบนคีย์บอร์ดที่ใช้แทนกันได้: F1",
    [UI_MENU_SHORTCUTS] = "ปุ่มลัด",
    [UI_MENU_SHORTCUT_READONLY] = "ปุ่มลัด (อ่านอย่างเดียว)",
    [UI_MENU_SHORTCUT_SETTINGS] = "เปิดเมนูการตั้งค่า",
    [UI_MENU_SHORTCUT_SETTINGS_DESC] = "กดปุ่ม Guide หรือ Home เพื่อเปิดหรือปิดการตั้งค่า\n\nปุ่มบนคีย์บอร์ดที่ใช้แทนกันได้: F1\n\n"
        "ไคลเอนต์หรือระบบปฏิบัติการต้องส่งปุ่มนี้มาที่เกม",
    [UI_MENU_SHORTCUT_FULLSCREEN] = "สลับเต็มจอ",
    [UI_MENU_SHORTCUT_FULLSCREEN_DESC] = "กดปุ่มที่แสดงอยู่ทั้งสองปุ่มค้างพร้อมกัน 0.5 วินาทีเพื่อสลับเต็มจอ\n\n"
        "ปล่อยทั้งสองปุ่มก่อนจะทำซ้ำ\n\nปุ่มบนคีย์บอร์ดที่ใช้แทนกันได้: F11",
    [UI_MENU_SHORTCUT_PERFORMANCE] = "สลับข้อมูลประสิทธิภาพ",
    [UI_MENU_SHORTCUT_PERFORMANCE_DESC] = "กดปุ่มกดก้านอนาล็อกทั้งสองข้างพร้อมกันเพื่อเปลี่ยนโหมดข้อมูลประสิทธิภาพ: ปิด, FPS, เต็ม แล้วเป็นแยกส่วน\n\n"
        "ปุ่มลัดนี้เปลี่ยนตามการกำหนดปุ่มกดก้านอนาล็อกปัจจุบัน\n\nปุ่มบนคีย์บอร์ดที่ใช้แทนกันได้: F10",
    [UI_MENU_PAD_CONNECTED] = "เชื่อมต่อแล้ว",
    [UI_MENU_PAD_WAITING] = "เชื่อมต่อคอนโทรลเลอร์เพื่อเล่นต่อ",
    [UI_MENU_PAD_NONE] = "ไม่มีคอนโทรลเลอร์ที่เชื่อมต่อ",
    [UI_MENU_PAD_SAVED] = "คอนโทรลเลอร์ที่บันทึกไว้",
    SWKBD("ป้อนข้อความ", "ใส่ชื่อ", "ม้า", "ตกลง", "ยกเลิก", "คอนโทรลเลอร์: A = ตกลง, B = ยกเลิก"),

    [UI_MENU_TITLE] = "การตั้งค่า",
    [UI_MENU_TAB_DISPLAY] = "การแสดงผล", [UI_MENU_TAB_GRAPHICS] = "กราฟิก",
    [UI_MENU_TAB_GAME] = "เกม", [UI_MENU_TAB_SOUND] = "เสียง",
    [UI_MENU_TAB_CONTROLS] = "ควบคุม", [UI_MENU_TAB_MENU] = "เมนู", [UI_MENU_TAB_ADVANCED] = "ขั้นสูง",
    [UI_MENU_TAB_AMIIBO] = "amiibo",
    [UI_MENU_CONTINUE] = "เล่นต่อ", [UI_MENU_QUIT] = "ออกจากเกม",
    [UI_MENU_ON] = "เปิด", [UI_MENU_OFF] = "ปิด", [UI_MENU_AUTO] = "อัตโนมัติ", [UI_MENU_IS_DEFAULT] = "ค่าเริ่มต้น",
    [UI_MENU_AFTER_RESTART] = "ต้องรีสตาร์ท", [UI_MENU_SET_BY_ENV] = "ถูกล็อกโดยตัวแปรสภาพแวดล้อม",
    [UI_MENU_SAVE_FAILED] = "บันทึกการตั้งค่าไม่ได้",
    [UI_MENU_VERSION] = "DKB Recomp %s, เกม %s",
    [UI_MENU_SUPPORT] = "สนับสนุนโปรเจกต์: ko-fi.com/lucasblippng",

    [UI_MENU_FULLSCREEN] = "เต็มจอ", [UI_MENU_FULLSCREEN_DESC] = "แสดงเกมเต็มหน้าจอ กด F11 เพื่อสลับ",
    [UI_MENU_WINDOW_MODE] = "โหมดหน้าต่าง",
    [UI_MENU_WINDOW_MODE_DESC] = "กด F11 เพื่อสลับระหว่างโหมดหน้าต่างกับโหมดเต็มจอที่ใช้ล่าสุด",
    [UI_MENU_WINDOW_MODE_WINDOWED] = "หน้าต่าง", [UI_MENU_WINDOW_MODE_BORDERLESS] = "ไร้ขอบ",
    [UI_MENU_WINDOW_MODE_FULLSCREEN] = "เต็มจอ",
    [UI_MENU_WINDOW_SIZE] = "ขนาดหน้าต่าง", [UI_MENU_WINDOW_SIZE_DESC] = "กำหนดขนาดหน้าต่างบนเดสก์ท็อปในโหมดหน้าต่าง",
    [UI_MENU_WINDOW_SIZE_CUSTOM] = "กำหนดเอง",
    [UI_MENU_WINDOWED_ONLY] = "ใช้ได้เฉพาะในโหมดหน้าต่าง",
    [UI_MENU_PRESENT] = "การซิงค์เฟรม", [UI_MENU_PRESENT_DESC] = "V-Sync จะรอให้จอรีเฟรชก่อน\n"
                             "Mailbox จะแสดงเฟรมที่เสร็จล่าสุดในทุกการรีเฟรม หากรองรับ\n"
                             "Immediate จะส่งเฟรมทันทีที่พร้อม และอาจทำให้ภาพฉีกขาด",
    [UI_MENU_PRESENT_MAILBOX] = "Mailbox", [UI_MENU_PRESENT_VSYNC] = "V-Sync", [UI_MENU_PRESENT_IMMEDIATE] = "Immediate",
    [UI_MENU_PRESENT_IN_USE] = "ใช้อยู่: %s",
    [UI_MENU_FRAME_GEN] = "การสร้างเฟรม (ทดลอง)",
    [UI_MENU_FRAME_GEN_DESC] = "แสดงเฟรมที่สร้างขึ้นระหว่างทุกสองเฟรมของเกม เพื่อให้การเคลื่อนไหวลื่นขึ้น แลกกับความหน่วงของการควบคุมเล็กน้อย "
                               "การเคลื่อนไหวที่เร็วและการตัดฉากอาจเห็นภาพผิดเพี้ยน\n\n"
                               "ปิด: ใช้เฉพาะเฟรมของเกม ไม่เพิ่มความหน่วง อัตโนมัติ: หนึ่งเฟรมต่อการรีเฟรมของจอ "
                               "โดยแสดงช้ากว่าเฟรมของเกมหนึ่งเฟรม 2x ถึง 8x: จำนวนเฟรมตามที่เลือกต่อหนึ่งเฟรมของเกม และไม่เกินที่จอแสดงได้\n\n"
                               "ต้องตั้งการซิงค์เฟรมเป็น Mailbox หรือ Immediate "
                               "เฟรมที่สร้างจะถูกข้ามหลังเกิดอาการกระตุก และเมื่อเฟรมถัดไปของเกมพร้อมแล้ว",
    [UI_MENU_FRAME_GEN_2X] = "2x", [UI_MENU_FRAME_GEN_3X] = "3x", [UI_MENU_FRAME_GEN_4X] = "4x", [UI_MENU_FRAME_GEN_5X] = "5x",
    [UI_MENU_FRAME_GEN_6X] = "6x", [UI_MENU_FRAME_GEN_7X] = "7x", [UI_MENU_FRAME_GEN_8X] = "8x",
    [UI_MENU_FRAME_GEN_VSYNC] = "ไม่ทำงานเมื่อใช้ V-Sync",
    [UI_MENU_FRAME_GEN_BY] = "สร้างเฟรมโดย",
    [UI_MENU_FRAME_GEN_BY_DESC] = "ในตัวสร้างเฟรมจากภาพเพียงอย่างเดียว AMD FSR 3.1 ใช้ความลึกและการเคลื่อนไหวของฉาก "
                                  "รวมถึงออปติคัลโฟลว์ด้วย ซึ่งใช้เวลา GPU มากกว่า NVIDIA DLSS ใช้ข้อมูลชุดเดียวกันกับ DLSS Frame Generation "
                                  "บน RTX 40 ขึ้นไป (NGX เป็นผู้ตัดสิน; เฉพาะ Windows) "
                                  "ทั้งสองแบบสร้างได้เฉพาะเฟรม 2x\n\n"
                                  "ทั้งสองแบบต้องใช้ตัวขยายภาพแบบเทมพอรัล (DLSS, FSR 3.1 หรือ FSR 4) โดยวาดภาพ 3D ที่ขนาดเล็กกว่าขนาดเอาต์พุต "
                                  "เฟรมที่สร้างไม่ได้จะใช้เฟรมจากตัวสร้างในตัวแทน\n\n"
                                  "AMD FSR 4 (ML) สร้างเฟรมด้วยการสร้างเฟรมแบบแมชชีนเลิร์นนิงของ AMD จากแพ็กที่คุณสร้างเอง "
                                  "จากไลบรารีของ AMD ที่คุณมี (docs/dkb-framegen.md) ต้องใช้ตัวขยายภาพแบบเดียวกัน และ "
                                  "ต้องรีสตาร์ทหลังเลือกครั้งแรก",
    [UI_MENU_FRAME_GEN_BUILTIN] = "ในตัว", [UI_MENU_FRAME_GEN_FSR3] = "AMD FSR 3.1", [UI_MENU_FRAME_GEN_FSR4] = "AMD FSR 4 (ML)",
    [UI_MENU_FRAME_GEN_DLSS] = "NVIDIA DLSS",
    [UI_MENU_FRAME_GEN_BY_NEEDS] = "ต้องใช้ DLSS, FSR 3.1 หรือ FSR 4 โดยวาดภาพ 3D ที่ขนาดเล็กกว่าขนาดเอาต์พุต",
    [UI_MENU_MIRROR_BUDGET] = "ขีดจำกัดหน่วยความจำมิเรอร์",
    [UI_MENU_MIRROR_BUDGET_DESC] = "เพดานของหน่วยความจำวิดีโอที่สำเนาของหน่วยความจำเกม (โหมดหน่วยความจำ GPU: มิเรอร์) ใช้รวมกัน "
                                   "เพื่อให้เหลือที่สำหรับเท็กซ์เจอร์บนการ์ดที่มีหน่วยความจำน้อย "
                                   "อัตโนมัติอนุญาตหนึ่งในสี่ของการ์ด ไม่เกิน 3 GiB และหนึ่งในแปดสำหรับการ์ด 4.5 GiB หรือน้อยกว่า "
                                   "สำเนาที่ถูกปฏิเสธจะให้ GPU อ่านจากหน่วยความจำระบบแทน ลองใช้เมื่อเกมช้าลงหลังเล่นไปสักพักบนการ์ดที่มี 8 GB หรือน้อยกว่า",
    [UI_MENU_MIRROR_BUDGET_NONE] = "ไม่จำกัด", [UI_MENU_FMT_MIB] = "%s MiB",
    [UI_MENU_LOD_BIAS] = "รายละเอียดเท็กซ์เจอร์เมื่อขยายภาพ (ทดลอง)",
    [UI_MENU_LOD_BIAS_AMD] = "กฎของ AMD",
    [UI_MENU_LOD_BIAS_DESC] = "เมื่อใช้ FSR 3.1, FSR 4 หรือ DLSS และความละเอียดฉาก 3D ไม่ใช่เต็ม เท็กซ์เจอร์จะถูกเลือกตามภาพขนาดเล็กและยังนุ่มอยู่หลังขยายภาพ\n\n"
                              "ปิด: ใช้รายละเอียดเท็กซ์เจอร์ของเกม อัตโนมัติ: เลือกเท็กซ์เจอร์ตามขนาดที่ขยายแล้ว พื้นผิวและตัวอักษรจึงคมขึ้น "
                              "ลวดลายละเอียดอาจพร่ามากขึ้น กฎของ AMD: คมกว่าอัตโนมัติหนึ่งระดับ ตามที่เอกสาร FSR ของ AMD แนะนำ "
                              "ลวดลายละเอียดอาจพร่ามากขึ้นอีก ไม่มีผลเมื่อใช้ตัวขยายภาพของเกม\n\nมีผลหลังรีสตาร์ท",
    [UI_MENU_GPU] = "การ์ดจอ", [UI_MENU_GPU_DESC] = "เลือกการ์ดจอที่ใช้รันเกม ใช้อัตโนมัติ เว้นแต่ต้องการเลือกการ์ดใบใดใบหนึ่งโดยเฉพาะ",
    [UI_MENU_GPU_AUTO] = "อัตโนมัติ",
    [UI_MENU_PERF_OVERLAY] = "ข้อมูลประสิทธิภาพ",
    [UI_MENU_PERF_OVERLAY_DESC] = "แสดง FPS ที่มุมขวาบน ตัวนับจะแสดงเป็นตัวเลขใหญ่ไม่มีพื้นหลัง เต็มจะแสดงกราฟเวลาเฟรมและสถิติฮาร์ดแวร์ด้วย "
                                  "แยกส่วนจะแบ่งแต่ละเฟรมในกราฟเป็นส่วนต่าง ๆ: งานของเกมเอง การเตรียมเฟรมของ GPU "
                                  "การรอแยกตามสิ่งที่รอ และขีดจำกัดเฟรมเรต กด F10 เพื่อเปลี่ยนโหมด",
    [UI_MENU_PERF_OFF] = "ปิด", [UI_MENU_PERF_FPS] = "FPS", [UI_MENU_PERF_FULL] = "เต็ม", [UI_MENU_PERF_BREAKDOWN] = "แยกส่วน",
    [UI_MENU_PERF_COUNTER] = "ตัวนับ",
    // printf format of the overlay line in FPS mode: the frame rate
    [UI_PERF_LINE_FPS] = "%.0f fps",
    [UI_PERF_LINE_FPS_FG] = "%.0f fps (%.0f) FG",
    // the small label beside the number in Counter mode
    [UI_PERF_FPS_LABEL] = "FPS",
    [UI_MENU_RESOLUTION_GROUP] = "ความละเอียด",
    [UI_MENU_DISPLAY_OUTPUT] = "เอาต์พุตการแสดงผล",
    [UI_MENU_RENDER_OPTIONS] = "ตัวเลือกการเรนเดอร์",
    [UI_MENU_OUTPUT_RES] = "ความละเอียดการเรนเดอร์",
    [UI_MENU_ULTRAWIDE] = "อัลตราไวด์",
    [UI_MENU_ENABLE_ULTRAWIDE] = "เปิดอัลตราไวด์",
    [UI_MENU_ULTRAWIDE_DESC] = "ขยายมุมมองของเกมสำหรับจอ 21:9 และ 32:9",
    [UI_MENU_WIDE_RES] = "ความละเอียดการเรนเดอร์",
    [UI_MENU_WIDE_RES_DESC] = "กำหนดความละเอียดของภาพเกมก่อนปรับขนาดให้พอดีกับจอของคุณ "
                             "ความละเอียดสูงขึ้นอาจคมขึ้นแต่ใช้พลัง GPU และหน่วยความจำวิดีโอมากขึ้น\n\n"
                             "เปิดอัลตราไวด์เพื่อใช้ตัวเลือก 21:9 และ 32:9",
    [UI_MENU_HUD_POSITION] = "ตำแหน่ง HUD",
    [UI_MENU_HUD_POSITION_DESC] = "วางส่วนแสดงผลตามมุมให้ชิดขอบจอ หรือให้อยู่ในพื้นที่ 16:9 ตรงกลาง "
                                 "เมนูและเครื่องหมายเล็งจะอยู่ตรงกลางเสมอ",
    [UI_MENU_HUD_EDGES] = "ขอบจอ", [UI_MENU_HUD_CENTERED] = "ตรงกลาง (16:9)",
    [UI_MENU_WIDE_DISABLED] = "เปิดอัลตราไวด์ก่อน",
    [UI_MENU_OUTPUT_RES_DESC] = "ขนาดที่เกมใช้วาดภาพและส่วนติดต่อผู้ใช้ เมื่อเกิน 1920 x 1080 เกมจะใช้ "
                                "หน่วยความจำวิดีโอและเวลา GPU มากขึ้น ขนาดที่กว้างขึ้น (21:9) จะขยายมุมมองของกล้องและย้าย "
                                "HUD ไปที่มุมจอ ขนาดที่สูงขึ้น (16:10, Steam Deck) จะย้ายไปที่ขอบบน "
                                "และขอบล่าง",
    [UI_MENU_RENDER_SCALE] = "สเกลการเรนเดอร์ 3D",
    [UI_MENU_RENDER_SCALE_DESC] = "ขนาดของฉาก 3D เทียบกับความละเอียดของเกม FSR ของเกมจะปรับขนาดให้ได้ "
                                  "ตามนั้น เกิน 100 % จะทำให้ขอบเรียบขึ้น (ซูเปอร์แซมพลิง) แต่ใช้ GPU สูงมาก",
    [UI_MENU_RENDER_SCALE_GAME] = "ตามเกม (83 %)",
    [UI_MENU_SCENE_RES] = "ความละเอียดฉาก 3D",
    [UI_MENU_SCENE_RES_DESC] = "อัตโนมัติให้เกมปรับขนาดฉาก 3D ตามภาระงาน ปกติที่สองในสามของความละเอียดการเรนเดอร์ "
                               "ในแต่ละด้าน แล้วขยายภาพ เต็มจะวาดฉาก 3D ที่ความละเอียดการเรนเดอร์เต็ม: ภาพ "
                               "คมขึ้นแต่ใช้ GPU มากขึ้น และจะไม่ใช้ตัวขยายภาพและ DLSS มีผลเมื่อเริ่มเกมครั้งถัดไป",
    [UI_MENU_SCENE_RES_AUTO] = "อัตโนมัติ (เกม)", [UI_MENU_SCENE_RES_FULL] = "เต็ม",
    [UI_MENU_UPSCALER] = "วิธีขยายภาพ",
    [UI_MENU_UPSCALER_DESC] = "ตัวที่ขยายฉาก 3D ของเกม ของเกมเองจะใช้ตัวขยายภาพของเกม NVIDIA DLSS (บิลด์ Windows หรือ Linux, GPU RTX "
                              "โมเดลอยู่ข้างเกม: nvngx_dlss.dll หรือ libnvidia-ngx-dlss.so.<version> บน Linux), AMD FSR 3.1, AMD FSR 4 และ Intel XeSS (libxess.dll ข้าง dkb.exe) ใช้แทนได้ DLSS มีผลเมื่อเริ่มเกมครั้งถัดไป "
                              "ส่วนการปรับภาพสุดท้ายให้พอดีกับหน้าต่างเป็นหน้าที่ของตัวกรองการปรับขนาดหน้าต่าง",
    [UI_MENU_UPSCALER_GAME] = "ของเกมเอง", [UI_MENU_UPSCALER_DLSS] = "NVIDIA DLSS",
    [UI_MENU_UPSCALER_FSR3] = "AMD FSR 3.1", [UI_MENU_UPSCALER_FSR4] = "AMD FSR 4", [UI_MENU_UPSCALER_XESS] = "Intel XeSS",
    [UI_MENU_DLSS_NOT_IN_BUILD] = "DLSS ต้องใช้บิลด์ Windows หรือ Linux",
    [UI_MENU_PRESET] = "พรีเซ็ตประสิทธิภาพ",
    [UI_MENU_PRESET_DESC] = "กำหนดความละเอียดการเรนเดอร์ ตัวขยายภาพ การบีบอัดเท็กซ์เจอร์ และการสร้างเฟรม "
                            "ให้เหมาะกับระดับของพีซี แนะนำจะเลือกระดับจากหน่วยความจำ GPU, RAM และจำนวนโปรเซสเซอร์ของคุณ "
                            "ตัวเลือกที่ตั้งเองจะมีผลเหนือพรีเซ็ต มีผลเมื่อเริ่มเกมครั้งถัดไป",
    [UI_MENU_PRESET_CUSTOM] = "กำหนดเอง", [UI_MENU_PRESET_RECOMMENDED] = "แนะนำ", [UI_MENU_PRESET_MINIMUM] = "1 ต่ำสุด",
    [UI_MENU_PRESET_LOW] = "2 ต่ำ", [UI_MENU_PRESET_MEDIUM] = "3 ปานกลาง", [UI_MENU_PRESET_HIGH] = "4 สูง",
    [UI_MENU_PRESET_ULTRA] = "5 สูงสุด",
    [UI_MENU_PRESET_DECK_ACTIVE] = "โปรไฟล์เครื่องพกพากำลังใช้งาน",
    [UI_MENU_PRESET_DECK_DESC] = "โปรไฟล์เครื่องพกพา (device_profile) ให้ค่าเริ่มต้นของตัวเอง คุณปรับแต่ละการตั้งค่าได้ "
                                 "หากต้องการใช้พรีเซ็ตประสิทธิภาพ ให้ตั้ง device_profile เป็น desktop แล้วรีสตาร์ท",
    [UI_MENU_DLSS_MODE] = "โหมดคุณภาพตัวขยายภาพ",
    [UI_MENU_DLSS_MODE_DESC] = "DLSS, FSR 3.1 หรือ FSR 4 ขยายฉาก 3D มากแค่ไหน: DLAA วาดที่ขนาดเอาต์พุต "
                               "ประสิทธิภาพสูงสุดวาดที่หนึ่งในสามของขนาดนั้น ใช้เมื่อความละเอียดฉาก 3D เป็นอัตโนมัติ มีผลเมื่อเริ่มเกมครั้งถัดไป",
    [UI_MENU_DLSS_MODE_DLAA] = "DLAA (ขนาดจริง)", [UI_MENU_DLSS_MODE_QUALITY] = "คุณภาพ",
    [UI_MENU_DLSS_MODE_BALANCED] = "สมดุล", [UI_MENU_DLSS_MODE_PERFORMANCE] = "ประสิทธิภาพ",
    [UI_MENU_DLSS_MODE_ULTRA_PERF] = "ประสิทธิภาพสูงสุด",
    [UI_MENU_DLSS_PRESET] = "โมเดล DLSS",
    [UI_MENU_DLSS_PRESET_DESC] = "โมเดล DLSS ที่ใช้ขยายภาพ อัตโนมัติจะใช้โมเดลทรานส์ฟอร์เมอร์ K และ L ในโหมดประสิทธิภาพสูงสุด J และ K เป็นโมเดลทรานส์ฟอร์เมอร์ของ DLSS 4, L และ M ของ DLSS 4.5; M คมกว่าแต่ใช้เวลา GPU ประมาณสามเท่าของ K มีผลเมื่อขยายภาพครั้งถัดไป",
    [UI_MENU_DLSS_PRE_TONEMAP] = "DLSS ก่อนโทนแมป",
    [UI_MENU_DLSS_PRE_TONEMAP_DESC] = "ขยายภาพแสงดิบของฉาก 3D ก่อนบลูม แสงเรือง และการปรับสี แล้วจึงใช้เอฟเฟกต์เหล่านั้นอย่างสะอาดที่ความละเอียดเต็มจอ "
                                      "ลดไฮไลต์ที่พร่า ประกาย และรัศมีมืดทั้งใน SDR และ HDR โดยใช้ GPU และ VRAM เพิ่มขึ้นเล็กน้อย",
    [UI_MENU_DLSS_PRE_TONEMAP_DOF] = "เบลอฉากหลัง (DoF)",
    [UI_MENU_DLSS_PRE_TONEMAP_DOF_DESC] = "เมื่อเปิด DLSS ก่อนโทนแมป เลือกว่าจะให้เบลอฉากหลังตามปกติของเกมทำงานเมื่อใด "
                                          "ก่อน DLSS จะคงลำดับของเกมและให้ขอบวัตถุด้านหน้านุ่มขึ้น หลัง DLSS จะทำให้โลก 3D คมก่อน แล้วเบลอฉากหลังที่ความละเอียดเต็ม",
    [UI_MENU_DLSS_PRE_TONEMAP_DOF_PRE] = "ก่อน DLSS",
    [UI_MENU_DLSS_PRE_TONEMAP_DOF_POST] = "หลัง DLSS",
    [UI_MENU_FILTER] = "ตัวกรองการปรับขนาดหน้าต่าง",
    [UI_MENU_FILTER_DESC] = "วิธีปรับภาพสุดท้ายให้พอดีกับหน้าต่าง ใช้ได้กับทุกวิธีขยายภาพ AMD FSR 1 ซึ่งเป็นค่าเริ่มต้น "
                            "จะขยายด้วยตัวขยายภาพที่ปรับตามขอบของ AMD เมื่อหน้าต่างใหญ่กว่าภาพ เหมือนเดิม "
                            "Linear เรียบง่ายและนุ่มที่สุด Catmull-Rom และ Lanczos รักษาขอบให้คมกว่า โดย Lanczos คมที่สุด "
                            "ทั้งสามแบบนี้ยังทำให้คมขึ้นตามความคมชัดที่ทุกขนาดหน้าต่าง และปรับขนาดภาพ HDR ของเกมเองได้ "
                            "หน้าต่างที่เล็กกว่าภาพจะกรองตามพิกเซลที่แต่ละพิกเซลของหน้าต่างครอบคลุม",
    [UI_MENU_FILTER_LINEAR] = "Linear", [UI_MENU_FILTER_CATMULL_ROM] = "Catmull-Rom", [UI_MENU_FILTER_LANCZOS] = "Lanczos",
    [UI_MENU_FILTER_FSR1] = "AMD FSR 1",
    [UI_MENU_FILTER_SHARPNESS_ONLY] = "หน้าต่าง = เอาต์พุต: มีผลเฉพาะความคมชัด",
    [UI_MENU_ASPECT] = "การปรับขนาดภาพ",
    [UI_MENU_ASPECT_DESC] = "ค่าเริ่มต้นจะคงสัดส่วนของเกมและเพิ่มแถบดำหากจำเป็น\n"
                            "ยืดให้เต็มจะใช้ทั้งหน้าต่างหรือหน้าจอ ภาพจะถูกยืดเฉพาะเมื่อสัดส่วนต่างกัน",
    [UI_MENU_ASPECT_FIT] = "ค่าเริ่มต้น", [UI_MENU_ASPECT_STRETCH] = "ยืดให้เต็ม",
    [UI_MENU_FOV] = "มุมมอง (FOV)",
    [UI_MENU_FOV_DESC] = "ปรับมุมมองของกล้องเป็นเปอร์เซ็นต์ของมุมเดิม 100% คือมุมมองเริ่มต้นของเกม",
    [UI_MENU_SHARPNESS] = "ความคมชัด",
    [UI_MENU_SHARPNESS_DESC] = "ทำให้ภาพสุดท้ายคมขึ้นขณะปรับขนาดให้พอดีกับหน้าต่าง: ด้วย AMD FSR 1 ตรงที่ขยายภาพ และ "
                               "ด้วย Linear, Catmull-Rom หรือ Lanczos ที่ทุกขนาดหน้าต่าง รวมถึงขนาดเท่าเอาต์พุต 0 คือปิด "
                               "หากมากเกินไปจะเห็นรัศมีรอบขอบ",
    [UI_MENU_SHARPNESS_NO_EFFECT] = "ตัวกรองนี้ไม่มีผลในที่นี้: เลือกตัวอื่น",
    [UI_MENU_NO_UPSCALING] = "ต้องใช้ภาพเกมที่เล็กลง",
    [UI_MENU_SMAA] = "การลดรอยหยัก",
    [UI_MENU_SMAA_DESC] = "ทำให้ขอบหยักในภาพเกมและ HUD เรียบขึ้น การตั้งค่าที่สูงขึ้นใช้เวลา GPU มากขึ้น FXAA ประหยัดที่สุดและนุ่มที่สุด",
    [UI_MENU_SMAA_LOW] = "ต่ำ", [UI_MENU_SMAA_MEDIUM] = "ปานกลาง", [UI_MENU_SMAA_HIGH] = "สูง", [UI_MENU_SMAA_FXAA] = "FXAA (เร็วที่สุด)",
    [UI_MENU_AO] = "แอมเบียนต์ออคลูชัน",
    [UI_MENU_AO_DESC] = "เงาสัมผัสแบบนุ่มตามมุม ใต้วัตถุ และร่อง คำนวณจากความลึกของฉาก ปานกลางทำงานที่ครึ่งความละเอียด สูงใช้เวลา GPU มากกว่า",
    [UI_MENU_DRAW_DISTANCE] = "ระยะการแสดงของตกแต่ง",
    [UI_MENU_DRAW_DISTANCE_DESC] = "ระยะที่วาดหญ้า วัชพืช ดอกไม้ และหินก้อนเล็ก ค่าที่ต่ำกว่าเบากว่าสำหรับ CPU และ GPU (ที่ครึ่งหนึ่งของระยะ จะวาดน้อยลงประมาณ 40 เปอร์เซ็นต์) แต่ของตกแต่งจะปรากฏใกล้ขึ้น ค่าที่สูงกว่าแสดงได้ไกลกว่า\n\nมีผลหลังรีสตาร์ท",
    [UI_MENU_SHADOW_HIGH] = "เงาความละเอียดสูง",
    [UI_MENU_SHADOW_HIGH_DESC] = "วาดเงาของดวงอาทิตย์ลงในแผนที่เงาที่กว้างและสูงเป็นสองเท่า (รายละเอียดสี่เท่า): ขอบเงาคมขึ้นและพร่าน้อยลง แลกกับเวลา GPU เล็กน้อยและหน่วยความจำวิดีโอเพิ่มขึ้นประมาณ 50 MB\n\nมีผลหลังรีสตาร์ท",
    [UI_MENU_SHADOW_FAR] = "เงาระยะไกล",
    [UI_MENU_SHADOW_FAR_DESC] = "เพิ่มระยะที่แผนที่เงาของดวงอาทิตย์ครอบคลุมเป็นสองเท่า จาก 350 เป็น 700 เมตร แผนที่เงาเดิมจึงครอบคลุมระยะเป็นสองเท่า เงาที่ไกลเกิน 40 เมตรจึงนุ่มลง: ควรใช้คู่กับเงาความละเอียดสูง\n\nมีผลหลังรีสตาร์ท",
    [UI_MENU_HUD_MINIMAL] = "HUD แบบน้อยที่สุด",
    [UI_MENU_HUD_MINIMAL_DESC] = "ซ่อนตัวนับ (ทอง ชิป ไอเทม บอลลูนกลับ และขวดชีวิต) และคงหัวใจ เป้าหมาย และข้อความแนะนำไว้ ให้มีสิ่งบนจอน้อยลงและลดความเสี่ยงภาพติดจอบนจอ OLED และพลาสมา\n\nมีผลหลังรีสตาร์ท",
    [UI_MENU_HUD_COUNTERS] = "ตัวนับ HUD",
    [UI_MENU_HUD_COUNTERS_DESC] = "ไดนามิกจะทำให้ตัวนับ (ทอง ชิป ไอเทม บอลลูนกลับ ขวดชีวิตและอะดรีนาลีน ถังปืนใหญ่) จางหายไป และแสดงแต่ละตัวอีกครั้งเป็นเวลา 4 วินาทีเมื่อตัวเลขเปลี่ยน ซ่อนจะปิดไว้เสมอ\n\nมีผลทันที",
    [UI_MENU_HUD_OBJECTIVE] = "เป้าหมายบน HUD",
    [UI_MENU_HUD_OBJECTIVE_DESC] = "ไดนามิกจะทำให้บรรทัดเป้าหมายจางหายไป และแสดงอีกครั้งเป็นเวลา 8 วินาทีเมื่อข้อความเปลี่ยน ซ่อนจะปิดไว้เสมอ\n\nมีผลทันที",
    [UI_MENU_HUD_HEARTS] = "หัวใจบน HUD",
    [UI_MENU_HUD_HEARTS_DESC] = "ไดนามิกจะทำให้หัวใจจางหายไป และแสดงอีกครั้งเป็นเวลา 4 วินาทีหลังได้รับความเสียหาย และตราบเท่าที่พลังชีวิตเหลือน้อย ซ่อนจะปิดไว้เสมอ\n\nมีผลทันที",
    [UI_MENU_HUD_SHOWN] = "แสดง",
    [UI_MENU_HUD_DYNAMIC] = "ไดนามิก",
    [UI_MENU_HUD_HIDDEN] = "ซ่อน",
    [UI_MENU_CRT] = "ตัวกรอง CRT",
    [UI_MENU_CRT_DESC] = "ทำให้ภาพสุดท้าย รวมถึง HUD ของเกม ดูเหมือนจอ CRT เมนูนี้และข้อมูลประสิทธิภาพจะยังคงสะอาด "
                         "มีผลทันที\n\n"
                         "ปิด: ไม่มีรอบประมวลผลเพิ่มและไม่ใช้หน่วยความจำเพิ่ม Lottes aperture grille: crt-lottes ของ Timothy Lottes เป็น aperture grille แบบแบน "
                         "(ลักษณะคล้าย PVM ไม่ใช่โมเดลที่ปรับเทียบแล้ว) Lottes consumer TV: เชเดอร์ตัวเดียวกัน แต่โค้ง มีแมสก์เงาและ "
                         "บลูมของลำแสง Hyllian Fast: crt-hyllian-fast ของ Hyllian มีสแกนไลน์และแมสก์สีม่วงแดงกับเขียว zfast CRT: zfast ของ Greg Hogan "
                         "สแกนไลน์นุ่มกว่าและแมสก์ aperture สีเดียว\n\n"
                         "ทั้งหมดเป็นตัวกรอง SDR: เมื่อใช้ HDR ของเกมเอง จะถูกข้าม แต่ยังเก็บตัวเลือกไว้",
    [UI_MENU_CRT_LOTTES_GRILLE] = "Lottes aperture grille", [UI_MENU_CRT_LOTTES_TV] = "Lottes consumer TV",
    [UI_MENU_CRT_HYLLIAN] = "Hyllian Fast", [UI_MENU_CRT_ZFAST] = "zfast CRT",
    [UI_MENU_CRT_NATIVE_HDR] = "ถูกข้ามเมื่อใช้ HDR ของเกมเอง",
    [UI_MENU_CRT_LINES] = "เส้น CRT",
    [UI_MENU_CRT_LINES_DESC] = "จำนวนเส้นของจอ CRT เสมือนที่ใช้วาดภาพ ไม่ใช่ความละเอียดการเรนเดอร์ มากที่สุดครึ่งหนึ่งของ "
                               "ความสูงหน้าต่าง ความกว้างเปลี่ยนตามสัดส่วนของภาพ หากความสูงหน้าต่างไม่ใช่ "
                               "จำนวนเท่าของเส้น อาจเกิดลายมัวเร",
    [UI_MENU_CRT_LINES_240] = "240", [UI_MENU_CRT_LINES_480] = "480", [UI_MENU_CRT_LINES_720] = "720",
    [UI_MENU_COLOR] = "สี",
    [UI_MENU_COLOR_PRESET] = "โปรไฟล์สี",
    [UI_MENU_COLOR_PRESET_DESC] = "ค่าเริ่มต้นของเกมใช้สีดั้งเดิม\nสดใส (OLED) เพิ่มคอนทราสต์และสี\n"
                                  "ความคมชัดทำให้ภาพสว่างและสดขึ้นเล็กน้อย\n\n"
                                  "การปรับแถบเลื่อนใดก็ตามจะเปลี่ยนโปรไฟล์เป็นกำหนดเอง",
    [UI_MENU_COLOR_DEFAULT] = "ค่าเริ่มต้นของเกม", [UI_MENU_COLOR_VIVID] = "สดใส (OLED)", [UI_MENU_COLOR_CLARITY] = "ความคมชัด",
    [UI_MENU_COLOR_CUSTOM] = "กำหนดเอง",
    [UI_MENU_COLOR_BRIGHTNESS] = "ความสว่าง", [UI_MENU_COLOR_BRIGHTNESS_DESC] = "ทำให้ภาพสว่างหรือมืดลง ค่าเริ่มต้นคือ 0%.",
    [UI_MENU_COLOR_CONTRAST] = "คอนทราสต์",
    [UI_MENU_COLOR_CONTRAST_DESC] = "ค่าที่สูงขึ้นทำให้ส่วนมืดมืดลงและส่วนสว่างสว่างขึ้น ค่าเริ่มต้นคือ 100%.",
    [UI_MENU_COLOR_SATURATION] = "ความอิ่มตัวของสี",
    [UI_MENU_COLOR_SATURATION_DESC] = "ค่าที่สูงขึ้นทำให้สีสดขึ้น ค่าเริ่มต้นคือ 100%.",
    [UI_MENU_COLOR_GAMMA] = "แกมมา",
    [UI_MENU_COLOR_GAMMA_DESC] = "ต่ำกว่า 1.00 ทำให้เงาและโทนกลางสว่างขึ้น สูงกว่า 1.00 ทำให้มืดลง",
    [UI_MENU_HDR_GROUP] = "HDR (ทดลอง)",
    [UI_MENU_HDR] = "เอาต์พุต HDR",
    [UI_MENU_HDR_DESC] = "ทำให้ไฮไลต์ในภาพ SDR ของเกมสว่างขึ้นบนจอ HDR\n\n"
                         "เปิด HDR ในการตั้งค่าการแสดงผลของระบบก่อน",
    [UI_MENU_HDR_NATIVE] = "HDR ของเกมเอง",
    [UI_MENU_HDR_NATIVE_DESC] = "ใช้ HDR ของเกมเองบนอัปเดต 3.2.0 ไฮไลต์จะตามความสว่างสูงสุดได้ถึง 1400 นิต "
                                "โหมดนี้จะปิด FSR 1, SMAA และการปรับสี",
    [UI_MENU_HDR_PEAK] = "ความสว่างสูงสุด",
    [UI_MENU_HDR_PEAK_DESC] = "ตั้งไฮไลต์ที่สว่างที่สุดให้ตรงกับความสว่างสูงสุดของจอคุณ หน่วยเป็นนิต",
    [UI_MENU_HDR_GAME] = "ความสว่างของเกม",
    [UI_MENU_HDR_GAME_DESC] = "กำหนดความสว่างของสีขาวทั่วไปในเกมและ HUD เพิ่มค่านี้หากภาพดูมืดเกินไป",
    [UI_MENU_HDR_UI] = "ความสว่างของเมนูการตั้งค่า",
    [UI_MENU_HDR_UI_DESC] = "กำหนดความสว่างของสีขาวในเมนูการตั้งค่านี้ HUD ของเกมจะตามความสว่างของเกม",

    [UI_MENU_FRAME_RATE_GROUP] = "เฟรมเรต",
    [UI_MENU_FPS_LIMIT] = "ขีดจำกัดเฟรมเรต",
    [UI_MENU_DKB_FPS_LIMIT_DESC] = "จำกัดเฟรมเรตของเกม ตามอัตรารีเฟรมของจอจะใช้อัตรารีเฟรมปัจจุบันของจอคุณ",
    [UI_MENU_FPS_LIMIT_DESC] = "จำนวนเฟรมต่อวินาทีสูงสุดที่เกมวาด เกิน 60 เป็นการทดลองและต้องเปิด ความเร็วเกม "
                               "ตามนาฬิกา ไม่จำกัดเป็นการทดลอง",
    [UI_MENU_FPS_30] = "30 FPS", [UI_MENU_FPS_40] = "40 FPS", [UI_MENU_FPS_45] = "45 FPS",
    [UI_MENU_FPS_60] = "60 FPS", [UI_MENU_FPS_90] = "90 FPS", [UI_MENU_FPS_120] = "120 FPS", [UI_MENU_FPS_144] = "144 FPS",
    // the monitor's refresh rate; printf format with the rate in Hz when it is known
    [UI_MENU_FPS_DISPLAY] = "ตามอัตรารีเฟรมของจอ", [UI_MENU_FPS_DISPLAY_HZ] = "ตามอัตรารีเฟรมของจอ (%.0f Hz)",
    // the monitor's rate divided evenly (frame_rate.c match_hz); printf format with that frame rate when it is known
    [UI_MENU_FPS_MATCH] = "ให้ตรงกับจอ", [UI_MENU_FPS_MATCH_HZ] = "ให้ตรงกับจอ (%.0f FPS)",
    [UI_MENU_FPS_UNLIMITED] = "ไม่จำกัด",
    [UI_MENU_FPS_NEEDS_REALTIME] = "เปิด \"อนุญาตเฟรมเรตที่สูงขึ้น\" แล้วรีสตาร์ท",
    [UI_MENU_REALTIME] = "ความเร็วเกมตามนาฬิกา",
    [UI_MENU_REALTIME_DESC] = "เดินเกมตามเวลาจริง เฟรมที่ช้าจึงไม่ทำให้เกมช้าลง",
    [UI_MENU_DKB_REALTIME] = "อนุญาตเฟรมเรตที่สูงขึ้น",
    [UI_MENU_DKB_REALTIME_DESC] = "ปลดล็อกการตั้งค่าขีดจำกัดเฟรมเรต รวมถึงอัตราที่สูงกว่า 60 FPS "
                                "จังหวะของเกมจะปรับตาม FPS ที่เปลี่ยนไป โหมดนี้เป็นการทดลอง",
    [UI_MENU_ANTILAG] = "AMD Anti-Lag 2 (ทดลอง)",
    [UI_MENU_ANTILAG_DESC] = "GPU ของ AMD: แต่ละเฟรมเริ่มช้าที่สุดเท่าที่ทำได้ เพื่อลดความหน่วงของการควบคุม แสดงเฉพาะเมื่อ"
                             "ไดรเวอร์รองรับ",
    [UI_MENU_REFLEX] = "NVIDIA Reflex",
    [UI_MENU_REFLEX_DESC] = "GPU ของ NVIDIA: แต่ละเฟรมเริ่มช้าที่สุดเท่าที่ทำได้ เพื่อลดความหน่วงของการควบคุม ไม่ใช้ร่วมกับการสร้างเฟรม "
                            "แสดงเฉพาะเมื่อไดรเวอร์รองรับ",
    [UI_MENU_REFLEX2] = "NVIDIA Reflex 2 (Frame Warp)",
    [UI_MENU_REFLEX2_DESC] = "GPU ของ NVIDIA (nvngx_latewarp.dll): ปรับแต่ละเฟรมตามการหมุนเมาส์ล่าสุดก่อนแสดงผล ใช้พร้อมกับ Reflex 1 ไม่ได้ และไม่ใช้ร่วมกับการสร้างเฟรม",
    [UI_MENU_REFLEX_ON] = "เปิด", [UI_MENU_REFLEX_BOOST] = "เปิด + Boost",
    [UI_MENU_CLOTH_REALTIME] = "ผ้าตามนาฬิกา",
    [UI_MENU_CLOTH_REALTIME_DESC] = "เดินการเคลื่อนไหวของผ้าและเส้นผมตามเวลาจริงด้วย",
    [UI_MENU_HIGHFPS_FIX] = "แก้ไขสำหรับเฟรมเรตสูง",
    [UI_MENU_HIGHFPS_FIX_DESC] = "แก้ฟิสิกส์ที่ผิดปกติเมื่อเกิน 30 เฟรมต่อวินาที และวัตถุที่ยังโปร่งใสหรือมองไม่เห็นเมื่อเกิน 60",
    [UI_MENU_GAME_LANG] = "ภาษาของเกม", [UI_MENU_GAME_LANG_DESC] = "ภาษาของข้อความและเสียงพูดในเกม",
    [UI_MENU_GAME_LANG_AUTO] = "อัตโนมัติ",
    [UI_MENU_OPERATION_MODE] = "โหมดเครื่อง",
    [UI_MENU_OPERATION_MODE_DESC] = "เลือกโหมด Switch ที่เกมใช้ โหมดต่อทีวีคือโปรไฟล์สำหรับทีวี โหมดพกพาใช้โปรไฟล์สำหรับเล่นพกพา",
    [UI_MENU_MODE_DOCKED] = "โหมดต่อทีวี", [UI_MENU_MODE_HANDHELD] = "โหมดพกพา",
    [UI_MENU_ASSUME_FOCUS] = "ให้ทำงานต่อในเบื้องหลัง",
    [UI_MENU_ASSUME_FOCUS_DESC] = "ให้เกมทำงานต่อขณะที่คุณใช้หน้าต่างอื่น ปิดเพื่อหยุดชั่วคราวเมื่อสลับไปที่อื่น\n\n"
                                  "การหยุดระหว่างโหลดอาจทำให้โหลดไม่เสร็จ",

    [UI_MENU_AMIIBO_FOLDER] = "โฟลเดอร์ amiibo",
    [UI_MENU_AMIIBO_FOLDER_DESC] = "โฟลเดอร์ย่อยของโฟลเดอร์ amiibo ที่รายการด้านล่างแสดง",
    [UI_MENU_AMIIBO_TOP] = "โฟลเดอร์บนสุด",
    [UI_MENU_AMIIBO] = "amiibo ที่เครื่องอ่าน",
    [UI_MENU_AMIIBO_DESC] = "amiibo ที่เกมพบเมื่อขอให้คุณสแกน เลือกอันที่ต้องการ แล้วใช้ตัวเลือก amiibo ของเกม "
                            "หรือคุยกับตัวละครที่ขอให้สแกน เกมจะสแกนทุกครั้งที่ตรวจสอบ\n\n"
                            "ไม่มี: เกมจะได้รับแจ้งว่าไม่มีเครื่องอ่าน NFC",
    [UI_MENU_AMIIBO_NONE] = "ไม่มี",
    [UI_MENU_AMIIBO_EMPTY] = "ยังไม่มีไฟล์ amiibo เปิดโฟลเดอร์ amiibo ด้านล่างแล้วใส่ไฟล์แท็กของคุณเอง "
                             "(.bin หรือ Flipper .nfc) จะใส่ในโฟลเดอร์ย่อยก็ได้ ไฟล์จะแสดงที่นี่ภายในไม่กี่วินาที",
    [UI_MENU_AMIIBO_OPEN] = "ไฟล์ amiibo",
    [UI_MENU_AMIIBO_OPEN_DO] = "เปิดโฟลเดอร์",
    [UI_MENU_AMIIBO_OPEN_DESC] = "เปิดโฟลเดอร์ที่ใช้อ่านไฟล์ amiibo ของคุณ เพื่อเพิ่มหรือลบไฟล์ "
                                 "หน้าแรกของโปรแกรมติดตั้งก็คัดลอกไฟล์หรือทั้งโฟลเดอร์เข้าไปได้เช่นกัน\n\n"
                                 "amiibo_dir ใน dkb.ini ใช้ระบุโฟลเดอร์อื่น",

    [UI_MENU_VOLUME] = "ระดับเสียง", [UI_MENU_VOLUME_DESC] = "ปรับระดับเสียงรวมของเกม ตั้งเป็น 0% เพื่อปิดเสียงเกม", [UI_MENU_MUSIC_VOLUME] = "ระดับเสียงเพลง", [UI_MENU_MUSIC_VOLUME_DESC] = "เฉพาะเพลง ภายใต้ระดับเสียงด้านบน เมื่อเป็น 0 เพลงจะปิด แต่เสียงเอฟเฟกต์และเสียงพูดยังอยู่",
    [UI_MENU_AUDIO_CHANNELS] = "เอาต์พุตเสียง",
    [UI_MENU_AUDIO_CHANNELS_DESC] = "เลือกสเตอริโอหรือเซอร์ราวด์ 5.1 อัตโนมัติจะใช้ 5.1 เมื่ออุปกรณ์เสียงเริ่มต้นของคุณรองรับอย่างน้อยหกช่องสัญญาณ",
    [UI_MENU_CHANNELS_AUTO] = "อัตโนมัติ", [UI_MENU_CHANNELS_STEREO] = "สเตอริโอ", [UI_MENU_CHANNELS_51] = "เซอร์ราวด์ 5.1",

    [UI_MENU_CONTROLLER] = "คอนโทรลเลอร์", [UI_MENU_MOUSE_KEYBOARD] = "เมาส์และคีย์บอร์ด",
    [UI_MENU_MOTION] = "การควบคุมด้วยการเคลื่อนไหว", [UI_MENU_MOTION_DESC] = "เล็งด้วยไจโรสโคปของคอนโทรลเลอร์",
    [UI_MENU_GYRO_CALIBRATION] = "การปรับเทียบค่าเบี่ยงเบนไจโร",
    [UI_MENU_GYRO_CALIBRATION_DESC] = "หักค่าดริฟต์ขณะนิ่งของคอนโทรลเลอร์ ซึ่งวัดด้วยแถวปรับเทียบ "
                                      "ด้านล่าง ค่าที่วัดได้จะยังคงบันทึกไว้เมื่อปิดตัวเลือกนี้",
    [UI_MENU_GYRO_CALIBRATE] = "ปรับเทียบไจโร",
    [UI_MENU_GYRO_CALIBRATE_DESC] = "วัดดริฟต์ขณะนิ่งของไจโรสโคปแล้วหักออก วางคอนโทรลเลอร์ลง หรือ"
                                    "ถือให้นิ่งเป็นเวลาสองวินาที",
    [UI_MENU_GYRO_CALIBRATE_WAIT] = "กำลังปรับเทียบ...",
    [UI_MENU_GYRO_CALIBRATED] = "%s, ปรับเทียบแล้ว",
    [UI_MENU_GYRO_CALIBRATE_FAILED] = "ปรับเทียบไม่สำเร็จ",
    [UI_MENU_GYRO_CALIBRATE_MOVED] = "คอนโทรลเลอร์ขยับ: ถือให้นิ่งแล้วลองอีกครั้ง",
    [UI_MENU_GYRO_AUTO_BIAS] = "เรียนรู้ดริฟต์ไจโรขณะนิ่ง",
    [UI_MENU_GYRO_AUTO_BIAS_DESC] = "เรียนรู้ดริฟต์ที่เหลือในไจโรทุกครั้งที่คอนโทรลเลอร์วางนิ่งบน"
                                    "โต๊ะ แล้วหักออก สำหรับการเล็งที่ค่อย ๆ เลื่อนแม้หลัง"
                                    "ปรับเทียบแล้ว จะไม่เรียนรู้จากคอนโทรลเลอร์ที่ถืออยู่ในมือ เป็นการทดลอง",
    [UI_MENU_RUMBLE_STRENGTH] = "ความแรงของการสั่น",
    [UI_MENU_RUMBLE_STRENGTH_DESC] = "คอนโทรลเลอร์สั่นแรงแค่ไหน",
    [UI_MENU_RUMBLE_CURVE] = "เส้นโค้งการสั่น",
    [UI_MENU_RUMBLE_CURVE_DESC] = "ค่าที่ต่ำลงทำให้รู้สึกการสั่นเบา ๆ ได้ง่ายขึ้น",
    [UI_MENU_RUMBLE_TRIGGERS] = "การสั่นที่ทริกเกอร์ (Xbox)",
    [UI_MENU_RUMBLE_TRIGGERS_DESC] = "เปิดการสั่นในทริกเกอร์บนคอนโทรลเลอร์ Xbox ที่รองรับ",
    [UI_MENU_RENHDRUM] = "แฮปติกละเอียด (RenHDrum)",
    [UI_MENU_RENHDRUM_DESC] = "เล่นการสั่น HD ของเกมผ่าน RenHDrum บนคอนโทรลเลอร์ DualSense, Switch Pro และ Xbox อัตโนมัติจะใช้ไลบรารีของ RenHDrum เมื่ออยู่ข้างเกม (โปรแกรมติดตั้งจะดาวน์โหลดให้) ปิดจะไม่โหลดเลย เช่น เมื่อจอย Switch Pro ของผู้ผลิตอื่นทำงานผิดปกติ มีผลเมื่อเริ่มเกมครั้งถัดไป",
    [UI_MENU_RENHDRUM_SPEAKER] = "ระดับเสียงลำโพงคอนโทรลเลอร์ (DualSense)",
    [UI_MENU_RENHDRUM_SPEAKER_DESC] = "ระดับเสียงของลำโพงคอนโทรลเลอร์ DualSense ที่ใช้โดยแฮปติกละเอียดของ RenHDrum ตั้งเป็น 0% เพื่อปิดเสียงลำโพงคอนโทรลเลอร์ โดยยังคงการสั่นแบบแฮปติกและอะแดปทีฟทริกเกอร์",
    [UI_MENU_SWITCH2] = "คอนโทรลเลอร์ Switch 2 (บลูทูธ)",
    [UI_MENU_SWITCH2_DESC] = "Joy-Con 2 และ Pro Controller 2 ผ่านบลูทูธ พร้อมการสั่น HD หากต้องการจับคู่ ให้กดปุ่ม Sync ค้างไว้ขณะเปิดเกม หลังจากนั้นกดปุ่มใดก็ได้เพื่อเชื่อมต่อใหม่ เมื่อใช้ผ่าน USB จะใช้ได้โดยไม่ต้องตั้งค่านี้ มีผลเมื่อเริ่มเกมครั้งถัดไป",
    [UI_MENU_PAD_LIBUSB] = "คอนโทรลเลอร์ Switch 2 (USB / libusb)",
    [UI_MENU_PAD_LIBUSB_DESC] = "ควบคุมแบ็กเอนด์ libusb ของ SDL ซึ่งปลุกคอนโทรลเลอร์ Switch 2 และอะแดปเตอร์ Nintendo GameCube ผ่าน USB โดยไม่ต้องใช้ Steam อัตโนมัติจะเปิดบน Windows เฉพาะเมื่อมีอุปกรณ์เชื่อมต่ออยู่แล้วตอนเริ่มต้น เพื่อเลี่ยงอาการค้างกับคอนโทรลเลอร์ XInput บางรุ่น เปิดจะเปิดไว้เสมอสำหรับการเสียบขณะใช้งาน ปิดจะไม่โหลด libusb เลย มีผลเมื่อเริ่มเกมครั้งถัดไป",
    [UI_MENU_PAD_LAYOUT] = "การจัดวางปุ่ม",
    [UI_MENU_PAD_LAYOUT_DESC] = "เลือกการจัดวางปุ่มด้านหน้าจริง อัตโนมัติจะใช้การจัดวางแบบ Switch เมื่อปุ่มขวา"
                                "มีป้ายเป็น A และสลับ A/B กับ X/Y ในกรณีอื่น\n\n"
                                "การจัดวางแบบ Switch วาง A ไว้ทางขวาและ X ไว้ด้านบน สลับ A/B และ X/Y วาง A ไว้ด้านล่าง "
                                "และ X ไว้ทางซ้าย โดยยังคงข้อความแนะนำตัวอักษรตามปกติ\n\n"
                                "การจัดวางแบบ Switch + สลับตัวอักษรจะคงตำแหน่งปุ่มแบบ Switch และสลับ A/B กับ X/Y "
                                "ในข้อความแนะนำตัวอักษรหลังรีสตาร์ท สัญลักษณ์ PlayStation จะตามการจัดวางตอนเริ่มต้น",
    [UI_MENU_PAD_LAYOUT_AUTO] = "อัตโนมัติ", [UI_MENU_PAD_LAYOUT_NINTENDO] = "การจัดวางแบบ Switch",
    [UI_MENU_PAD_LAYOUT_XBOX] = "สลับ A/B และ X/Y", [UI_MENU_PAD_LAYOUT_XBOX_PROMPTS] = "การจัดวางแบบ Switch + สลับตัวอักษร",
    [UI_MENU_PAD_LAYOUT_IN_USE] = "ใช้อยู่: %s",
    [UI_MENU_PAD_LAYOUT_PROMPTS_MISSING] = "ไม่พบไฟล์ข้อความแนะนำ: ให้รันการติดตั้งอีกครั้ง",
    [UI_MENU_PAD_LAYOUT_PROMPTS_RESTART] = "ข้อความแนะนำจะเปลี่ยนหลังรีสตาร์ท",
    [UI_MENU_DKB_PAD_LAYOUT_RESTART_DETAIL] = "รีสตาร์ทเกมเพื่ออัปเดตข้อความแนะนำปุ่มบนหน้าจอให้ตรงกับการจัดวางที่เลือก",
    [UI_MENU_PAD_PROMPTS] = "รูปแบบข้อความแนะนำปุ่ม",
    [UI_MENU_DKB_PAD_LAYOUT_DESC] = "การจัดวางแบบ Switch วาง A ไว้ทางขวาและ X ไว้ด้านบน "
                                    "สลับ A/B และ X/Y วาง A ไว้ด้านล่างและ X ไว้ทางซ้าย การควบคุมเปลี่ยน"
                                    "ทันที ข้อความแนะนำบนหน้าจอจะอัปเดตหลังรีสตาร์ท",
    [UI_MENU_PAD_PROMPTS_DESC] = "เลือกไอคอนปุ่มบนหน้าจอ Nintendo และ Xbox ใช้ตัวอักษรของแต่ละค่าย "
                                "PlayStation ใช้สัญลักษณ์ อัตโนมัติจะตรวจจับคอนโทรลเลอร์ PlayStation ตอนเริ่มต้น "
                                "ทุกรูปแบบจะมีผลหลังรีสตาร์ท",
    [UI_MENU_PAD_PROMPTS_NINTENDO] = "Nintendo", [UI_MENU_PAD_PROMPTS_XBOX] = "Xbox",
    [UI_MENU_PAD_PROMPTS_PLAYSTATION] = "PlayStation",
    [UI_MENU_PAD_PROMPTS_KEYBOARD] = "คีย์บอร์ด",
    [UI_MENU_PAD_PROMPTS_KEYBOARD_SETUP] = "ข้อความแนะนำของคีย์บอร์ดต้องรันการติดตั้งอีกครั้ง (หรือ tools/dkb_ps_prompts.py --keyboard)",
    [UI_MENU_STICK_DEADZONE] = "โซนไร้ผลของก้านอนาล็อก",
    [UI_MENU_STICK_DEADZONE_DESC] = "กำหนดว่าต้องเลื่อนก้านอนาล็อกไกลแค่ไหนจึงจะรับค่า เพิ่มค่านี้หากตัวละครหรือกล้องเลื่อนเอง",
    [UI_MENU_TRIGGER_THRESHOLD] = "ค่าเริ่มของทริกเกอร์",
    [UI_MENU_TRIGGER_THRESHOLD_DESC] = "ต้องกด ZL และ ZR ลึกแค่ไหนจึงนับว่ากด ค่าต่ำกว่าตอบสนองเร็วกว่า",
    [UI_MENU_PAD_BACKGROUND] = "รับอินพุตคอนโทรลเลอร์ในเบื้องหลัง",
    [UI_MENU_PAD_BACKGROUND_DESC] = "เปิด: คอนโทรลเลอร์ยังเล่นต่อได้ขณะที่มีหน้าต่างอื่นอยู่ด้านหน้า\n\n"
                                   "ปิด: เกมจะไม่สนใจคอนโทรลเลอร์จนกว่าหน้าต่างของเกมจะกลับมาอยู่ด้านหน้า เหมือนกับคีย์บอร์ด "
                                   "ปุ่มที่กดค้างไว้เมื่อหน้าต่างกลับมาจะนับเมื่อปล่อย",
    [UI_MENU_MOUSE_CAMERA] = "กล้องเมาส์โดยตรง",
    [UI_MENU_MOUSE_CAMERA_DESC] = "การขยับเมาส์จะหมุนกล้องติดตามโดยตรง โหมดกล้องอื่นจะตีความการขยับเมาส์เป็นอินพุตก้านอนาล็อก",
    [UI_MENU_MOUSE_SENS] = "ความไวเมาส์",
    [UI_MENU_MOUSE_SENS_DESC] = "กำหนดว่ากล้องหมุนไกลแค่ไหนเมื่อคุณขยับเมาส์",

    [UI_BINDS_HELP_KEYS] = "คลิกที่การกำหนดปุ่มหรือกด Enter แล้วกดคีย์หรือปุ่มเมาส์ กด Delete หรือ Backspace เพื่อล้าง "
                           "คีย์ที่ใช้อยู่แล้วจะย้ายไปยังการกระทำใหม่",
    [UI_BINDS_HELP_PAD] = "กด A ที่การกำหนดปุ่ม แล้วกดปุ่มบนคอนโทรลเลอร์ กด X เพื่อล้าง ปุ่มที่ใช้อยู่แล้ว"
                          "จะสลับกัน ก้านซ้ายใช้เคลื่อนที่และก้านขวาควบคุมกล้อง",
    [UI_BINDS_COL_KEY1] = "หลัก", [UI_BINDS_COL_KEY2] = "รอง",
    [UI_BINDS_GROUP_BUTTONS] = "ปุ่ม", [UI_BINDS_GROUP_MOVE] = "การเคลื่อนที่", [UI_BINDS_GROUP_CAMERA] = "กล้อง",
    [UI_BINDS_PRESS_KEY] = "กดคีย์หรือปุ่มเมาส์สำหรับ %s",
    [UI_BINDS_PRESS_PAD] = "กดปุ่มบนคอนโทรลเลอร์สำหรับ %s",
    [UI_BINDS_CANCEL_HINT] = "กด Esc เพื่อยกเลิก หรือรอ %d วินาที",
    [UI_BINDS_TAKEN] = "%s ถูกนำมาจาก %s", [UI_BINDS_SWAPPED] = "%s สลับกับ %s",
    [UI_BINDS_SET] = "การกำหนดปุ่มสำหรับ", [UI_BINDS_SET_PLAY] = "เล่น", [UI_BINDS_SET_MAP] = "แผนที่",
    [UI_BINDS_SET_DESC] = "ชุดเล่นคือชุดปกติ ชุดแผนที่เป็นชุดที่สองซึ่งใช้เฉพาะขณะเปิดหน้าจอแผนที่ 3D",
    [UI_BINDS_HELP_MAP] = "ใช้เฉพาะขณะเปิดแผนที่ แถวที่ปล่อยเป็น \"เหมือนตอนเล่น\" จะใช้การกำหนดปุ่มของโหมดเล่น "
                          "กด Delete หรือ Backspace เพื่อให้แถวกลับไปใช้ค่านั้น คีย์ที่กำหนดให้แถวของแผนที่จะถูกนำออกจากแถวอื่นของแผนที่",
    [UI_BINDS_SAME] = "เหมือนตอนเล่น",
    [UI_BINDS_RESET] = "รีเซ็ตการกำหนดปุ่มทั้งหมด",
    [UI_BINDS_RESET_DESC] = "กลับไปใช้คีย์และปุ่มคอนโทรลเลอร์เริ่มต้น การจัดวางปุ่มด้านบนจะมีผลอีกครั้ง: ปุ่มคอนโทรลเลอร์ที่กำหนดใหม่จะอยู่ที่เดิมจนกว่าจะรีเซ็ตนี้",
    [UI_BIND_A] = "A", [UI_BIND_B] = "B", [UI_BIND_X] = "X", [UI_BIND_Y] = "Y",
    [UI_BIND_LCLICK] = "กดก้านซ้าย", [UI_BIND_RCLICK] = "กดก้านขวา", [UI_BIND_L] = "L",
    [UI_BIND_R] = "R", [UI_BIND_ZL] = "ZL", [UI_BIND_ZR] = "ZR", [UI_BIND_PLUS] = "Plus", [UI_BIND_MINUS] = "Minus",
    [UI_BIND_LEFT] = "ปุ่มทิศทางซ้าย", [UI_BIND_UP] = "ปุ่มทิศทางขึ้น", [UI_BIND_RIGHT] = "ปุ่มทิศทางขวา",
    [UI_BIND_DOWN] = "ปุ่มทิศทางลง",
    [UI_BIND_LSTICK_LEFT] = "เคลื่อนที่ไปทางซ้าย", [UI_BIND_LSTICK_UP] = "เคลื่อนที่ไปข้างหน้า", [UI_BIND_LSTICK_RIGHT] = "เคลื่อนที่ไปทางขวา",
    [UI_BIND_LSTICK_DOWN] = "เคลื่อนที่ถอยหลัง",
    [UI_BIND_RSTICK_LEFT] = "กล้องซ้าย", [UI_BIND_RSTICK_UP] = "กล้องขึ้น", [UI_BIND_RSTICK_RIGHT] = "กล้องขวา",
    [UI_BIND_RSTICK_DOWN] = "กล้องลง",
    [UI_BIND_DESC_A] = "โต้ตอบ หยิบ พูดคุย", [UI_BIND_DESC_B] = "วิ่ง ยกเลิก ย้อนกลับ",
    [UI_BIND_DESC_X] = "กระโดด", [UI_BIND_DESC_Y] = "โจมตี", [UI_BIND_DESC_LCLICK] = "ย่อตัว",
    [UI_BIND_DESC_RCLICK] = "มุมมองบุคคลที่หนึ่ง", [UI_BIND_DESC_L] = "ความสามารถ",
    [UI_BIND_DESC_R] = "ขว้างอาวุธ", [UI_BIND_DESC_ZL] = "โล่ ล็อกเป้า", [UI_BIND_DESC_ZR] = "ธนู",
    [UI_BIND_DESC_PLUS] = "เมนู ช่องเก็บของ", [UI_BIND_DESC_MINUS] = "แผนที่",
    [UI_BIND_DESC_DPAD] = "เลือกด่วน",
    [UI_BIND_DESC_MOVE] = "ควบคุม DK เหมือนก้านซ้าย ก้านซ้ายของคอนโทรลเลอร์ก็ใช้ได้เสมอ",
    [UI_BIND_DESC_CAMERA] = "หมุนกล้องเหมือนก้านขวา เมาส์และก้านขวาของคอนโทรลเลอร์ก็"
                            "ใช้ได้เสมอ",
    [UI_DKB_BIND_A] = "กระโดด ยืนยันตัวเลือกในเมนู",
    [UI_DKB_BIND_B] = "ต่อยลง ย้อนกลับในเมนู",
    [UI_DKB_BIND_X] = "ต่อยขึ้น",
    [UI_DKB_BIND_Y] = "ต่อยไปข้างหน้า หรือฟาดก้อนดินที่ถืออยู่",
    [UI_DKB_BIND_LCLICK] = "ใช้การกระทำของการกดก้านซ้ายที่กำหนดไว้ในการควบคุมของ Bananza",
    [UI_DKB_BIND_RCLICK] = "ใช้การกระทำของการกดก้านขวาที่กำหนดไว้ในการควบคุมของ Bananza",
    [UI_DKB_BIND_L] = "กดค้างเพื่อผิวปากและเปิดเผยเส้นทางไปยังเป้าหมายของคุณ",
    [UI_DKB_BIND_R] = "ใช้ตบมือเพื่อเก็บไอเทมใกล้ตัวและเปิดเผยวัตถุที่ซ่อนอยู่",
    [UI_DKB_BIND_ZL] = "ม้วนตัวไปข้างหน้า หรือเล่นเซิร์ฟพื้นดินขณะถือก้อนดิน",
    [UI_DKB_BIND_ZR] = "จับก้อนดินหรือขว้างก้อนดินที่ถืออยู่",
    [UI_DKB_BIND_PLUS] = "เปิดเมนูหยุดชั่วคราว",
    [UI_DKB_BIND_MINUS] = "เปิดแผนที่",
    [UI_DKB_BIND_LEFT] = "สลับไปร่างบานันซ่าที่ปลดล็อกแล้วก่อนหน้า",
    [UI_DKB_BIND_UP] = "เปิดเมนูสกิล",
    [UI_DKB_BIND_RIGHT] = "สลับไปร่างบานันซ่าที่ปลดล็อกแล้วถัดไป",
    [UI_DKB_BIND_DOWN] = "เปิดโหมดถ่ายภาพเมื่อใช้ได้",
    [UI_DKB_BIND_MOVE] = "เคลื่อนที่ดองกีคองไปทางนี้",
    [UI_DKB_BIND_CAMERA] = "หมุนกล้องไปทางนี้",
    [UI_KEY_SPACE] = "Space", [UI_KEY_TAB] = "Tab", [UI_KEY_LSHIFT] = "Shift ซ้าย", [UI_KEY_LCTRL] = "Ctrl ซ้าย",
    [UI_KEY_UP] = "ลูกศรขึ้น", [UI_KEY_DOWN] = "ลูกศรลง", [UI_KEY_LEFT] = "ลูกศรซ้าย",
    [UI_KEY_RIGHT] = "ลูกศรขวา",
    [UI_KEY_MOUSE_L] = "เมาส์ซ้าย", [UI_KEY_MOUSE_R] = "เมาส์ขวา", [UI_KEY_MOUSE_M] = "เมาส์กลาง",
    [UI_KEY_MOUSE_X1] = "เมาส์ 4", [UI_KEY_MOUSE_X2] = "เมาส์ 5",
    [UI_KEY_ENTER] = "Enter", [UI_KEY_BACKSPACE] = "Backspace", [UI_KEY_RSHIFT] = "Shift ขวา",
    [UI_KEY_RCTRL] = "Ctrl ขวา", [UI_KEY_LALT] = "Alt", [UI_KEY_CAPSLOCK] = "Caps Lock", [UI_KEY_INSERT] = "Insert",
    [UI_KEY_DELETE] = "Delete", [UI_KEY_HOME] = "Home", [UI_KEY_END] = "End", [UI_KEY_PAGEUP] = "Page Up",
    [UI_KEY_PAGEDOWN] = "Page Down", [UI_KEY_NUM_FMT] = "Num %s",
    [UI_KEY_WHEEL_UP] = "ล้อเลื่อนขึ้น", [UI_KEY_WHEEL_DOWN] = "ล้อเลื่อนลง",
    [UI_PAD_SOUTH] = "ปุ่มล่าง", [UI_PAD_EAST] = "ปุ่มขวา", [UI_PAD_WEST] = "ปุ่มซ้าย",
    [UI_PAD_NORTH] = "ปุ่มบน", [UI_PAD_LSTICK] = "ก้านซ้าย", [UI_PAD_RSTICK] = "ก้านขวา",
    [UI_PAD_L] = "ปุ่มบนซ้าย", [UI_PAD_R] = "ปุ่มบนขวา", [UI_PAD_START] = "Start", [UI_PAD_BACK] = "Back",
    [UI_PAD_DPAD_LEFT] = "ปุ่มทิศทางซ้าย", [UI_PAD_DPAD_UP] = "ปุ่มทิศทางขึ้น", [UI_PAD_DPAD_RIGHT] = "ปุ่มทิศทางขวา",
    [UI_PAD_DPAD_DOWN] = "ปุ่มทิศทางลง", [UI_PAD_ZL] = "ทริกเกอร์ซ้าย", [UI_PAD_ZR] = "ทริกเกอร์ขวา",
    [UI_PAD_LPADDLE1] = "ปุ่มหลังซ้าย", [UI_PAD_RPADDLE1] = "ปุ่มหลังขวา",
    [UI_PAD_LPADDLE2] = "ปุ่มหลังซ้าย 2", [UI_PAD_RPADDLE2] = "ปุ่มหลังขวา 2", [UI_PAD_TOUCHPAD] = "ทัชแพด",
    [UI_PAD_CROSS] = "กากบาท", [UI_PAD_CIRCLE] = "วงกลม", [UI_PAD_SQUARE] = "สี่เหลี่ยม", [UI_PAD_TRIANGLE] = "สามเหลี่ยม",

    [UI_MENU_MENU_LANG] = "ภาษาของการตั้งค่า", [UI_MENU_MENU_LANG_DESC] = "กำหนดภาษาของเมนูการตั้งค่าและข้อมูลประสิทธิภาพ ค่าเริ่มต้นของระบบจะตาม"
                             "ภาษาของระบบเมื่อเมนูมีภาษานั้น และใช้ภาษาอังกฤษในกรณีอื่น",
    [UI_MENU_MENU_LANG_AUTO] = "ค่าเริ่มต้นของระบบ",
    [UI_MENU_THEME] = "ธีมเมนู", [UI_MENU_THEME_DK] = "Donkey Kong", [UI_MENU_THEME_CLASSIC] = "คลาสสิก",
    [UI_MENU_THEME_DESC] = "เลือกธีม Donkey Kong หรือธีมคลาสสิกสีเขียวและทอง",
    [UI_MENU_HINT] = "คำแนะนำตอนเริ่ม", [UI_MENU_HINT_TEXT] = "F1 หรือ Minus + Plus: การตั้งค่าและออกจากเกม",
    [UI_MENU_STALE_BUILD] = "เกมนี้สร้างด้วย %s ส่วนโปรแกรมติดตั้งเป็น %s รันการติดตั้งอีกครั้งเพื่ออัปเดตเกม",
    [UI_MENU_HINT_DESC] = "แสดงวิธีเปิดเมนูการตั้งค่าสักครู่เมื่อเกมเริ่ม",

    [UI_MENU_ADV_WARNING] = "การตั้งค่าเหล่านี้ใช้สำหรับการทดสอบและแก้ไขปัญหา เปลี่ยนเมื่อรู้เหตุผลเท่านั้น",
    [UI_MENU_GROUP_SCHED] = "การจัดตารางงาน", [UI_MENU_GROUP_SHADERS] = "เชเดอร์และไปป์ไลน์",
    [UI_MENU_GROUP_TEXMEM] = "เท็กซ์เจอร์และหน่วยความจำ", [UI_MENU_GROUP_FIXES] = "การแก้ไขการเรนเดอร์",
    [UI_MENU_GROUP_VULKAN] = "Vulkan", [UI_MENU_GROUP_DIAG] = "การวินิจฉัย",
    [UI_MENU_ASYNC_PREEMPT] = "การแทรกคอร์เสมือน",
    [UI_MENU_ASYNC_PREEMPT_DESC] = "ให้เธรดของเกมขัดจังหวะเธรดอื่นบนคอร์เสมือนเดียวกันได้",
    [UI_MENU_PREEMPT_OFF] = "ปิด", [UI_MENU_PREEMPT_ON] = "เปิด", [UI_MENU_PREEMPT_INHERIT] = "สืบทอดเท่านั้น",
    [UI_MENU_REPLAY_ASYNC] = "เตรียมเฟรม GPU บนเธรดแยก",
    [UI_MENU_REPLAY_ASYNC_DESC] = "เตรียมเฟรมสำหรับ GPU บนเธรดแยกแทนเธรดของเกม เพิ่มความหน่วงได้สูงสุดหนึ่งเฟรม",
    [UI_MENU_REPLAY_THREADS] = "เธรดที่บันทึกเรนเดอร์พาสขนาดใหญ่",
    [UI_MENU_REPLAY_THREADS_DESC] = "บันทึกคำสั่งวาดของเรนเดอร์พาสขนาดใหญ่ด้วยเธรดจำนวนนี้พร้อมกัน อัตโนมัติใช้ 6 เธรดเมื่อมีโปรเซสเซอร์ตรรกะ 12 ตัวขึ้นไป และ 4 เธรดเมื่อมี 6 ถึง 11 ตัว (บน AMD เฉพาะการ์ดแยก บนไดรเวอร์เฉพาะหรือ RADV ซึ่งได้วัดผลไว้) ปิดจะบันทึกในเธรดเดียว เร็วขึ้นในฉากที่หนาแน่นบน CPU ที่มีหลายคอร์",
    [UI_MENU_TIMER_1MS] = "ตัวจับเวลา Windows 1 ms",
    [UI_MENU_TIMER_1MS_DESC] = "เพิ่มความละเอียดของตัวจับเวลาระบบเป็น 1 ms เพื่อให้จังหวะเฟรมสม่ำเสมอขึ้น",
    [UI_MENU_PIPE_WAIT] = "การจัดการคำสั่งวาดที่รอ",
    [UI_MENU_PIPE_WAIT_DESC] = "ค่าเริ่มต้นคงการจัดตารางปัจจุบันไว้ โดยสงวนเวิร์กเกอร์ไว้สำหรับคำสั่งวาดที่รอ แบบเก่า (วาด) ใช้การจัดตารางก่อนหน้า",
    [UI_MENU_PIPE_WAIT_DEFAULT] = "ค่าเริ่มต้น", [UI_MENU_PIPE_WAIT_DRAW] = "แบบเก่า (วาด)",
    [UI_MENU_PIPE_SKIP] = "คำสั่งวาดที่ข้ามขณะสร้างไปป์ไลน์",
    [UI_MENU_PIPE_SKIP_DESC] = "คำสั่งวาดแบบใดที่ถูกทิ้งแทนการรอไปป์ไลน์ของมัน",
    [UI_MENU_PIPE_SKIP_STRICT] = "เข้มงวด", [UI_MENU_PIPE_SKIP_ANY] = "ทั้งหมด",
    [UI_MENU_PIPE_SKIP_FULLSCREEN] = "พาสเต็มจอ",
    [UI_MENU_LIB_PREBUILD] = "สร้างไลบรารีสเตจล่วงหน้า",
    [UI_MENU_LIB_PREBUILD_DESC] = "สร้างไลบรารีสเตจของเชเดอร์ล่วงหน้าในเบื้องหลัง",
    [UI_MENU_LIB_PREBUILD_THREADS] = "เธรดสร้างไลบรารีสเตจล่วงหน้า",
    [UI_MENU_LIB_PREBUILD_THREADS_DESC] = "จำนวนเธรดที่ใช้สร้างล่วงหน้า อัตโนมัติจะเลือกจำนวนตาม CPU ของคุณ",
    [UI_MENU_PIPE_PREBUILD] = "สร้างไปป์ไลน์ล่วงหน้า",
    [UI_MENU_PIPE_PREBUILD_DESC] = "สร้างไปป์ไลน์ที่รู้จักล่วงหน้า",
    [UI_MENU_PREWARM_XLATE] = "อุ่นเครื่องตัวแปล",
    [UI_MENU_PREWARM_XLATE_DESC] = "เธรดที่แปลเชเดอร์ที่รู้จักตอนเริ่ม อัตโนมัติใช้ครึ่งหนึ่งของเธรด CPU ไม่เกิน 16",
    [UI_MENU_GPL] = "ไลบรารีไปป์ไลน์กราฟิก",
    [UI_MENU_GPL_DESC] = "ใช้ส่วนขยายไลบรารีไปป์ไลน์ของ Vulkan ปิดหากไดรเวอร์ของคุณทำงานผิดปกติกับมัน",
    [UI_MENU_ASTC] = "การถอดรหัสเท็กซ์เจอร์ ASTC", [UI_MENU_ASTC_DESC] = "ที่ที่ใช้ถอดรหัสเท็กซ์เจอร์ ASTC ที่ถูกบีบอัด",
    [UI_MENU_ASTC_AUTO] = "อัตโนมัติ", [UI_MENU_ASTC_GPU] = "เชเดอร์ GPU", [UI_MENU_ASTC_NATIVE] = "เนทีฟ",
    [UI_MENU_ASTC_CPU] = "CPU",
    [UI_MENU_MEMORY] = "โหมดหน่วยความจำ GPU", [UI_MENU_MEMORY_DESC] = "วิธีแชร์หน่วยความจำของเกมกับ GPU",
    [UI_MENU_MEMORY_AUTO] = "อัตโนมัติ", [UI_MENU_MEMORY_IMPORT] = "นำเข้า", [UI_MENU_MEMORY_MIRROR] = "มิเรอร์",
    [UI_MENU_MEMORY_VERIFY] = "ตรวจสอบ",
    [UI_MENU_TEX_ALIAS] = "การซ้อนเท็กซ์เจอร์", [UI_MENU_TEX_ALIAS_DESC] = "เท็กซ์เจอร์ใหม่ที่สร้างทับหน่วยความจำของเท็กซ์เจอร์ที่ยังใช้อยู่จะเริ่มด้วยเนื้อหานั้นแทนที่จะว่างเปล่า",
    [UI_MENU_TEX_VRAM_PRESSURE] = "ขีดจำกัดหน่วยความจำเท็กซ์เจอร์", [UI_MENU_TEX_VRAM_PRESSURE_DESC] = "เปอร์เซ็นต์ของหน่วยความจำวิดีโอที่เมื่อเกินแล้วเท็กซ์เจอร์ที่เกมปล่อยแล้วจะถูกทิ้ง (จะโหลดกลับจากที่เก็บข้อมูลเมื่อใช้อีก) 0 คือเก็บไว้",
    [UI_MENU_ASTC_BC] = "บีบอัด ASTC เป็น BC3", [UI_MENU_ASTC_BC_DESC] = "เมื่อใช้ตัวถอดรหัส GPU: เข้ารหัสเท็กซ์เจอร์ ASTC ที่ถอดรหัสแล้วเป็น BC3 ใหม่ ใช้หน่วยความจำวิดีโอหนึ่งในสี่ สำหรับ GPU ที่มี 4 GB หรือน้อยกว่า เท็กซ์เจอร์จะเป็นบล็อกมากขึ้นเล็กน้อย",
    [UI_MENU_LOD_GUARD] = "ตัวป้องกัน LOD", [UI_MENU_LOD_GUARD_DESC] = "ป้องกันวัตถุกะพริบผิดที่หรือฉากไกลที่แบนราบเป็นเวลาหนึ่งเฟรม โดยรอให้เกมเขียนข้อมูลระดับรายละเอียดใหม่เสร็จก่อนที่ GPU จะอ่าน",
    [UI_MENU_FIX_C0] = "แก้ไขคอนสแตนต์บัฟเฟอร์",
    [UI_MENU_FIX_C0_DESC] = "เติมคอนสแตนต์แบงก์ c0 ที่ไดรเวอร์สงวนไว้ (ขนาดสตอเรจ ขนาดดิสแพตช์ ขนาดจุด อินสแตนซ์ฐาน) แทนการอ่านค่าศูนย์",
    [UI_MENU_FIX_ZERO] = "เติมศูนย์ให้หน่วยความจำ GPU ใหม่",
    [UI_MENU_FIX_ZERO_DESC] = "พูลหน่วยความจำ GPU ใหม่จะเริ่มด้วยค่าศูนย์ เหมือนหน่วยความจำของ Switch",
    [UI_MENU_LIST_RESTART] = "พริมิทีฟรีสตาร์ตบนลิสต์",
    [UI_MENU_LIST_RESTART_DESC] = "ใช้พริมิทีฟรีสตาร์ตของเกมกับคำสั่งวาดสามเหลี่ยมแบบลิสต์ เหมือนที่ Switch ทำ หากไม่ใช้ ดัชนีรีสตาร์ตจะถูกวาดเป็นจุดยอด: เกิดสามเหลี่ยมยาวยืด เช่นบนแผนที่ ต้องใช้ GPU ที่มี primitiveTopologyListRestart",
    [UI_MENU_BIND_SKIP] = "ข้ามการผูกซ้ำ",
    [UI_MENU_BIND_SKIP_DESC] = "การเพิ่มประสิทธิภาพ: ข้ามการผูกที่ไม่เปลี่ยนแปลง",
    [UI_MENU_SHADER_MEMO] = "ความจำเชเดอร์", [UI_MENU_SHADER_MEMO_DESC] = "การเพิ่มประสิทธิภาพ: จำผลการค้นหาเชเดอร์",
    [UI_MENU_PIPE_MEMO] = "ความจำไปป์ไลน์", [UI_MENU_PIPE_MEMO_DESC] = "การเพิ่มประสิทธิภาพ: ใช้ไปป์ไลน์ของคำสั่งวาดก่อนหน้าซ้ำเมื่อสถานะซ้ำกัน",
    [UI_MENU_TEX_MEMO] = "ความจำการผูกเท็กซ์เจอร์", [UI_MENU_TEX_MEMO_DESC] = "การเพิ่มประสิทธิภาพ: จำดีสคริปเตอร์ของเท็กซ์เจอร์ระหว่างคำสั่งวาด",
    [UI_MENU_DESC_TEMPLATE] = "เทมเพลตดีสคริปเตอร์",
    [UI_MENU_DESC_TEMPLATE_DESC] = "การเพิ่มประสิทธิภาพ: อัปเดตดีสคริปเตอร์เป็นชุด",
    [UI_MENU_PUSH_SKIP] = "ข้ามพุชคอนสแตนต์ซ้ำ",
    [UI_MENU_PUSH_SKIP_DESC] = "การเพิ่มประสิทธิภาพ: ข้ามพุชคอนสแตนต์ที่ไม่เปลี่ยนแปลง",
    [UI_MENU_SPLIT_DRAWS] = "ส่งงาน GPU ก่อนกำหนด",
    [UI_MENU_SPLIT_DRAWS_DESC] = "ส่งงาน GPU เป็นส่วน ๆ ทุก N คำสั่งวาดระหว่างพาส เพื่อให้ GPU เริ่มเร็วขึ้น 0 คือปิด",
    [UI_MENU_VK_VALIDATION] = "เลเยอร์ตรวจสอบ",
    [UI_MENU_VK_VALIDATION_DESC] = "ตรวจสอบทุกการเรียก Vulkan และทำให้เกมช้าลงมาก",
    [UI_MENU_VK_VALIDATION_MISSING] = "ยังไม่ได้ติดตั้งเลเยอร์ตรวจสอบ",
    [UI_MENU_VK_DYN_VERTEX] = "สถานะเวอร์เท็กซ์แบบไดนามิก",
    [UI_MENU_VK_DYN_VERTEX_DESC] = "บังคับเปิดหรือปิดอินพุตเวอร์เท็กซ์แบบไดนามิก ค่าเริ่มต้นขึ้นอยู่กับ GPU",
    [UI_MENU_VK_DYN_A2C] = "อัลฟาเป็นโคเวอเรจแบบไดนามิก",
    [UI_MENU_VK_DYN_A2C_DESC] = "บังคับเปิดหรือปิดอัลฟาเป็นโคเวอเรจแบบไดนามิก ค่าเริ่มต้น: ปิดบนไดรเวอร์ของ AMD สำหรับ RDNA 2 และ"
                                "รุ่นเก่ากว่า ซึ่งวาดตัวละครเป็นสีดำเมื่อเปิด และเปิดบนอุปกรณ์อื่น",
    [UI_MENU_VK_SUBGROUP_PIN] = "ตรึงขนาดซับกรุ๊ป", [UI_MENU_VK_SUBGROUP_PIN_DESC] = "กำหนดขนาดซับกรุ๊ปของเชเดอร์แบบคงที่",
    [UI_MENU_TRACE] = "บันทึกประสิทธิภาพ", [UI_MENU_TRACE_DESC] = "เขียนเวลาเฟรมลงไฟล์",
    [UI_MENU_FLIGHT] = "เครื่องบันทึกเหตุการณ์",
    [UI_MENU_FLIGHT_DESC] = "เก็บประวัติสั้น ๆ และบันทึกเมื่อเฟรมค้าง",
    [UI_MENU_FLIGHT_SPIKE_MS] = "เกณฑ์การค้าง (ms)",
    [UI_MENU_FLIGHT_SPIKE_MS_DESC] = "เวลาเฟรมที่นับว่าค้าง",
    [UI_MENU_INPUT_RECORD] = "การบันทึกอินพุต",
    [UI_MENU_INPUT_RECORD_DESC] = "เขียนอินพุตของคุณลงไฟล์สำหรับรายงานข้อบกพร่อง",
    [UI_MENU_OPEN_LOG] = "เปิดโฟลเดอร์บันทึก", [UI_MENU_OPEN_LOG_DESC] = "แสดงโฟลเดอร์ที่มีไฟล์บันทึก",
    [UI_MENU_COPY_INFO] = "คัดลอกข้อมูลระบบ",
    [UI_MENU_COPY_INFO_DESC] = "คัดลอก GPU, ไดรเวอร์, CPU, RAM และการตั้งค่าที่เปลี่ยนไปไปยังคลิปบอร์ด",
    [UI_MENU_SAVE_REPORT] = "บันทึกรายงานข้อบกพร่อง",
    [UI_MENU_SAVE_REPORT_DESC] = "เขียนไฟล์ zip ที่มีข้อมูลระบบ บันทึก และการตั้งค่าลงในโฟลเดอร์รายงานข้างๆ dkb.exe แล้วแสดงให้ดู แนบไฟล์นี้ไปกับ GitHub issue",
    [UI_MENU_SAVE_REPORT_DONE] = "บันทึกแล้ว",
    [UI_MENU_COPY_INFO_DONE] = "คัดลอกแล้ว", [UI_MENU_ACTION_FAILED] = "ไม่สำเร็จ",
    [UI_MENU_RESET] = "รีเซ็ตการตั้งค่าทั้งหมดเป็นค่าเริ่มต้น", [UI_MENU_RESET_DESC] = "มีผลกับทุกแท็บ",
    [UI_MENU_RESET_CONFIRM] = "รีเซ็ตทุกการตั้งค่าเป็นค่าเริ่มต้นหรือไม่", [UI_MENU_RESET_YES] = "รีเซ็ต",
    [UI_MENU_RESET_NO] = "ยกเลิก",
    [UI_MENU_TAB_MODS] = "ม็อด",
    [UI_MENU_MODS_NOTE] = "การเปลี่ยนแปลงมีผลเมื่อเริ่มเกมครั้งถัดไป คลิกม็อดหรือกด A เพื่อเปิดหรือปิด ซ้ายและขวาใช้ย้ายลำดับ และม็อดแรกจะชนะเมื่อสองม็อดใช้ไฟล์เดียวกัน",
    [UI_MENU_MODS_EMPTY] = "ยังไม่มีม็อด ใส่แต่ละม็อดในโฟลเดอร์ของตัวเองภายในโฟลเดอร์ mods ข้างๆ dkb.exe (เปิดโฟลเดอร์ม็อดด้านล่าง) แล้วรีสตาร์ทเกม ดู docs/mods.md",
    [UI_MENU_MODS_OFF] = "ม็อดถูกปิดอยู่ (DKB_ROMFS_MODS=0)",
    [UI_MENU_MODS_OPEN] = "เปิดโฟลเดอร์ม็อด",
    [UI_MENU_MODS_OPEN_DESC] = "แสดงโฟลเดอร์ mods ข้างๆ dkb.exe และสร้างให้หากยังไม่มี",
    [UI_MENU_MODS_LOOSE] = "ไฟล์แยก",
    [UI_MENU_MODS_BY] = "โดย %s", [UI_MENU_MODS_FILES] = "%u ไฟล์",
    [UI_MENU_MODS_OVERRIDDEN] = "%u ไฟล์ถูกม็อดที่อยู่สูงกว่าแทนที่",
    [UI_MENU_MODS_PATCHES] = "แพตช์โค้ดต้องใช้การติดตั้ง",
    [UI_MENU_MODS_DETAIL] = "แทนที่ %u เพิ่ม %u โฟลเดอร์: %s (รูปแบบ %s)",
    [UI_MENU_TAB_DEBUG] = "ดีบัก",
    [UI_MENU_DBG_NOTE] = "สำหรับการทดสอบและรายงานข้อบกพร่อง: แสดงเพราะ debug_menu เปิดอยู่ใน dkb.ini (หรือ DKB_DEBUG_MENU=1) การเปลี่ยนสวิตช์ที่นี่อาจทำให้เกมช้าลงหรือไม่เสถียร",
    [UI_MENU_DBG_GROUP_LIVE] = "ตัวเลขสด",
    [UI_MENU_DBG_GROUP_SWITCHES] = "สวิตช์ดีบัก",
    [UI_MENU_DBG_GROUP_ACTIONS] = "รายงาน",
    [UI_MENU_DBG_FPS] = "เฟรมเรต",
    [UI_MENU_DBG_FRAME] = "เวลาเฟรม",
    [UI_MENU_DBG_REPLAY] = "เวลารีเพลย์",
    [UI_MENU_DBG_DRAWS] = "คำสั่งวาดต่อเฟรม",
    [UI_MENU_DBG_PIPES_BUILT] = "ไปป์ไลน์ที่สร้างแล้ว",
    [UI_MENU_DBG_PIPES_QUEUED] = "ไปป์ไลน์ที่อยู่ในคิว",
    [UI_MENU_DBG_PIPES_DESC] = "ไปป์ไลน์กราฟิกที่สร้างตั้งแต่เปิดแท็บนี้ครั้งแรกในเซสชันนี้ (ตัวนับทำงานขณะแสดงแท็บนี้หรือข้อมูลประสิทธิภาพแบบเต็ม)",
    [UI_MENU_DBG_COUNTER_DESC] = "อ่านอย่างเดียว อัปเดตขณะเปิดแท็บนี้",
    [UI_MENU_DBG_STALLS] = "การค้าง",
    [UI_MENU_DBG_STALLS_DESC] = "จำนวนครั้งที่ตัวเฝ้าระวังการค้างไม่พบเฟรมที่แสดงภายในเวลาดัมป์การค้าง แต่ละครั้งมีดัมป์ในบันทึก",
    [UI_MENU_DBG_PROFILE] = "โปรไฟล์อุปกรณ์",
    [UI_MENU_DBG_MODS] = "ม็อดที่ใช้งานอยู่",
    [UI_MENU_DBG_BUILD] = "เวอร์ชันเกม",
    [UI_MENU_DBG_FIX_VS_FAULT] = "ข้ามไลต์ควอด",
    [UI_MENU_DBG_FIX_VS_FAULT_ALL] = "ทุก GPU",
    [UI_MENU_DBG_FIX_VS_FAULT_DESC] = "การข้ามเวอร์เท็กซ์สเตจที่ทำให้ GPU ของ NVIDIA ผิดพลาดในช่วงลงสู่ Snow World (docs/dkb-testing.md) ทุก GPU จะใช้ทุกที่ เพื่อเปรียบเทียบกับอุปกรณ์ AMD ที่หลุด",
    [UI_MENU_DBG_STALL_DUMP] = "เวลาดัมป์การค้าง",
    [UI_MENU_DBG_STALL_DUMP_DESC] = "จำนวนวินาทีที่ไม่มีเฟรมแสดงก่อนที่บันทึกจะได้ดัมป์ตัวจัดตาราง 0 คือปิด",

    [UI_MENU_OV_FPS] = "%.0f FPS", [UI_MENU_OV_FPS_FG] = "%.0f (%.0f) FG", [UI_MENU_OV_FRAME_MS] = "%.1f ms", [UI_MENU_OV_GAME_PCT] = "เกม %.0f%%",
    [UI_MENU_OV_MAX_MS] = "สูงสุด %.1f ms",
    [UI_MENU_OV_GPU] = "GPU", [UI_MENU_OV_CPU] = "CPU", [UI_MENU_OV_RAM] = "RAM", [UI_MENU_OV_VRAM] = "VRAM",
    [UI_MENU_OV_TEMP] = "อุณหภูมิ", [UI_MENU_OV_POWER] = "กำลังไฟ", [UI_MENU_OV_CLOCK] = "ความถี่",
    [UI_MENU_OV_NONE] = "-",
    [UI_MENU_OV_REPLAY] = "เตรียมเฟรม GPU", [UI_MENU_OV_GPU_TIME] = "GPU ทำงานต่อเฟรม",
    [UI_MENU_OV_PIPE_WAIT] = "รอไปป์ไลน์",
    [UI_MENU_OV_SHADER_WAIT] = "รอเชเดอร์", [UI_MENU_OV_TEX_UPLOADS] = "อัปโหลดเท็กซ์เจอร์",
    [UI_MENU_OV_PART_GAME] = "เกม", [UI_MENU_OV_PART_TEX] = "รอเท็กซ์เจอร์", [UI_MENU_OV_PART_FENCE] = "รอ GPU",
    [UI_MENU_OV_PART_PRESENT] = "รอการแสดงผล", [UI_MENU_OV_PART_PACE] = "ขีดจำกัดเฟรม",
    [UI_MENU_OV_FMT_PCT] = "%.0f%%", [UI_MENU_OV_FMT_TEMP] = "%.0f °C", [UI_MENU_OV_FMT_POWER] = "%.0f W",
    [UI_MENU_OV_FMT_MHZ] = "%.0f MHz", [UI_MENU_OV_FMT_GB] = "%.1f GB", [UI_MENU_OV_FMT_GB_OF] = "/ %.1f GB",
    [UI_MENU_OV_GAME_GB] = "เกม %.1f GB", [UI_MENU_OV_FMT_MS] = "%.2f ms", [UI_MENU_OV_PER_FRAME] = "%.1f ต่อเฟรม",
    [UI_MENU_OV_WINDOW] = "หน้าต่าง", [UI_MENU_OV_OUTPUT] = "ภาพเกม", [UI_MENU_OV_SCENE] = "ฉาก 3D",
    [UI_MENU_OV_SCALING] = "การปรับขนาด", [UI_MENU_OV_LIMIT] = "ขีดจำกัดเฟรม", [UI_MENU_OV_PRESENT] = "การแสดงผล",
    [UI_MENU_OV_GAME_TIMING] = "จังหวะของเกม",
    [UI_MENU_OV_FMT_SIZE] = "%ux%u", [UI_MENU_OV_FMT_SCENE] = "%ux%u, %.0f%%",
    [UI_MENU_OV_FMT_UPSCALE] = "%ux%u -> %ux%u",
    [UI_MENU_OV_NO_UPSCALER] = "ไม่มีตัวขยายภาพ",
    [UI_MENU_OV_FMT_SHARP] = "%s, ความคมชัด %d%%", [UI_MENU_OV_SCALE_NONE] = "ไม่มี (1:1)",
    [UI_MENU_OV_SCALE_BILINEAR] = "ไบลิเนียร์",
};


static const Row rows[] = {
    {"en", text_en}, {"ja", text_ja}, {"fr", text_fr}, {"de", text_de}, {"it", text_it}, {"es", text_es},
    {"nl", text_nl}, {"pt", text_pt}, {"ru", text_ru}, {"zh-Hans", text_zh_hans}, {"zh-Hant", text_zh_hant},
    {"ko", text_ko}, {"pl", text_pl}, {"th", text_th},
    {"pt-BR", text_pt_br},   // menu only: ui_text_lang maps the game's pt-BR to "pt", never to this row
};

const char *ui_text_lang(const char *code) {
    static const struct { const char *code, *lang; } map[] = {
        {"en-US", "en"}, {"en-GB", "en"}, {"fr-CA", "fr"}, {"es-419", "es"}, {"pt-BR", "pt"},
        {"zh-CN", "zh-Hans"}, {"zh-TW", "zh-Hant"},
    };
    for (size_t i = 0; i < sizeof map / sizeof *map; i++)
        if (!strcmp(code, map[i].code)) return map[i].lang;
    return code;
}

static const Row *find_row(const char *lang) {
    for (size_t i = 0; i < sizeof rows / sizeof *rows; i++)
        if (!strcmp(rows[i].lang, lang)) return &rows[i];
    return NULL;
}

int ui_text_defined(const char *lang, UiTextId id) {
    const Row *r = find_row(lang);
    return (unsigned)id < UI_TEXT_COUNT && r && r->text[id] && *r->text[id];
}

const char *ui_text_in(const char *lang, UiTextId id) {
    if ((unsigned)id >= UI_TEXT_COUNT) return "";
    return ui_text_defined(lang, id) ? find_row(lang)->text[id] : rows[0].text[id];
}

const char *ui_text(UiTextId id) { return ui_text_in(ui_text_lang(ov_language()), id); }

// The menu languages: every language the game ships (Brazilian Portuguese as "pt-BR"). DKB_MENU_LANG names one of them
// ("zh" reads as Simplified Chinese, "pt" as Brazilian Portuguese); anything else (unset included) follows the system UI
// language, by its primary subtag ("ja", "pt-PT", "de_AT"...), with Chinese written in Taiwan, Hong Kong or Macao, or
// tagged Hant, read as Traditional; a system language the menu does not have gives English.
static const char *const MENU_LANGS[] = {"en", "ja", "fr", "de", "it", "es", "nl", "ru", "zh-Hans", "zh-Hant", "ko",
                                         "pt-BR", "pl", "th"};

static const char *menu_lang_of(const char *tag, int exact) {
    if (!tag || !*tag) return NULL;
    for (size_t i = 0; i < sizeof MENU_LANGS / sizeof *MENU_LANGS; i++)
        if (!strcmp(tag, MENU_LANGS[i])) return MENU_LANGS[i];
    size_t n = strcspn(tag, "-_");
    if (n == 2 && !strncmp(tag, "zh", 2)) {
        const char *rest = tag + 2;
        int hant = strstr(rest, "Hant") || strstr(rest, "TW") || strstr(rest, "HK") || strstr(rest, "MO");
        return hant ? "zh-Hant" : "zh-Hans";
    }
    if (n == 2 && !strncmp(tag, "pt", 2)) return "pt-BR";
    if (exact && tag[n]) return NULL;   // a set value names a language exactly ("zh" and "pt" aside)
    for (size_t i = 0; i < sizeof MENU_LANGS / sizeof *MENU_LANGS; i++)
        if (strlen(MENU_LANGS[i]) == 2 && n == 2 && !strncmp(tag, MENU_LANGS[i], 2)) return MENU_LANGS[i];
    return NULL;
}

static const char *resolve_menu_lang(void) {
    const char *set = menu_lang_of(cfg_value("DKB_MENU_LANG"), 1);
    if (set) return set;
    const char *sys = menu_lang_of(plat_ui_language(), 0);
    return sys ? sys : "en";
}

const char *menu_lang(void) {
    static _Atomic(const char *) lang = "en";
    static _Atomic unsigned seen = ~0u;
    unsigned v = cfg_version();
    if (v != atomic_load_explicit(&seen, memory_order_relaxed)) {
        atomic_store_explicit(&lang, resolve_menu_lang(), memory_order_relaxed);
        atomic_store_explicit(&seen, v, memory_order_relaxed);
    }
    return atomic_load_explicit(&lang, memory_order_relaxed);
}

const char *menu_text(UiTextId id) { return ui_text_in(menu_lang(), id); }


