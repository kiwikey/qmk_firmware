# The firmware depends on VIA throughout (dynamic keymap on screen, custom
# settings block in EEPROM, raw HID config), so it's enabled for every keymap.
VIA_ENABLE            = yes

I2C_DRIVER_REQUIRED   = yes
SPI_DRIVER_REQUIRED   = yes
SEND_STRING_ENABLE    = yes
KEYCODE_STRING_ENABLE = yes
DEFERRED_EXEC_ENABLE  = yes
COMBO_ENABLE          = yes

INTROSPECTION_KEYMAP_C = features/combos.c

# OTA UPDATE - in-firmware updater driven by the web page (webusb3/, protocol: webusb3/PROTOCOL.md).
# Self-contained: set to "no" (or delete this block, features/ota_update.* and the hook at the top of
# via_command_kb() in features/via_custom.c) to remove it completely.
OTA_UPDATE_ENABLE     = yes
ifeq ($(strip $(OTA_UPDATE_ENABLE)), yes)
  OPT_DEFS += -DOTA_UPDATE_ENABLE
  SRC += features/ota_update.c
endif

# QUANTUM PAINTER - choose only 1 driver to enable
QUANTUM_PAINTER_ENABLE = yes
# QUANTUM_PAINTER_DRIVERS += ili9341_spi
QUANTUM_PAINTER_DRIVERS += st7789_spi

# CUSTOM MATRIX
CUSTOM_MATRIX = lite
SRC += matrix.c

# OTHERS
QUANTUM_LIB_SRC += i2c_master.c
SRC += \
	features/via_custom.c               \
	features/eeprom_custom.c            \
	features/knob_custom.c              \
	features/via_extra.c                      \
	sensor/sensors_handler.c            \
	sensor/as5600.c

# QP SOURCE FILES
SRC += \
	display/qp_graphics.c               \
	display/ui_mode.c                   \
	display/qp_custom_api.c             \
	display/qp_includes.c               \
	display/widgets/qp_menu.c           \
	display/widgets/qp_widget_matrix.c  \
	display/widgets/qp_widget_layer.c   \
	display/widgets/qp_widget_knob.c    \
	display/widgets/qp_widget_status.c  \
	display/widgets/qp_widget_breakout.c\
	display/widgets/qp_widget_screensaver.c\
	display/widgets/screensaver_matrix_rain.c\
	display/widgets/screensaver_sleeping_zzz.c\
	display/widgets/screensaver_starry_night.c\
	display/widgets/tutorial.c

# FONTS
SRC += \
	display/resources/fonts/thintel32.qff.c         \
	display/resources/fonts/font_oled.qff.c         \
	display/resources/fonts/nanoplex16.qff.c        \
	display/resources/fonts/nanoplex32.qff.c        \
	display/resources/fonts/font16.qff.c

# ICONS
SRC += \
	display/resources/icons/ico32_brightness.qgf.c  \
	display/resources/icons/ico16_arrow_up.qgf.c    \
	display/resources/icons/ico16_arrow_down.qgf.c  \
	display/resources/icons/ico16_arrow_right.qgf.c \
	display/resources/icons/ico12_arrow_left.qgf.c  \
	display/resources/icons/ico12_arrow_right.qgf.c \
	display/resources/icons/ico22_gear.qgf.c

# IMAGES & ANIMATIONS
SRC += \
	display/resources/graphics/gif_bootup01.qgf.c   \
	display/resources/graphics/knob.qgf.c           \
	display/resources/graphics/qr_inputzen_bb_120px.qgf.c \
	display/resources/graphics/qr_keygarden_120px.qgf.c

# (The old 22x22 batch, display/resources/icons/22x22/, is no longer built: the layer icon pool is the Papirus set below.
# The files stay on disk; only ico22_gear, the menu's title icon, is still compiled - see the ICONS block above.)

# ICONS - Papirus 22x22 set, 108 icons (display/resources/icons/papirus_set_22x22/). Loaded in qp_includes.c from
# display/qp_icons_papirus.def (+ qp_icons_papirus_data.h): a new icon needs a line in all three places.
SRC += \
	display/resources/icons/papirus_set_22x22/001_text-editor.qgf.c      \
	display/resources/icons/papirus_set_22x22/002_notes.qgf.c            \
	display/resources/icons/papirus_set_22x22/003_document.qgf.c         \
	display/resources/icons/papirus_set_22x22/004_spreadsheet.qgf.c      \
	display/resources/icons/papirus_set_22x22/005_presentation.qgf.c     \
	display/resources/icons/papirus_set_22x22/006_pdf.qgf.c              \
	display/resources/icons/papirus_set_22x22/007_calendar.qgf.c         \
	display/resources/icons/papirus_set_22x22/008_alarm-clock.qgf.c      \
	display/resources/icons/papirus_set_22x22/009_calculator.qgf.c       \
	display/resources/icons/papirus_set_22x22/010_office.qgf.c           \
	display/resources/icons/papirus_set_22x22/011_education.qgf.c        \
	display/resources/icons/papirus_set_22x22/012_mail.qgf.c             \
	display/resources/icons/papirus_set_22x22/013_chat.qgf.c             \
	display/resources/icons/papirus_set_22x22/014_browser.qgf.c          \
	display/resources/icons/papirus_set_22x22/015_rss-news.qgf.c         \
	display/resources/icons/papirus_set_22x22/016_podcast.qgf.c          \
	display/resources/icons/papirus_set_22x22/017_maps.qgf.c             \
	display/resources/icons/papirus_set_22x22/018_weather.qgf.c          \
	display/resources/icons/papirus_set_22x22/019_translator.qgf.c       \
	display/resources/icons/papirus_set_22x22/020_help.qgf.c             \
	display/resources/icons/papirus_set_22x22/021_graphics.qgf.c         \
	display/resources/icons/papirus_set_22x22/022_color-picker.qgf.c     \
	display/resources/icons/papirus_set_22x22/023_sliders.qgf.c          \
	display/resources/icons/papirus_set_22x22/024_image-viewer.qgf.c     \
	display/resources/icons/papirus_set_22x22/025_photo-camera.qgf.c     \
	display/resources/icons/papirus_set_22x22/026_video-camera.qgf.c     \
	display/resources/icons/papirus_set_22x22/027_screenshot.qgf.c       \
	display/resources/icons/papirus_set_22x22/028_video-player.qgf.c     \
	display/resources/icons/papirus_set_22x22/029_3d-model.qgf.c         \
	display/resources/icons/papirus_set_22x22/030_music-player.qgf.c     \
	display/resources/icons/papirus_set_22x22/031_microphone.qgf.c       \
	display/resources/icons/papirus_set_22x22/032_speaker.qgf.c          \
	display/resources/icons/papirus_set_22x22/033_guitar.qgf.c           \
	display/resources/icons/papirus_set_22x22/034_metronome.qgf.c        \
	display/resources/icons/papirus_set_22x22/035_terminal.qgf.c         \
	display/resources/icons/papirus_set_22x22/036_code.qgf.c             \
	display/resources/icons/papirus_set_22x22/037_development.qgf.c      \
	display/resources/icons/papirus_set_22x22/038_engineering.qgf.c      \
	display/resources/icons/papirus_set_22x22/039_science.qgf.c          \
	display/resources/icons/papirus_set_22x22/040_package.qgf.c          \
	display/resources/icons/papirus_set_22x22/041_toolbox.qgf.c          \
	display/resources/icons/papirus_set_22x22/042_settings.qgf.c         \
	display/resources/icons/papirus_set_22x22/043_system-monitor.qgf.c   \
	display/resources/icons/papirus_set_22x22/044_password.qgf.c         \
	display/resources/icons/papirus_set_22x22/045_keyboard.qgf.c         \
	display/resources/icons/papirus_set_22x22/046_games.qgf.c            \
	display/resources/icons/papirus_set_22x22/047_home.qgf.c             \
	display/resources/icons/papirus_set_22x22/048_folder.qgf.c           \
	display/resources/icons/papirus_set_22x22/049_trash.qgf.c            \
	display/resources/icons/papirus_set_22x22/050_love.qgf.c             \
	display/resources/icons/papirus_set_22x22/051_cool.qgf.c             \
	display/resources/icons/papirus_set_22x22/052_smile.qgf.c            \
	display/resources/icons/papirus_set_22x22/053_claude.qgf.c           \
	display/resources/icons/papirus_set_22x22/054_claude-code.qgf.c      \
	display/resources/icons/papirus_set_22x22/055_chatgpt.qgf.c          \
	display/resources/icons/papirus_set_22x22/056_obs-studio.qgf.c       \
	display/resources/icons/papirus_set_22x22/057_davinci-resolve.qgf.c  \
	display/resources/icons/papirus_set_22x22/058_premiere-pro.qgf.c     \
	display/resources/icons/papirus_set_22x22/059_after-effects.qgf.c    \
	display/resources/icons/papirus_set_22x22/060_animate.qgf.c          \
	display/resources/icons/papirus_set_22x22/061_photoshop.qgf.c        \
	display/resources/icons/papirus_set_22x22/062_illustrator.qgf.c      \
	display/resources/icons/papirus_set_22x22/063_indesign.qgf.c         \
	display/resources/icons/papirus_set_22x22/064_lightroom.qgf.c        \
	display/resources/icons/papirus_set_22x22/065_figma.qgf.c            \
	display/resources/icons/papirus_set_22x22/066_blender.qgf.c          \
	display/resources/icons/papirus_set_22x22/067_prusaslicer.qgf.c      \
	display/resources/icons/papirus_set_22x22/068_bambu-studio.qgf.c     \
	display/resources/icons/papirus_set_22x22/069_kicad.qgf.c            \
	display/resources/icons/papirus_set_22x22/070_audition.qgf.c         \
	display/resources/icons/papirus_set_22x22/071_audacity.qgf.c         \
	display/resources/icons/papirus_set_22x22/072_ardour.qgf.c           \
	display/resources/icons/papirus_set_22x22/073_reaper.qgf.c           \
	display/resources/icons/papirus_set_22x22/074_plexamp.qgf.c          \
	display/resources/icons/papirus_set_22x22/075_spotify.qgf.c          \
	display/resources/icons/papirus_set_22x22/076_vs-code.qgf.c          \
	display/resources/icons/papirus_set_22x22/077_cursor.qgf.c           \
	display/resources/icons/papirus_set_22x22/078_sublime-text.qgf.c     \
	display/resources/icons/papirus_set_22x22/079_atom.qgf.c             \
	display/resources/icons/papirus_set_22x22/080_github.qgf.c           \
	display/resources/icons/papirus_set_22x22/081_alacritty.qgf.c        \
	display/resources/icons/papirus_set_22x22/082_kitty.qgf.c            \
	display/resources/icons/papirus_set_22x22/083_ghostty.qgf.c          \
	display/resources/icons/papirus_set_22x22/084_wezterm.qgf.c          \
	display/resources/icons/papirus_set_22x22/085_notion.qgf.c           \
	display/resources/icons/papirus_set_22x22/086_obsidian.qgf.c         \
	display/resources/icons/papirus_set_22x22/087_word.qgf.c             \
	display/resources/icons/papirus_set_22x22/088_excel.qgf.c            \
	display/resources/icons/papirus_set_22x22/089_powerpoint.qgf.c       \
	display/resources/icons/papirus_set_22x22/090_outlook.qgf.c          \
	display/resources/icons/papirus_set_22x22/091_thunderbird.qgf.c      \
	display/resources/icons/papirus_set_22x22/092_rescuetime.qgf.c       \
	display/resources/icons/papirus_set_22x22/093_chrome.qgf.c           \
	display/resources/icons/papirus_set_22x22/094_firefox.qgf.c          \
	display/resources/icons/papirus_set_22x22/095_brave.qgf.c            \
	display/resources/icons/papirus_set_22x22/096_opera.qgf.c            \
	display/resources/icons/papirus_set_22x22/097_zoom.qgf.c             \
	display/resources/icons/papirus_set_22x22/098_teams.qgf.c            \
	display/resources/icons/papirus_set_22x22/099_slack.qgf.c            \
	display/resources/icons/papirus_set_22x22/100_discord.qgf.c          \
	display/resources/icons/papirus_set_22x22/101_teamviewer.qgf.c       \
	display/resources/icons/papirus_set_22x22/102_steam.qgf.c            \
	display/resources/icons/papirus_set_22x22/103_retroarch.qgf.c    \
	display/resources/icons/papirus_set_22x22/104_globe.qgf.c            \
	display/resources/icons/papirus_set_22x22/105_house.qgf.c            \
	display/resources/icons/papirus_set_22x22/106_mouse.qgf.c            \
	display/resources/icons/papirus_set_22x22/107_youtube-play.qgf.c     \
	display/resources/icons/papirus_set_22x22/108_money.qgf.c

# STRICTER CHECKS - not on by default. Uncomment for an occasional audit build
# (catches shadowed names and silent narrowing, e.g. a uint16_t stored into a
# uint8_t). QMK core headers trip some of these too, so pair it with
# ALLOW_WARNINGS = yes and read the warnings for this keyboard's own files.
# EXTRAFLAGS += -Wshadow -Wconversion
# ALLOW_WARNINGS = yes
