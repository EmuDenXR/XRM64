/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *
 *   Mupen64plus - main.c                                                  *
 *   Mupen64Plus homepage: https://mupen64plus.org/                        *
 *   Copyright (C) 2012 CasualJames                                        *
 *   Copyright (C) 2008-2009 Richard Goedeken                              *
 *   Copyright (C) 2008 Ebenblues Nmn Okaygo Tillin9                       *
 *   Copyright (C) 2002 Hacktarux                                          *
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 *   This program is distributed in the hope that it will be useful,       *
 *   but WITHOUT ANY WARRANTY; without even the implied warranty of        *
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the         *
 *   GNU General Public License for more details.                          *
 *                                                                         *
 *   You should have received a copy of the GNU General Public License     *
 *   along with this program; if not, write to the                         *
 *   Free Software Foundation, Inc.,                                       *
 *   51 Franklin Street, Fifth Floor, Boston, MA 02110-1301, USA.          *
 * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

/* This is MUPEN64's main entry point. It contains code that is common
 * to both the gui and non-gui versions of mupen64. See
 * gui subdirectories for the gui-specific code.
 * if you want to implement an interface, you should look here
 */

#ifdef USE_SDL3
#include "RmgXrPaperGeneral.h"

#include <SDL3/SDL.h>
#else
#include <SDL.h>
#endif
#include <assert.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define M64P_CORE_PROTOTYPES 1
#include "api/callbacks.h"
#include "api/config.h"
#include "api/debugger.h"
#include "api/m64p_config.h"
#include "api/m64p_types.h"
#include "api/m64p_vidext.h"
#include "api/vidext.h"
#include "backends/api/audio_out_backend.h"
#include "backends/api/clock_backend.h"
#include "backends/api/controller_input_backend.h"
#include "backends/api/joybus.h"
#include "backends/api/rumble_backend.h"
#include "backends/api/storage_backend.h"
#include "backends/api/video_capture_backend.h"
#include "backends/plugins_compat/plugins_compat.h"
#include "backends/clock_ctime_plus_delta.h"
#include "backends/file_storage.h"
#include "cheat.h"
#include "device/device.h"
#include "device/dd/disk.h"
#include "device/controllers/vru_controller.h"
#include "device/controllers/paks/biopak.h"
#include "device/controllers/paks/mempak.h"
#include "device/controllers/paks/rumblepak.h"
#include "device/controllers/paks/transferpak.h"
#include "device/gb/gb_cart.h"
#include "device/pif/bootrom_hle.h"
#include "eventloop.h"
#include "main.h"
#include "osal/files.h"
#include "osal/preproc.h"
#include "osd/osd.h"
#include "plugin/plugin.h"
#if defined(PROFILE)
#include "profile.h"
#endif
#include "rom.h"
#include "savestates.h"
#include "screenshot.h"
#include "util.h"
#include "netplay.h"

#ifdef DBG
#include "debugger/dbg_debugger.h"
#endif

#ifdef WITH_LIRC
#include "lirc.h"
#endif //WITH_LIRC

/* version number for Core config section */
#define CONFIG_PARAM_VERSION 1.01

/** globals **/
m64p_handle g_CoreConfig = NULL;

m64p_frame_callback g_FrameCallback = NULL;

int         g_RomWordsLittleEndian = 0; // after loading, ROM words are in native N64 byte order (big endian). We will swap them on x86
int         g_EmulatorRunning = 0;      // need separate boolean to tell if emulator is running, since --nogui doesn't use a thread


int g_rom_pause;

struct cheat_ctx g_cheat_ctx;

/* g_mem_base is global to allow plugins early access (before device is initialized).
 * Do not use this variable directly in emulation code.
 * Initialization and DeInitialization of this variable is done at CoreStartup and CoreShutdown.
 */
void* g_mem_base = NULL;

uint32_t g_start_address = UINT32_C(0xa4000040);

struct device g_dev;

m64p_media_loader g_media_loader;

int g_gs_vi_counter = 0;

/** static (local) variables **/
static int   l_CurrentFrame = 0;         // frame counter
static int   l_TakeScreenshot = 0;       // Tell OSD Rendering callback to take a screenshot just before drawing the OSD
static int   l_SpeedFactor = 100;        // percentage of nominal game speed at which emulator is running
static int   l_FrameAdvance = 0;         // variable to check if we pause on next frame
static int   l_MainSpeedLimit = 1;       // insert delay during vi_interrupt to keep speed at real-time

static osd_message_t *l_msgVol = NULL;
static osd_message_t *l_msgFF = NULL;
static osd_message_t *l_msgPause = NULL;

/* compatible paks */
enum { PAK_MAX_SIZE = 5 };
static size_t l_paks_idx[GAME_CONTROLLERS_COUNT];
static void* l_paks[GAME_CONTROLLERS_COUNT][PAK_MAX_SIZE];
static const struct pak_interface* l_ipaks[PAK_MAX_SIZE];
static size_t l_pak_type_idx[6];

/* PRNG state - used for Mempaks ID generation */
static struct xoshiro256pp_state l_mpk_idgen;

/*********************************************************************************************************
* static functions
*/

static const char *get_savepathdefault(const char *configpath)
{
    static char path[1024];

    if (!configpath || (strlen(configpath) == 0)) {
        snprintf(path, 1024, "%ssave%c", ConfigGetUserDataPath(), OSAL_DIR_SEPARATORS[0]);
        path[1023] = 0;
    } else {
        snprintf(path, 1024, "%s%c", configpath, OSAL_DIR_SEPARATORS[0]);
        path[1023] = 0;
    }

    /* create directory if it doesn't exist */
    osal_mkdirp(path, 0700);

    return path;
}

static char *get_save_filename(void)
{
    static char filename[256];

    int format = ConfigGetParamInt(g_CoreConfig, "SaveFilenameFormat");

    if (format == 0) {
        snprintf(filename, 256, "%s", ROM_PARAMS.headername);
    } else /* if (format == 1) */ {
        if (strstr(ROM_SETTINGS.goodname, "(unknown rom)") == NULL) {
            snprintf(filename, 256, "%.32s-%.8s", ROM_SETTINGS.goodname, ROM_SETTINGS.MD5);
        } else if (ROM_HEADER.Name[0] != 0) {
            snprintf(filename, 256, "%s-%.8s", ROM_PARAMS.headername, ROM_SETTINGS.MD5);
        } else {
            snprintf(filename, 256, "unknown-%.8s", ROM_SETTINGS.MD5);
        }
    }

    /* sanitize filename */
    string_replace_chars(filename, ":<>\"/\\|?*", '_');

    return filename;
}

static char *get_mempaks_path(void)
{
    char *path;
    size_t size = 0;

    /* check if old file path exists, if it does then use that */
    path = formatstr("%s%s.mpk", get_savesrampath(), ROM_SETTINGS.goodname);
    if (get_file_size(path, &size) == file_ok && size > 0)
    {
        return path;
    }
    free(path);

    /* else use new path */
    return formatstr("%s%s.mpk", get_savesrampath(), get_save_filename());
}

static char *get_eeprom_path(void)
{
    char *path;
    size_t size = 0;

    /* check if old file path exists, if it does then use that */
    path = formatstr("%s%s.eep", get_savesrampath(), ROM_SETTINGS.goodname);
    if (get_file_size(path, &size) == file_ok && size > 0)
    {
        return path;
    }
    free(path);

    /* else use new path */
    return formatstr("%s%s.eep", get_savesrampath(), get_save_filename());
}

static char *get_sram_path(void)
{
    char *path;
    size_t size = 0;

    /* check if old file path exists, if it does then use that */
    path = formatstr("%s%s.sra", get_savesrampath(), ROM_SETTINGS.goodname);
    if (get_file_size(path, &size) == file_ok && size > 0)
    {
        return path;
    }
    free(path);

    /* else use new path */
    return formatstr("%s%s.sra", get_savesrampath(), get_save_filename());
}

static char *get_flashram_path(void)
{
    char *path;
    size_t size = 0;

    /* check if old file path exists, if it does then use that */
    path = formatstr("%s%s.fla", get_savesrampath(), ROM_SETTINGS.goodname);
    if (get_file_size(path, &size) == file_ok && size > 0)
    {
        return path;
    }
    free(path);

    /* else use new path */
    return formatstr("%s%s.fla", get_savesrampath(), get_save_filename());
}

static char *get_gb_ram_path(const char* gbrom, unsigned int control_id)
{
    return formatstr("%s%s.%u.sav", get_savesrampath(), gbrom, control_id);
}

static char *get_dd_disk_save_path(const char* disk, int format)
{
    char* filename = NULL;

    int len = strlen(disk);
    int has_expected_ext = (len >= 4 && (strcmp(disk + len - 4, ".ndd") == 0 || strcmp(disk + len - 4, ".d64") == 0));

    switch (format) {
    case 0: /* *.ndr,*.d6r, full disk content */
        if (has_expected_ext) {
            /* file has .ndd / .d64, so adjust existing extension */
            filename = formatstr("%s%s", get_savesrampath(), disk);
            len = strlen(filename);
            filename[len-1] = 'r';
        }
        else {
            /* file doesn't have .ndd / .d64 extension, so fallback to .ndr */
            filename = formatstr("%s%s.ndr", get_savesrampath(), disk);
        }
        break;
    case 1: /* *.ram, only RAM part is persisted */
        if (has_expected_ext) {
            /* file has .ndd / .d64, so adjust existing extension */
            filename = formatstr("%s%s", get_savesrampath(), disk);
            len = strlen(filename);
            filename[len-3] = 'r';
            filename[len-2] = 'a';
            filename[len-1] = 'm';
        }
        else {
            /* file doesn't have .ndd / .d64 extension, so fallback to .ram */
            filename = formatstr("%s%s.ram", get_savesrampath(), disk);
        }
        break;
    default:
        DebugMessage(M64MSG_WARNING, "Unexpected DD save format: %d", format);
        break;
    }
    return filename;
}


static m64p_error init_video_capture_backend(const struct video_capture_backend_interface** ivcap, void** vcap, m64p_handle config, const char* key)
{
    m64p_error err;

    const char* name = ConfigGetParamString(config, key);
    if (name == NULL) {
        DebugMessage(M64MSG_WARNING, "Couldn't get %s value. Using NULL value instead.", key);
    }

    /* try to find desired backend (by name) */
    *ivcap = get_video_capture_backend(name);

    /* handle not found case */
    if (*ivcap == NULL) {
        /* default to dummy backend */
        *ivcap = get_video_capture_backend(NULL);

        DebugMessage(M64MSG_WARNING, "Could not find %s video_capture_backend_interface. Using %s instead.",
            name, (*ivcap)->name);
    }

    /* build section name */
    char* section = formatstr("%s:%s", key, (*ivcap)->name);

    /* init backend */
    err = (*ivcap)->init(vcap, section);

    if (err == M64ERR_SUCCESS) {
        DebugMessage(M64MSG_INFO, "Using video capture backend: %s", (*ivcap)->name);
    }
    else {
        DebugMessage(M64MSG_ERROR, "Failed to initialize video capture backend %s: %s, falling back to dummy backend", (*ivcap)->name, CoreErrorMessage(err));
        /* fallback to dummy backend */
        *ivcap = get_video_capture_backend(NULL);
        (*ivcap)->init(vcap, section);
    }

    free(section);

    return err;
}

/*********************************************************************************************************
* helper functions
*/


const char *get_savestatepath(void)
{
    /* try to get the SaveStatePath string variable in the Core configuration section */
    return get_savepathdefault(ConfigGetParamString(g_CoreConfig, "SaveStatePath"));
}

const char *get_savesrampath(void)
{
    /* try to get the SaveSRAMPath string variable in the Core configuration section */
    return get_savepathdefault(ConfigGetParamString(g_CoreConfig, "SaveSRAMPath"));
}

const char *get_savestatefilename(void)
{
    /* return same file name as save files */
    return get_save_filename();
}

void main_message(m64p_msg_level level, unsigned int corner, const char *format, ...)
{
    va_list ap;
    char buffer[2049];
    va_start(ap, format);
    vsnprintf(buffer, 2047, format, ap);
    buffer[2048]='\0';
    va_end(ap);

    /* send message to on-screen-display if enabled */
    if (ConfigGetParamBool(g_CoreConfig, "OnScreenDisplay"))
        osd_new_message((enum osd_corner) corner, "%s", buffer);
    /* send message to front-end */
    DebugMessage(level, "%s", buffer);
}

static void main_check_inputs(void)
{
#ifdef WITH_LIRC
    lircCheckInput();
#endif
    SDL_PumpEvents();
}

/*********************************************************************************************************
* global functions, for adjusting the core emulator behavior
*/

int main_set_core_defaults(void)
{
    float fConfigParamsVersion;
    int bUpgrade = 0;

    if (ConfigGetParameter(g_CoreConfig, "Version", M64TYPE_FLOAT, &fConfigParamsVersion, sizeof(float)) != M64ERR_SUCCESS)
    {
        DebugMessage(M64MSG_WARNING, "No version number in 'Core' config section. Setting defaults.");
        ConfigDeleteSection("Core");
        ConfigOpenSection("Core", &g_CoreConfig);
    }
    else if (((int) fConfigParamsVersion) != ((int) CONFIG_PARAM_VERSION))
    {
        DebugMessage(M64MSG_WARNING, "Incompatible version %.2f in 'Core' config section: current is %.2f. Setting defaults.", fConfigParamsVersion, (float) CONFIG_PARAM_VERSION);
        ConfigDeleteSection("Core");
        ConfigOpenSection("Core", &g_CoreConfig);
    }
    else if ((CONFIG_PARAM_VERSION - fConfigParamsVersion) >= 0.0001f)
    {
        float fVersion = (float) CONFIG_PARAM_VERSION;
        ConfigSetParameter(g_CoreConfig, "Version", M64TYPE_FLOAT, &fVersion);
        DebugMessage(M64MSG_INFO, "Updating parameter set version in 'Core' config section to %.2f", fVersion);
        bUpgrade = 1;
    }

    /* parameters controlling the operation of the core */
    ConfigSetDefaultFloat(g_CoreConfig, "Version", (float) CONFIG_PARAM_VERSION,  "Mupen64Plus Core config parameter set version number.  Please don't change this version number.");
    ConfigSetDefaultBool(g_CoreConfig, "OnScreenDisplay", 1, "Draw on-screen display if True, otherwise don't draw OSD");
#if defined(DYNAREC)
    ConfigSetDefaultInt(g_CoreConfig, "R4300Emulator", 2, "Use Pure Interpreter if 0, Cached Interpreter if 1, or Dynamic Recompiler if 2 or more");
#else
    ConfigSetDefaultInt(g_CoreConfig, "R4300Emulator", 1, "Use Pure Interpreter if 0, Cached Interpreter if 1, or Dynamic Recompiler if 2 or more");
#endif
    ConfigSetDefaultBool(g_CoreConfig, "NoCompiledJump", 0, "Disable compiled jump commands in dynamic recompiler (should be set to False) ");
    ConfigSetDefaultBool(g_CoreConfig, "DisableExtraMem", 0, "Disable 4MB expansion RAM pack. May be necessary for some games");
    ConfigSetDefaultInt(g_CoreConfig, "CountPerOp", 0, "Force number of cycles per emulated instruction");
    ConfigSetDefaultInt(g_CoreConfig, "CountPerOpDenomPot", 0, "Reduce number of cycles per update by power of two when set greater than 0 (overclock)");
    ConfigSetDefaultBool(g_CoreConfig, "AutoStateSlotIncrement", 0, "Increment the save state slot after each save operation");
    ConfigSetDefaultInt(g_CoreConfig, "CurrentStateSlot", 0, "Save state slot (0-9) to use when saving/loading the emulator state");
    ConfigSetDefaultBool(g_CoreConfig, "EnableDebugger", 0, "Activate the R4300 debugger when ROM execution begins, if core was built with Debugger support");
    ConfigSetDefaultString(g_CoreConfig, "ScreenshotPath", "", "Path to directory where screenshots are saved. If this is blank, the default value of ${UserDataPath}/screenshot will be used");
    ConfigSetDefaultString(g_CoreConfig, "SaveStatePath", "", "Path to directory where emulator save states (snapshots) are saved. If this is blank, the default value of ${UserDataPath}/save will be used");
    ConfigSetDefaultString(g_CoreConfig, "SaveSRAMPath", "", "Path to directory where SRAM/EEPROM data (in-game saves) are stored. If this is blank, the default value of ${UserDataPath}/save will be used");
    ConfigSetDefaultString(g_CoreConfig, "SharedDataPath", "", "Path to a directory to search when looking for shared data files");
    ConfigSetDefaultBool(g_CoreConfig, "RandomizeInterrupt", 1, "Randomize PI/SI Interrupt Timing");
    ConfigSetDefaultInt(g_CoreConfig, "SiDmaDuration", -1, "Duration of SI DMA (-1: use per game settings)");
    ConfigSetDefaultString(g_CoreConfig, "GbCameraVideoCaptureBackend1", DEFAULT_VIDEO_CAPTURE_BACKEND, "Gameboy Camera Video Capture backend");
    ConfigSetDefaultInt(g_CoreConfig, "SaveDiskFormat", 1, "Disk Save Format (0: Full Disk Copy (*.ndr/*.d6r), 1: RAM Area Only (*.ram))");
    ConfigSetDefaultInt(g_CoreConfig, "SaveFilenameFormat", 1, "Save (SRAM/State) Filename Format (0: ROM Header Name, 1: Automatic (including partial MD5 hash))");

    /* handle upgrades */
    if (bUpgrade)
    {
        if (fConfigParamsVersion < 1.01f)
        {  // added separate SaveSRAMPath parameter in v1.01
            const char *pccSaveStatePath = ConfigGetParamString(g_CoreConfig, "SaveStatePath");
            if (pccSaveStatePath != NULL)
                ConfigSetParameter(g_CoreConfig, "SaveSRAMPath", M64TYPE_STRING, pccSaveStatePath);
        }
    }

    /* set config parameters for keyboard and joystick commands */
    return event_set_core_defaults();
}

void main_speeddown(int percent)
{
    if (netplay_is_init())
        return;

    if (l_SpeedFactor - percent > 10)  /* 10% minimum speed */
    {
        l_SpeedFactor -= percent;
        main_message(M64MSG_STATUS, OSD_BOTTOM_LEFT, "%s %d%%", "Playback speed:", l_SpeedFactor);
        audio.setSpeedFactor(l_SpeedFactor);
        StateChanged(M64CORE_SPEED_FACTOR, l_SpeedFactor);
    }
}

void main_speedup(int percent)
{
    if (netplay_is_init())
        return;

    if (l_SpeedFactor + percent < 300) /* 300% maximum speed */
    {
        l_SpeedFactor += percent;
        main_message(M64MSG_STATUS, OSD_BOTTOM_LEFT, "%s %d%%", "Playback speed:", l_SpeedFactor);
        audio.setSpeedFactor(l_SpeedFactor);
        StateChanged(M64CORE_SPEED_FACTOR, l_SpeedFactor);
    }
}

static void main_speedset(int percent)
{
    if (netplay_is_init())
        return;

    if (percent < 1 || percent > 1000)
    {
        DebugMessage(M64MSG_WARNING, "Invalid speed setting %i percent", percent);
        return;
    }
    // disable fast-forward if it's enabled
    main_set_fastforward(0);
    // set speed
    l_SpeedFactor = percent;
    main_message(M64MSG_STATUS, OSD_BOTTOM_LEFT, "%s %d%%", "Playback speed:", l_SpeedFactor);
    audio.setSpeedFactor(l_SpeedFactor);
    StateChanged(M64CORE_SPEED_FACTOR, l_SpeedFactor);
}

void main_set_fastforward(int enable)
{
    if (netplay_is_init())
        return;

    static int ff_state = 0;
    static int SavedSpeedFactor = 100;

    if (enable && !ff_state)
    {
        ff_state = 1; /* activate fast-forward */
        SavedSpeedFactor = l_SpeedFactor;
        l_SpeedFactor = 250;
        audio.setSpeedFactor(l_SpeedFactor);
        StateChanged(M64CORE_SPEED_FACTOR, l_SpeedFactor);
        // set fast-forward indicator
        l_msgFF = osd_new_message(OSD_TOP_RIGHT, "Fast Forward");
        osd_message_set_static(l_msgFF);
        osd_message_set_user_managed(l_msgFF);
    }
    else if (!enable && ff_state)
    {
        ff_state = 0; /* de-activate fast-forward */
        l_SpeedFactor = SavedSpeedFactor;
        audio.setSpeedFactor(l_SpeedFactor);
        StateChanged(M64CORE_SPEED_FACTOR, l_SpeedFactor);
        // remove message
        osd_delete_message(l_msgFF);
        l_msgFF = NULL;
    }

}

static void main_set_speedlimiter(int enable)
{
    if (netplay_is_init() && !netplay_lag())
        return;

    l_MainSpeedLimit = enable ? 1 : 0;
}

void main_speedlimiter_toggle(void)
{
    if (netplay_is_init())
        return;

    l_MainSpeedLimit = !l_MainSpeedLimit;
    main_set_speedlimiter(l_MainSpeedLimit);

    if (l_MainSpeedLimit) /* fix naturally occuring audio desync */
    {
        main_toggle_pause();
        SDL_Delay(1000);
        main_toggle_pause();
        main_message(M64MSG_STATUS, OSD_BOTTOM_LEFT, "Speed limiter enabled");
    }

    else
        main_message(M64MSG_STATUS, OSD_BOTTOM_LEFT, "Speed limiter disabled");
}

static int main_is_paused(void)
{
    return (g_EmulatorRunning && g_rom_pause);
}

void main_toggle_pause(void)
{
    if (!g_EmulatorRunning)
        return;

    if (netplay_is_init())
        return;

    if (g_rom_pause)
    {
        DebugMessage(M64MSG_STATUS, "Emulation continued.");
        if(l_msgPause)
        {
            osd_delete_message(l_msgPause);
            l_msgPause = NULL;
        }
        StateChanged(M64CORE_EMU_STATE, M64EMU_RUNNING);
    }
    else
    {
        if(l_msgPause)
            osd_delete_message(l_msgPause);

        DebugMessage(M64MSG_STATUS, "Emulation paused.");
        l_msgPause = osd_new_message(OSD_MIDDLE_CENTER, "Paused");
        osd_message_set_static(l_msgPause);
        osd_message_set_user_managed(l_msgPause);
        StateChanged(M64CORE_EMU_STATE, M64EMU_PAUSED);
    }

    g_rom_pause = !g_rom_pause;
    l_FrameAdvance = 0;
}

void main_advance_one(void)
{
    l_FrameAdvance = 1;
    g_rom_pause = 0;
    StateChanged(M64CORE_EMU_STATE, M64EMU_RUNNING);
}

static void main_draw_volume_osd(void)
{
    char msgString[64];
    const char *volString;

    // this calls into the audio plugin
    volString = audio.volumeGetString();
    if (volString == NULL)
    {
        strcpy(msgString, "Volume Not Supported.");
    }
    else
    {
        sprintf(msgString, "%s: %s", "Volume", volString);
    }

    // create a new message or update an existing one
    if (l_msgVol != NULL)
        osd_update_message(l_msgVol, "%s", msgString);
    else {
        l_msgVol = osd_new_message(OSD_MIDDLE_CENTER, "%s", msgString);
        osd_message_set_user_managed(l_msgVol);
    }
}

/* this function could be called as a result of a keypress, joystick/button movement,
   LIRC command, or 'testshots' command-line option timer */
void main_take_next_screenshot(void)
{
    l_TakeScreenshot = l_CurrentFrame + 1;
}

void main_state_set_slot(int slot)
{
    if (slot < 0 || slot > 9)
    {
        DebugMessage(M64MSG_WARNING, "Invalid savestate slot '%i' in main_state_set_slot().  Using 0", slot);
        slot = 0;
    }

    savestates_select_slot(slot);
}

void main_state_inc_slot(void)
{
    savestates_inc_slot();
}

void main_state_load(const char *filename)
{
    if (netplay_is_init())
        return;

    if (filename == NULL) // Save to slot
        savestates_set_job(savestates_job_load, savestates_type_m64p, NULL);
    else
        savestates_set_job(savestates_job_load, savestates_type_unknown, filename);
}

void main_state_save(int format, const char *filename)
{
    if (netplay_is_init())
        return;

    if (filename == NULL) // Save to slot
        savestates_set_job(savestates_job_save, savestates_type_m64p, NULL);
    else // Save to file
        savestates_set_job(savestates_job_save, (savestates_type)format, filename);
}

m64p_error main_core_state_query(m64p_core_param param, int *rval)
{
    switch (param)
    {
        case M64CORE_EMU_STATE:
            if (!g_EmulatorRunning)
                *rval = M64EMU_STOPPED;
            else if (g_rom_pause)
                *rval = M64EMU_PAUSED;
            else
                *rval = M64EMU_RUNNING;
            break;
        case M64CORE_VIDEO_MODE:
            if (!VidExt_VideoRunning())
                *rval = M64VIDEO_NONE;
            else if (VidExt_InFullscreenMode())
                *rval = M64VIDEO_FULLSCREEN;
            else
                *rval = M64VIDEO_WINDOWED;
            break;
        case M64CORE_SAVESTATE_SLOT:
            *rval = savestates_get_slot();
            break;
        case M64CORE_SPEED_FACTOR:
            *rval = l_SpeedFactor;
            break;
        case M64CORE_SPEED_LIMITER:
            *rval = l_MainSpeedLimit;
            break;
        case M64CORE_VIDEO_SIZE:
        {
            int width, height;
            if (!g_EmulatorRunning)
                return M64ERR_INVALID_STATE;
            main_get_screen_size(&width, &height);
            *rval = (width << 16) + height;
            break;
        }
        case M64CORE_AUDIO_VOLUME:
        {
            if (!g_EmulatorRunning)
                return M64ERR_INVALID_STATE;    
            return main_volume_get_level(rval);
        }
        case M64CORE_AUDIO_MUTE:
            *rval = main_volume_get_muted();
            break;
        case M64CORE_INPUT_GAMESHARK:
            *rval = event_gameshark_active();
            break;
        // these are only used for callbacks; they cannot be queried or set
        case M64CORE_SCREENSHOT_CAPTURED:
        case M64CORE_STATE_LOADCOMPLETE:
        case M64CORE_STATE_SAVECOMPLETE:
            return M64ERR_INPUT_INVALID;
        default:
            return M64ERR_INPUT_INVALID;
    }

    return M64ERR_SUCCESS;
}

m64p_error main_core_state_set(m64p_core_param param, int val)
{
    switch (param)
    {
        case M64CORE_EMU_STATE:
            if (!g_EmulatorRunning)
                return M64ERR_INVALID_STATE;
            if (val == M64EMU_STOPPED)
            {        
                /* this stop function is asynchronous.  The emulator may not terminate until later */
                main_stop();
                return M64ERR_SUCCESS;
            }
            else if (val == M64EMU_RUNNING)
            {
                if (main_is_paused())
                    main_toggle_pause();
                return M64ERR_SUCCESS;
            }
            else if (val == M64EMU_PAUSED)
            {    
                if (!main_is_paused())
                    main_toggle_pause();
                return M64ERR_SUCCESS;
            }
            return M64ERR_INPUT_INVALID;
        case M64CORE_VIDEO_MODE:
            if (!g_EmulatorRunning)
                return M64ERR_INVALID_STATE;
            if (val == M64VIDEO_WINDOWED)
            {
                if (VidExt_InFullscreenMode())
                    gfx.changeWindow();
                return M64ERR_SUCCESS;
            }
            else if (val == M64VIDEO_FULLSCREEN)
            {
                if (!VidExt_InFullscreenMode())
                    gfx.changeWindow();
                return M64ERR_SUCCESS;
            }
            return M64ERR_INPUT_INVALID;
        case M64CORE_SAVESTATE_SLOT:
            if (val < 0 || val > 9)
                return M64ERR_INPUT_INVALID;
            savestates_select_slot(val);
            return M64ERR_SUCCESS;
        case M64CORE_SPEED_FACTOR:
            if (!g_EmulatorRunning)
                return M64ERR_INVALID_STATE;
            main_speedset(val);
            return M64ERR_SUCCESS;
        case M64CORE_SPEED_LIMITER:
            main_set_speedlimiter(val);
            return M64ERR_SUCCESS;
        case M64CORE_VIDEO_SIZE:
        {
            // the front-end app is telling us that the user has resized the video output frame, and so
            // we should try to update the video plugin accordingly.  First, check state
            int width, height;
            if (!g_EmulatorRunning)
                return M64ERR_INVALID_STATE;
            width = (val >> 16) & 0xffff;
            height = val & 0xffff;
            // then call the video plugin.  if the video plugin supports resizing, it will resize its viewport and call
            // VidExt_ResizeWindow to update the window manager handling our opengl output window
            gfx.resizeVideoOutput(width, height);
            return M64ERR_SUCCESS;
        }
        case M64CORE_AUDIO_VOLUME:
            if (!g_EmulatorRunning)
                return M64ERR_INVALID_STATE;
            if (val < 0 || val > 100)
                return M64ERR_INPUT_INVALID;
            return main_volume_set_level(val);
        case M64CORE_AUDIO_MUTE:
            if ((main_volume_get_muted() && !val) || (!main_volume_get_muted() && val))
                return main_volume_mute();
            return M64ERR_SUCCESS;
        case M64CORE_INPUT_GAMESHARK:
            if (!g_EmulatorRunning)
                return M64ERR_INVALID_STATE;
            event_set_gameshark(val);
            return M64ERR_SUCCESS;
        // these are only used for callbacks; they cannot be queried or set
        case M64CORE_STATE_LOADCOMPLETE:
        case M64CORE_STATE_SAVECOMPLETE:
            return M64ERR_INPUT_INVALID;
        default:
            return M64ERR_INPUT_INVALID;
    }
}

m64p_error main_get_screen_size(int *width, int *height)
{
    gfx.readScreen(NULL, width, height, 0);
    return M64ERR_SUCCESS;
}

m64p_error main_read_screen(void *pixels, int bFront)
{
    int width_trash, height_trash;
    gfx.readScreen(pixels, &width_trash, &height_trash, bFront);
    return M64ERR_SUCCESS;
}

m64p_error main_volume_up(void)
{
    int level = 0;
    audio.volumeUp();
    main_draw_volume_osd();
    main_volume_get_level(&level);
    StateChanged(M64CORE_AUDIO_VOLUME, level);
    return M64ERR_SUCCESS;
}

m64p_error main_volume_down(void)
{
    int level = 0;
    audio.volumeDown();
    main_draw_volume_osd();
    main_volume_get_level(&level);
    StateChanged(M64CORE_AUDIO_VOLUME, level);
    return M64ERR_SUCCESS;
}

m64p_error main_volume_get_level(int *level)
{
    *level = audio.volumeGetLevel();
    return M64ERR_SUCCESS;
}

m64p_error main_volume_set_level(int level)
{
    audio.volumeSetLevel(level);
    main_draw_volume_osd();
    level = audio.volumeGetLevel();
    StateChanged(M64CORE_AUDIO_VOLUME, level);
    return M64ERR_SUCCESS;
}

m64p_error main_volume_mute(void)
{
    audio.volumeMute();
    main_draw_volume_osd();
    StateChanged(M64CORE_AUDIO_MUTE, main_volume_get_muted());
    return M64ERR_SUCCESS;
}

int main_volume_get_muted(void)
{
    return (audio.volumeGetLevel() == 0);
}

m64p_error main_reset(int do_hard_reset)
{
    if (do_hard_reset) {
        hard_reset_device(&g_dev);
    }
    else {
        soft_reset_device(&g_dev);
    }

    return M64ERR_SUCCESS;
}

/*********************************************************************************************************
* global functions, callbacks from the r4300 core or from other plugins
*/

static void video_plugin_render_callback(int bScreenRedrawn)
{
#ifdef M64P_OSD
    int bOSD = ConfigGetParamBool(g_CoreConfig, "OnScreenDisplay");
#endif /* M64P_OSD */

    // if the flag is set to take a screenshot, then grab it now
    if (l_TakeScreenshot != 0)
    {
        // if the OSD is enabled, and the screen has not been recently redrawn, then we cannot take a screenshot now because
        // it contains the OSD text.  Wait until the next redraw
#ifdef M64P_OSD
        if (!bOSD || bScreenRedrawn)
#endif /* M64P_OSD */
        {
            TakeScreenshot(l_TakeScreenshot - 1);  // current frame number +1 is in l_TakeScreenshot
            l_TakeScreenshot = 0; // reset flag
        }
    }

#ifdef M64P_OSD
    // if the OSD is enabled, then draw it now
    if (bOSD)
    {
        osd_render();
    }
#endif /* M64P_OSD */

    // if the input plugin specified a render callback, call it now
    if(input.renderCallback)
    {
        input.renderCallback();
    }
}

void new_frame(void)
{
    if (g_FrameCallback != NULL)
        (*g_FrameCallback)(l_CurrentFrame);

    /* advance the current frame */
    l_CurrentFrame++;

    if (l_FrameAdvance) {
        g_rom_pause = 1;
        l_FrameAdvance = 0;
        StateChanged(M64CORE_EMU_STATE, M64EMU_PAUSED);
    }
}

#include "RmgXrFramePacing.h"
static int reset_limiter_schedule = 1;
static void apply_speed_limiter(void)
{
    static unsigned long totalVIs = 0;
    static int resetOnce = 0;
    static int lastSpeedFactor = 100;
    static uint64_t StartFPSTime = 0;
    static const double defaultSpeedFactor = 100.0;
    uint64_t CurrentFPSTime = SDL_GetTicks();

    // calculate frame duration based upon ROM setting (50/60hz) and mupen64plus speed adjustment
    const double VILimitMilliseconds = 1000.0 / g_dev.vi.expected_refresh_rate;
    const double SpeedFactorMultiple = defaultSpeedFactor/l_SpeedFactor;
    const double AdjustedLimit = VILimitMilliseconds * SpeedFactorMultiple;

    //if this is the first time or we are resuming from pause
    if(reset_limiter_schedule || StartFPSTime == 0 || !resetOnce || lastSpeedFactor != l_SpeedFactor)
    {
       reset_limiter_schedule = 0;
       StartFPSTime = CurrentFPSTime;
       totalVIs = 0;
       resetOnce = 1;
    }
    else
    {
        ++totalVIs;
    }

    lastSpeedFactor = l_SpeedFactor;

#if defined(PROFILE)
    timed_section_start(TIMED_SECTION_IDLE);
#endif

#ifdef DBG
    if(g_DebuggerActive) DebuggerCallback(DEBUG_UI_VI, 0);
#endif

    double totalElapsedGameTime = AdjustedLimit*totalVIs;
    double elapsedRealTime = CurrentFPSTime - StartFPSTime;
    double sleepTime = totalElapsedGameTime - elapsedRealTime;

    //Reset if the sleep needed is an unreasonable value
    static const double minSleepNeeded = -50;
    static const double maxSleepNeeded = 50;
    if (sleepTime < minSleepNeeded && sleepTime >= -125.0 && !g_rom_pause &&
        !l_FrameAdvance && l_MainSpeedLimit && l_SpeedFactor == 100 && !netplay_is_init())
    {
        const char *setting = getenv("RMG_XR_FRAME_PACING");
        if (!setting && !strcmp(ROM_SETTINGS.MD5, "00E2920665F2329B95797A7EAABC2390"))
            setting = getenv("RMG_XR_CONKER_PACING");
        if (rmgxr_recover_lag(sleepTime, &StartFPSTime,
                getenv("RMG_XR_DIRECT_PRESENTING"), setting,
                l_SpeedFactor, l_MainSpeedLimit, 0))
            sleepTime = minSleepNeeded;
    }
    if(sleepTime < minSleepNeeded || sleepTime > (maxSleepNeeded*SpeedFactorMultiple))
    {
       resetOnce = 0;
    }


    if(l_MainSpeedLimit && sleepTime > 0 && sleepTime < maxSleepNeeded*SpeedFactorMultiple)
    {
        while(sleepTime >= 0) {
            SDL_Delay((unsigned int) sleepTime);

            CurrentFPSTime = SDL_GetTicks();
            elapsedRealTime = CurrentFPSTime - StartFPSTime;
            sleepTime = totalElapsedGameTime - elapsedRealTime;
        }
    }


#if defined(PROFILE)
    timed_section_end(TIMED_SECTION_IDLE);
#endif
}

/* TODO: make a GameShark module and move that there */
static void gs_apply_cheats(struct cheat_ctx* ctx)
{
    struct r4300_core* r4300 = &g_dev.r4300;

    if (g_gs_vi_counter < 60)
    {
        if (g_gs_vi_counter == 0)
            cheat_apply_cheats(ctx, r4300, ENTRY_BOOT);
        g_gs_vi_counter++;
    }
    else
    {
        cheat_apply_cheats(ctx, r4300, ENTRY_VI);
    }
}

static void pause_loop(void)
{
    if(g_rom_pause)
    {
        reset_limiter_schedule = 1;
        osd_render();  // draw Paused message in case gfx.updateScreen didn't do it
        VidExt_GL_SwapBuffers();
        while(g_rom_pause)
        {
            SDL_Delay(10);
            main_check_inputs();
        }
    }
}

/* called on vertical interrupt.
 * Allow the core to perform various things */
#include "RmgXrCoreTiming.h"
static rmgxr_core_timing rmgxr_core_times;
int rmgxr_core_timing_active=0;
uint64_t rmgxr_core_timing_tlb_maps=0;
uint64_t rmgxr_core_timing_rsp_begin(void){return SDL_GetPerformanceCounter();}
void rmgxr_core_timing_rsp_end(uint64_t start){uint64_t end=SDL_GetPerformanceCounter();if(end>=start)rmgxr_core_times.rsp+=end-start;++rmgxr_core_times.rsp_calls;}
static void rmgxr_core_timing_mark(unsigned phase){if(rmgxr_core_timing_active)rmgxr_ct_mark(&rmgxr_core_times,phase,SDL_GetPerformanceCounter());}
#include "RmgXrSm64CullProfile.h"
static void rmgxr_sm64_invalidate(void* user,uint32_t address,size_t size)
{
    invalidate_r4300_cached_code((struct r4300_core*)user,address,size);
}
static void rmgxr_sm64_cull_tick(void)
{
    const char* flag=getenv("RMG_XR_SM64_CULL_PROFILE");
    const char* camera=getenv("RMG_XR_NATIVE_CAMERA");
    const char* direct=getenv("RMG_XR_DIRECT_EYES");
    const int requested=flag&&flag[0]=='1'&&camera&&camera[0]=='1'&&direct&&direct[0]=='1';
    const int result=rmgxr_sm64_cull_apply(g_dev.rdram.dram,g_dev.rdram.dram_size,
        ROM_SETTINGS.MD5,requested,rmgxr_sm64_invalidate,&g_dev.r4300);
    if(result==1)DebugMessage(M64MSG_INFO,"RMG XR 0.21A SM64 USA/EU GAME-CULL profile APPLIED: RAM only; horizontal/behind-camera visibility expanded; invisible flag and bounded distance retained; CPU cache invalidated.");
    else if(result==3)DebugMessage(M64MSG_INFO,"RMG XR 0.21A SM64 USA/EU GAME-CULL profile RESTORED: original instructions and CPU cache restored.");
    else if(requested && result<0){
        static int previous=0;
        if(previous!=result){DebugMessage(M64MSG_WARNING,"RMG XR 0.21A SM64 USA/EU GAME-CULL profile refused: guard=%d; no writes.",result);previous=result;}
    }
}

#include "RmgXrConkerCullTest.h"
#include "RmgXrVisibilityPolicy.h"
static void rmgxr_conker_cull_tick(void)
{
    static rmgxr_conker_cull_state state={0,0,0};
    static int previous=999;
    const char* common=getenv("RMG_XR_GAME_VISIBILITY_FIXES");
    const char* flag=getenv("RMG_XR_CONKER_WORLD_CULL_TEST");
    const char* camera=getenv("RMG_XR_NATIVE_CAMERA");
    const char* direct=getenv("RMG_XR_DIRECT_EYES");
    const int known=strcmp(ROM_SETTINGS.MD5,"00E2920665F2329B95797A7EAABC2390")==0;
    const int requested=known&&rmgxr_visibility_requested(common,flag,camera,direct);
    int result;
    if(!requested&&!state.active)return;
    result=rmgxr_conker_cull_apply(&state,g_dev.rdram.dram,g_dev.rdram.dram_size,
        ROM_SETTINGS.MD5,requested,rmgxr_sm64_invalidate,&g_dev.r4300);
    if(result==1)DebugMessage(M64MSG_INFO,"RMG XR 0.52B VERIFIED CONKER WORLD-CULL APPLIED: guarded USA RAM routine; local angular scales zero; distance and sky paths retained; CPU cache invalidated.");
    else if(result==3)DebugMessage(M64MSG_INFO,"RMG XR 0.52B VERIFIED CONKER WORLD-CULL RESTORED.");
    else if(requested&&result<0&&result!=previous)DebugMessage(M64MSG_WARNING,"RMG XR 0.52B VERIFIED CONKER WORLD-CULL refused guard=%d; no writes.",result);
    if(previous==999||result==1||result==3||(result<0&&result!=previous)){
        const char* path=getenv("RMG_XR_CONKER_CULL_LOG");
        if(path&&path[0]){
            FILE* log=fopen(path,"a");
            if(log){fprintf(log,"RMG XR 0.52B CONKER-CULL status=%d offset=0x%llx requested=%d\n",result,(unsigned long long)state.offset,requested);fclose(log);}
        }
    }
    previous=result;
}

#include "RmgXrKazooie.h"
#include "RmgXrTooie.h"
#include "RmgXrKazooieLoad.h"
#include "RmgXrTooieTask.h"
#include "RmgXrTooieCycles.h"
#include "RmgXrBanjoBudget.h"
#include "RmgXrBanjoFps.h"
#include "RmgXrBTGeometry.h"
#include "RmgXrFrameStats.h"
#include "RmgXrDK64Visibility.h"
#include <stdatomic.h>

/* UI requests only change this mailbox. Its low two bits hold the policy
 * (3 inherits the launch profile), then the game and a session number.
 * The video plug-in sees only the value consumed by the emulation thread. */
static atomic_uint xr_visibility_request;
static atomic_int xr_visibility_launch=-1;
static atomic_int xr_visibility_applied = -1;
static int xr_visibility_mode = -1;
static unsigned xr_visibility_game(const char *md5)
{
    if (!md5) return 0;
    if (!strcmp(md5, RMGXR_KAZOOIE_US_MD5)) return 4;
    if (!strcmp(md5, RMGXR_TOOIE_US_MD5)) return 8;
    if (!strcmp(md5, RMGXR_DK64_US_MD5)) return 12;
    return 0;
}
static void xr_visibility_session(int start)
{
    unsigned epoch=(atomic_load(&xr_visibility_request)+16u)&0x7ffffff0u;
    unsigned game=0;
    if (start && !netplay_is_init() && rmgxr_visibility_requested(
        getenv("RMG_XR_GAME_VISIBILITY_FIXES"),"1",getenv("RMG_XR_NATIVE_CAMERA"),getenv("RMG_XR_DIRECT_EYES")))
        game=xr_visibility_game(ROM_SETTINGS.MD5);
    int launch=-1;
    if (game==12u) launch=dk64_mode(getenv("RMG_XR_DK64_WORLD_VISIBILITY"));
    else if (game) {
        const char *flag=getenv(game==4u ? "RMG_XR_KAZOOIE_CULL" : "RMG_XR_TOOIE_CULL");
        const char *policy=getenv("RMG_XR_BANJO_CULL_MODE");
        launch=!flag || strcmp(flag,"1") ? 0 :
            !policy || !strcmp(policy,"adaptive") ? 1 : !strcmp(policy,"enabled") ? 2 : 0;
    }
    atomic_store(&xr_visibility_launch,launch);
    xr_visibility_mode=-1;
    atomic_store(&xr_visibility_applied,-1);
    atomic_store(&xr_visibility_request,epoch|game|3u);
}
EXPORT int CALL RMGXR_SetLiveVisibility(const char *md5,int mode)
{
    unsigned game=xr_visibility_game(md5);
    unsigned previous=atomic_load(&xr_visibility_request);
    if (!game || (previous&12u)!=game || (unsigned)mode>2u) return 0;
    return atomic_compare_exchange_strong(&xr_visibility_request,&previous,
        (previous&~3u)|(unsigned)mode) ? (int)previous : 0;
}
EXPORT int CALL RMGXR_RestoreLiveVisibility(const char *md5,int token)
{
    unsigned game=xr_visibility_game(md5);
    unsigned current=atomic_load(&xr_visibility_request);
    if (!game || (current&12u)!=game || ((current^(unsigned)token)&~3u)) return 0;
    return atomic_compare_exchange_strong(&xr_visibility_request,&current,(unsigned)token);
}
EXPORT int CALL RMGXR_LiveVisibility(void)
{
    return atomic_load(&xr_visibility_applied);
}

static rmgxr_banjo_budget banjo_budget;
static rmgxr_tooie_load tooie_load;
static rmgxr_bk_load bk_load;
static rmgxr_banjo_margin banjo_margin;
static int banjo_last_gate=-1,banjo_last_status=-99;

static rmgxr_banjo_rate banjo_rate;
static atomic_uint banjo_request;
/* Independent from the rate so undoing one preview never rolls back
 * the other. Seed each session from its own game profile. */
static atomic_uint banjo_scene_request;
static atomic_int banjo_applied=-2;
/* The audio plug-in reads this only when a PCM block arrives. Never let
 * it inspect live RDRAM, settings, or a non-atomic scheduler field. */
static atomic_int tooie_audio_assist;
EXPORT int CALL RMGXR_TooieAudioAssist(void)
{
    return atomic_load(&tooie_audio_assist);
}
/* Published at VI boundaries. A session reset also clears the origin
 * baseline so a previous game's framebuffer never counts as a new frame. */
static uint32_t xr_last_origin;
static atomic_uint xr_vi_count, xr_flips;
static atomic_int xr_timing, xr_visibility_tier=-1;
EXPORT void CALL RMGXR_ReadFrameStatsV1(rmgxr_frame_stats *out)
{
    out->vi=atomic_load(&xr_vi_count);
    out->flips=atomic_load(&xr_flips);
    out->game_mode=atomic_load(&banjo_applied);
    out->visibility=rmgxr_visibility_selection(atomic_load(&xr_visibility_request),
                                               atomic_load(&xr_visibility_launch));
    out->tier=atomic_load(&xr_visibility_tier);
    out->timing=atomic_load(&xr_timing);
}
static unsigned banjo_original_cycles,banjo_original_shift;
static int banjo_mode;

/* The ROM revision and netplay gates are resolved at launch. The recompiler
 * reads this only when emitting a block, never from a UI thread. */
int rmgxr_tooie_fixed_60(void)
{
    return banjo_fixed_tooie(banjo_rate.game,banjo_mode);
}

static bt_geometry tooie_history;

static void reset_demo_rendering(void)
{
    banjo_rate.demo=banjo_rate.demo_ready=0;
    memset(&banjo_rate.text,0,sizeof(banjo_rate.text));
    tooie_history.room=tooie_history.pc=tooie_history.pending=0;
}

/* The HLE graphics callback consumes the list synchronously. Retire
 * temporary transforms before the guest, savestates or the second
 * submission can read them. No extra game update or input read. */
void rmgxr_process_graphics_task(const uint32_t *dmem)
{
    if (banjo_rate.game==BANJO_RATE_TOOIE) {
        uint32_t *ram=g_dev.rdram.dram;
        const size_t bytes=g_dev.rdram.dram_size;
        if (((banjo_mode==-1 && banjo_rate.bt_scenes) || banjo_rate.demo || tooie_history.pending) &&
            !bt_recording(ram,bytes) && (bt_paired_speech(ram,bytes) || tooie_history.pending)) {
            bt_draw draw;
            const uint32_t pc=dmem[0xff0/4]&0x7fffffffU;
            if (bt_draw_begin(&tooie_history,&draw,ram,bytes,pc,dmem[0xff4/4],banjo_rate.demo)) {
                banjo_rate.demo_ready=1;
                gfx.processDList();
                bt_draw_end(&tooie_history,&draw);
                return;
            }
        }
        banjo_rate.demo_ready=0;
        tooie_history.room=tooie_history.pc=tooie_history.pending=0;
    }
    gfx.processDList();
}
static rmgxr_banjo_pressure banjo_pressure;

static unsigned banjo_rate_game(const char *md5)
{
    if (md5 && !strcmp(md5,RMGXR_KAZOOIE_US_MD5)) return BANJO_RATE_KAZOOIE;
    if (md5 && !strcmp(md5,RMGXR_TOOIE_US_MD5)) return BANJO_RATE_TOOIE;
    return BANJO_RATE_OFF;
}

/* Keep the existing ABI. Each scene request is scoped to the active
 * Banjo game and session, just like the independent game rate request. */
EXPORT int CALL RMGXR_LiveBKScenes(void)
{
    const unsigned request=atomic_load(&banjo_scene_request);
    const unsigned game=(request>>2)&3U;
    return game==BANJO_RATE_KAZOOIE || game==BANJO_RATE_TOOIE ? (int)(request&1U) : -1;
}

EXPORT int CALL RMGXR_SetLiveBKScenes(const char *md5,int enabled)
{
    if ((unsigned)enabled>1u) return 0;
    unsigned previous=atomic_load(&banjo_scene_request);
    const unsigned next=banjo_rate_request(previous,banjo_rate_game(md5),enabled ? 60 : 0);
    return next && atomic_compare_exchange_strong(&banjo_scene_request,&previous,next) ? (int)previous : 0;
}

EXPORT int CALL RMGXR_RestoreLiveBKScenes(const char *md5,int token)
{
    unsigned current=atomic_load(&banjo_scene_request);
    return ((unsigned)token&3u)<=1u &&
        banjo_rate_can_restore(current,banjo_rate_game(md5),(unsigned)token) &&
        atomic_compare_exchange_strong(&banjo_scene_request,&current,(unsigned)token);
}

EXPORT int CALL RMGXR_SetLiveGameFPS(const char *md5,int rate)
{
    unsigned previous=atomic_load(&banjo_request);
    const unsigned next=banjo_rate_request(previous,banjo_rate_game(md5),rate);
    return next && atomic_compare_exchange_strong(&banjo_request,&previous,next) ? (int)previous : 0;
}

EXPORT int CALL RMGXR_RestoreLiveGameFPS(const char *md5,int token)
{
    unsigned current=atomic_load(&banjo_request);
    return banjo_rate_can_restore(current,banjo_rate_game(md5),(unsigned)token)
        && atomic_compare_exchange_strong(&banjo_request,&current,(unsigned)token);
}

EXPORT int CALL RMGXR_LiveGameFPS(void)
{
    return atomic_load(&banjo_applied);
}

static void banjo_rate_init(uint32_t *cycles,uint32_t *shift)
{
    const char *option=getenv("RMG_XR_BANJO_FPS");
    banjo_rate.game=netplay_is_init() ? BANJO_RATE_OFF : banjo_rate_game(ROM_SETTINGS.MD5);
    memset(&banjo_rate.dialogue,0,sizeof(banjo_rate.dialogue));
    banjo_rate.title=banjo_rate.owns_wait=0;
    reset_demo_rendering();
    const char *intro=getenv("RMG_XR_BANJO_TEST_INTRO");
    banjo_rate.test_intro=intro && !strcmp(intro,"1");
    banjo_original_cycles=*cycles;
    banjo_original_shift=*shift;
    banjo_mode=0;
    if (banjo_rate.game && option) {
        if (!strcmp(option,"60")) banjo_mode=60;
        else if (!strcmp(option,"-1")) banjo_mode=-1;
    }
    memset(&banjo_pressure,0,sizeof(banjo_pressure));
    banjo_rate_budget(banjo_rate.game,banjo_mode,cycles,shift);
}

static void banjo_rate_publish(int start)
{
    unsigned game=start ? banjo_rate.game : BANJO_RATE_OFF;
#if !defined(NEW_DYNAREC) && !defined(NO_ASM)
    /* The legacy recompiler embeds the shift without a safe redispatch. */
    if (g_dev.r4300.emumode==EMUMODE_DYNAREC) game=BANJO_RATE_OFF;
#endif
    atomic_store(&tooie_audio_assist,0);
    xr_last_origin=0;
    atomic_store(&xr_vi_count,0);
    atomic_store(&xr_flips,0);
    atomic_store(&xr_timing,0);
    atomic_store(&xr_visibility_tier,-1);
    atomic_store(&banjo_request,banjo_rate_session(atomic_load(&banjo_request),game,banjo_mode));
    const char *scenes=game==BANJO_RATE_KAZOOIE ? getenv("RMG_XR_BK_SCENES") :
                       game==BANJO_RATE_TOOIE ? getenv("RMG_XR_BT_SCENES") : NULL;
    atomic_store(&banjo_scene_request,banjo_scene_session(atomic_load(&banjo_scene_request),game,scenes));
    atomic_store(&banjo_applied,game ? banjo_mode : -2);
}

static void banjo_rate_vi(void)
{
    const unsigned code=atomic_load(&banjo_request)&3U;
    const int scenes=(atomic_load(&banjo_scene_request)&3U)==1U;
    banjo_rate.bk_scenes=banjo_rate.game==BANJO_RATE_KAZOOIE && scenes;
    banjo_rate.bt_scenes=banjo_rate.game==BANJO_RATE_TOOIE && scenes;
    const int next=code==2 ? -1 : code==1 ? 60 : 0;
    if (next!=banjo_mode) {
        memset(&banjo_pressure,0,sizeof(banjo_pressure));
        struct cp0 *cp0=&g_dev.r4300.cp0;
        unsigned cycles=banjo_original_cycles,shift=banjo_original_shift;
        banjo_rate_budget(banjo_rate.game,next,&cycles,&shift);
        if (cycles!=cp0->count_per_op || shift!=cp0->count_per_op_denom_pot ||
            banjo_fixed_tooie(banjo_rate.game,next)!=rmgxr_tooie_fixed_60()) {
            cp0->count_per_op=cycles;
            cp0->count_per_op_denom_pot=shift;
#ifdef NEW_DYNAREC
            if (g_dev.r4300.emumode==EMUMODE_DYNAREC) new_dynarec_retire_timing_blocks();
#endif
        }
    }
    if (next==-1 && (!l_MainSpeedLimit || l_SpeedFactor!=100 || g_rom_pause ||
        l_FrameAdvance || reset_limiter_schedule || !banjo_wait_present(banjo_rate.game,g_dev.rdram.dram,g_dev.rdram.dram_size) ||
        !banjo_native_wait(&banjo_rate,g_dev.rdram.dram,g_dev.rdram.dram_size)))
        memset(&banjo_pressure,0,sizeof(banjo_pressure));
    else if (next==-1 && banjo_rate.game==BANJO_RATE_KAZOOIE) {
        const uint32_t *ram=g_dev.rdram.dram;
        const int paced=banjo_rate.bk_scenes && ((ram[0x382f50/4]>>16)!=0xffff || ram[0x3835d4/4]==0x1e);
        banjo_scene_budget(&banjo_pressure,paced ? banjo_native_wait(&banjo_rate,ram,g_dev.rdram.dram_size) : 0);
    } else if (next==-1 && banjo_rate.game==BANJO_RATE_TOOIE) {
        const uint32_t *ram=g_dev.rdram.dram;
        const size_t bytes=g_dev.rdram.dram_size;
        banjo_scene_budget(&banjo_pressure,bt_paired_speech(ram,bytes) ? 2 : bt_scene_wait(ram,bytes));
    }
    banjo_rate_tick(&banjo_rate,g_dev.rdram.dram,g_dev.rdram.dram_size,next,banjo_pressure.limited,
                    rmgxr_sm64_invalidate,&g_dev.r4300);
    atomic_store(&xr_timing,(banjo_rate.dialogue.period || banjo_rate.text.module) ? 3 :
        (banjo_rate.owns_wait || banjo_rate.demo) ? 1 : banjo_pressure.limited ? 2 : 0);
    atomic_store(&tooie_audio_assist,banjo_rate.game==BANJO_RATE_TOOIE &&
        next==60 && banjo_rate.owns_wait==2 && l_MainSpeedLimit && l_SpeedFactor==100 &&
        !g_rom_pause && !l_FrameAdvance && !reset_limiter_schedule);
    if (next!=banjo_mode) {
        banjo_mode=next;
        atomic_store(&banjo_applied,next);
    }
}

void rmgxr_banjo_state_loaded(void)
{
    xr_last_origin=0;
    banjo_budget.spiralDense=0;
    banjo_budget.burst=0;
    atomic_store(&tooie_audio_assist,0);
    banjo_rate.title=banjo_rate.owns_wait=0;
    reset_demo_rendering();
    memset(&banjo_rate.dialogue,0,sizeof(banjo_rate.dialogue));
    memset(&banjo_pressure,0,sizeof(banjo_pressure));
}

void rmgxr_banjo_state_copy(char *copy,size_t bytes)
{
    /* Both state formats write little-endian words. Do not leak the
     * temporary wait into an original-speed session or other emulator. */
    if (banjo_rate.game==BANJO_RATE_TOOIE)
        bt_demo_restore(banjo_rate.demo,copy,bytes,NULL,NULL);
    bt_text_restore(&banjo_rate.text,copy,bytes,NULL,NULL);
    bk_title_restore(banjo_rate.title,copy,bytes);
    bk_dialogue_restore(&banjo_rate.dialogue,copy,bytes,NULL,NULL);
    if (!banjo_rate.owns_wait || !banjo_wait_present(banjo_rate.game,g_dev.rdram.dram,bytes)) return;
    const unsigned offset=banjo_wait_offset(banjo_rate.game);
    if (copy[offset]==1 && !copy[offset+1] && !copy[offset+2] && !copy[offset+3])
        copy[offset]=(char)banjo_rate.owns_wait;
}

/* Evaluate only at a CPU safe point. Re-check after state loads, including
 * disabled sessions that may have loaded a state with wider culling planes. */
static int rmgxr_banjo_visibility_tick(int video_mode)
{
    const char *md5=ROM_SETTINGS.MD5;
    const int bk=strcmp(md5,RMGXR_KAZOOIE_US_MD5)==0;
    const char *flag;
    int requested,result,gate,fixed;
    const char *policy;
    uint32_t used=0;
    if (!bk && strcmp(md5,RMGXR_TOOIE_US_MD5)!=0) return video_mode;
    const unsigned opening=bk ? rmgxr_bk_opening_map(g_dev.rdram.dram,g_dev.rdram.dram_size) : 0;
    flag=getenv(bk ? "RMG_XR_KAZOOIE_CULL" : "RMG_XR_TOOIE_CULL");
    requested=flag && strcmp(flag,"1")==0 && rmgxr_visibility_requested(
        getenv("RMG_XR_GAME_VISIBILITY_FIXES"),flag,getenv("RMG_XR_NATIVE_CAMERA"),
        getenv("RMG_XR_DIRECT_EYES"));
    policy=getenv("RMG_XR_BANJO_CULL_MODE");
    fixed=policy && !strcmp(policy,"enabled");
    if(policy && !fixed && strcmp(policy,"adaptive"))requested=0;
    if (xr_visibility_mode>=0) {
        requested=xr_visibility_mode!=0;
        fixed=xr_visibility_mode==2;
    }
    gate=requested;
    /* Restore existing actor patches through the normal off path. Keep
     * the user's live request intact across both opening maps. */
    if (opening) requested=0;
    if (requested) {
        if (bk) used=bk_display_list_load(g_dev.rdram.dram,g_dev.rdram.dram_size);
        else rmgxr_tooie_task(g_dev.rdram.dram,g_dev.rdram.dram_size,&used);
        const int spiral = !bk && fixed && rmgxr_tooie_fixed_60() &&
            g_dev.rdram.dram_size>=0x132dc4U && g_dev.rdram.dram[0x132dc0U/4U]==0x200afU;
        requested=rmgxr_banjo_allow_scene(&banjo_budget,used,bk?BK_DL_COMMANDS:3800U,spiral);
        if (bk && g_dev.rdram.dram_size>=0x3835d8U) {
            const unsigned scene=g_dev.rdram.dram[0x3835d4U/4U];
            const unsigned cells=g_dev.rdram.dram[0x381fc8U/4U];
            requested=(fixed?rmgxr_bk_fixed:rmgxr_bk_range)(&bk_load,scene,cells,used,requested);
            requested=rmgxr_bk_margin(&banjo_margin,scene,cells,used,requested,fixed);
            requested=rmgxr_bk_demo_range(scene,cells,g_dev.rdram.dram[0x37e8e4U/4U],requested);
        }
        if (!bk) {
            if (fixed) requested=requested?(banjo_budget.spiralDense?6:4):0;
            else {
                const unsigned room=g_dev.rdram.dram_size>=0x132dc4U ?
                    g_dev.rdram.dram[0x132dc0U/4U] : 0U;
                const unsigned scene=(room>>16)==2U ? room&0xffffU : 0U;
                requested=rmgxr_bt_margin(&banjo_margin,scene,used,
                    rmgxr_tooie_adaptive(&tooie_load,scene,used,requested));
            }
        }
    } else {
        memset(&banjo_budget,0,sizeof(banjo_budget));
        memset(&tooie_load,0,sizeof(tooie_load));
        memset(&bk_load,0,sizeof(bk_load));
        memset(&banjo_margin,0,sizeof(banjo_margin));
    }
    result=(bk ? rmgxr_kazooie_tick : rmgxr_tooie_tick)(g_dev.rdram.dram,
        g_dev.rdram.dram_size,md5,requested,rmgxr_sm64_invalidate,&g_dev.r4300);
    const int active=result==RMGXR_CULL_APPLIED || result==RMGXR_CULL_ACTIVE;
    atomic_store(&xr_visibility_tier,!gate ? -1 : !requested ? 0 : active ? requested : -2);
    /* Optional test trace. Avoid per-frame I/O, including while the
     * renderer stays in the same tier. No ROM paths or player data. */
    {
        int state=opening ? -(int)opening : gate ? requested : -1;
        int status=result==RMGXR_CULL_APPLIED?RMGXR_CULL_ACTIVE:result;
        if (state!=banjo_last_gate || status!=banjo_last_status) {
            const char *path=getenv("RMG_XR_BANJO_VISIBILITY_LOG");
            banjo_last_gate=state;
            banjo_last_status=status;
            if (path && path[0]) {
                FILE *log=fopen(path,"a");
                if (log) {
                    fprintf(log,"%s mode=%s status=%s (%d) commands=%u\n",
                        bk?"Kazooie":"Tooie",opening==BK_RARE_LOGO?"rare-logo":
                        opening==BK_OPENING_SONG?"opening-song":state<0?"disabled":state==0?"budget":
                        state==6?"fixed-dense":state==2?"compact":state==3?(bk?"extended":"dense"):state==5?"margin":state==4?(bk?"compact-plus":"fixed"):"wide",
                        status==RMGXR_CULL_ACTIVE?"active":
                        status<0?"refused":status==RMGXR_CULL_RESTORED?"restored":"idle",
                        result,(unsigned)used);
                    fclose(log);
                }
            }
        }
    }
    if (result==RMGXR_CULL_APPLIED || result==RMGXR_CULL_RESTORED)
        DebugMessage(M64MSG_INFO,"Banjo VR %s visibility %s",bk?"Kazooie":"Tooie",
            result==RMGXR_CULL_APPLIED?"extended":"restored");
    /* The graphics plug-in also expands terrain independently of actors. */
    return opening ? 0 : video_mode;
}

static void rmgxr_dk64_visibility_tick(void)
{
    static int previous=999,previousGate=-1,previousSurface=999,previousSurfaceGate=-1;
    static int mapActive=0;
    const char*flag=getenv("RMG_XR_DK64_WORLD_VISIBILITY");
    const int known=strcmp(ROM_SETTINGS.MD5,RMGXR_DK64_US_MD5)==0;
    const int policy=xr_visibility_mode>=0 ? xr_visibility_mode : dk64_mode(flag);
    const int selected=known && policy!=DK64_OFF && rmgxr_visibility_requested(
        getenv("RMG_XR_GAME_VISIBILITY_FIXES"),"1",getenv("RMG_XR_NATIVE_CAMERA"),getenv("RMG_XR_DIRECT_EYES"));
    const int surfaceSelected=selected;
    uint32_t *const islesRam=g_dev.rdram.dram;
    const size_t islesSize=g_dev.rdram.dram_size;
    const int isles=selected ? dk64_isles_route(islesRam,islesSize,policy) : DK64_ISLES_OFF;
    int gate, map, rollback, surfaceGate, surface;
    if(!known){previous=previousSurface=999;previousGate=previousSurfaceGate=-1;mapActive=0;return;}
    /* Never enable the actor patch. Restore exactly its original bytes if a
     * previous candidate's savestate contains the old patched code. */
    rollback=rmgxr_cull_apply(&rmgxr_dk64_actor_rollback,g_dev.rdram.dram,g_dev.rdram.dram_size,
        ROM_SETTINGS.MD5,0,rmgxr_sm64_invalidate,&g_dev.r4300);
    if(rollback==RMGXR_CULL_RESTORED)
        DebugMessage(M64MSG_INFO,"RMG XR DK64 restored stale actor cull code (never enabled)");
    gate=selected&&rmgxr_dk64_adventure_ready(g_dev.rdram.dram,g_dev.rdram.dram_size);
    if(selected&&gate!=previousGate){
        const char*path=getenv("RMG_XR_DK64_VISIBILITY_LOG");
        if(path&&path[0]){FILE*log=fopen(path,"a");if(log){fprintf(log,"DK64 map-only gameplay gate=%d (0=original pre-game/cutscene,1=Adventure)\n",gate);fclose(log);}}
    }
    previousGate=gate;
    /* When unselected/gated off, still restore any stale map-only words in
     * an old save-state; the full exact function witness prevents writes
     * to unrelated code or foreign edits. */
    map=rmgxr_cull_apply(&rmgxr_dk64_loaded_map,g_dev.rdram.dram,g_dev.rdram.dram_size,
        ROM_SETTINGS.MD5,gate || isles==DK64_ISLES_SECTIONS,rmgxr_sm64_invalidate,&g_dev.r4300);
    mapActive=(map==RMGXR_CULL_APPLIED||map==RMGXR_CULL_ACTIVE);
    if(map==RMGXR_CULL_APPLIED||map==RMGXR_CULL_RESTORED||(selected&&map!=previous)){
        DebugMessage(M64MSG_INFO,"RMG XR DK64 map-only loaded chunk visibility=%d Adventure gate=%d",map,gate);
        const char*path=getenv("RMG_XR_DK64_VISIBILITY_LOG");
        if(path&&path[0]){FILE*log=fopen(path,"a");if(log){fprintf(log,"DK64 map-only status=%d gate=%d active=%d actor-rollback=%d\n",map,gate,mapActive,rollback);fclose(log);}}
    }
    previous=map;
    /* Restore even after a state load or a map change. A single-word patch
     * lets other maps skip scanning the function when no restore is due. */
    if (known && islesRam && islesSize>=0x800000u) {
        const rmgxr_cull_patch *site=dk64_isles_portal_words;
        const int want=isles==DK64_ISLES_PORTAL && gate && mapActive && dk64_constructor_matches(islesRam);
        if (want || islesRam[(site->address-0x80000000u)/4]==site->replacement) {
            int status=rmgxr_cull_apply(&dk64_isles_portal,islesRam,islesSize,
                ROM_SETTINGS.MD5,want,rmgxr_sm64_invalidate,&g_dev.r4300);
            if (status==RMGXR_CULL_APPLIED || status==RMGXR_CULL_RESTORED)
                DebugMessage(M64MSG_INFO,"RMG XR DK64 Isles exterior status=%d",status);
        }
    }
    /* Restore also after state loads, disabling or entering a scripted scene. */
    if (known && islesRam && islesSize>=0x800000u) {
        int status=dk64_portal_update(islesRam,islesSize,ROM_SETTINGS.MD5,gate && mapActive,
            policy,rmgxr_sm64_invalidate,&g_dev.r4300);
        if (status==RMGXR_CULL_APPLIED || status==RMGXR_CULL_RESTORED)
            DebugMessage(M64MSG_INFO,"RMG XR DK64 local portals status=%d map=%u mask=%04x",
                status,islesRam[0x76a0a8/4],islesRam[0x657704/4]&65535u);
    }

    surfaceGate=surfaceSelected&&(
        rmgxr_dk64_adventure_ready(g_dev.rdram.dram,g_dev.rdram.dram_size)||
        rmgxr_dk64_title_water_ready(g_dev.rdram.dram,g_dev.rdram.dram_size));
    // The same existing game fix controls a separate transaction. The proven map
    // visibility remains enabled/disabled exactly as before.
    surface=rmgxr_cull_apply(&rmgxr_dk64_animated_surfaces,g_dev.rdram.dram,g_dev.rdram.dram_size,
        ROM_SETTINGS.MD5,surfaceGate,rmgxr_sm64_invalidate,&g_dev.r4300);
    if(surface==RMGXR_CULL_APPLIED||surface==RMGXR_CULL_RESTORED||
      (surfaceSelected&&(surface!=previousSurface||surfaceGate!=previousSurfaceGate))){
        DebugMessage(M64MSG_INFO,"RMG XR DK64 animated surfaces status=%d gate=%d",surface,surfaceGate);
        const char*path=getenv("RMG_XR_DK64_VISIBILITY_LOG");
        if(path&&path[0]){FILE*log=fopen(path,"a");if(log){fprintf(log,"DK64 animated-surface status=%d gate=%d\n",surface,surfaceGate);fclose(log);}}
    }
    previousSurface=surface;previousSurfaceGate=surfaceGate;
    atomic_store(&xr_visibility_tier,rmgxr_dk64_visibility_tier(selected,
        gate || isles==DK64_ISLES_SECTIONS || surfaceGate,
        mapActive || surface==RMGXR_CULL_APPLIED || surface==RMGXR_CULL_ACTIVE));
    /* Render call sites only: actor models, props, billboards, the resident
     * render tree and distance fade. The old broad actor function stays rollback-only. */
    {
        static int prior[sizeof(rmgxr_dk64_render_profiles)/sizeof(rmgxr_dk64_render_profiles[0])];
        static int priorGate=-1;
        size_t i;
        for(i=0;i<sizeof(prior)/sizeof(prior[0]);++i){
            int status=rmgxr_cull_apply(rmgxr_dk64_render_profiles[i],g_dev.rdram.dram,g_dev.rdram.dram_size,
                ROM_SETTINGS.MD5,gate,rmgxr_sm64_invalidate,&g_dev.r4300);
            if(status==RMGXR_CULL_APPLIED||status==RMGXR_CULL_RESTORED||(selected&&(status!=prior[i]||gate!=priorGate))){
                DebugMessage(M64MSG_INFO,"RMG XR DK64 %s status=%d Adventure gate=%d",rmgxr_dk64_render_profiles[i]->id,status,gate);
                const char*path=getenv("RMG_XR_DK64_VISIBILITY_LOG");
                if(path&&path[0]){FILE*log=fopen(path,"a");if(log){fprintf(log,"DK64 %s status=%d gate=%d\n",rmgxr_dk64_render_profiles[i]->id,status,gate);fclose(log);}}
            }
            prior[i]=status;
        }
        priorGate=gate;
    }
    {
        static unsigned lastmap=~0u;
        static int lastgate=-1, lastactor=-1,lastswarm=-1,lastbarrels=-1,lastvines=-1;
        uint32_t *mem=g_dev.rdram.dram;
        size_t size=g_dev.rdram.dram_size;
        if (mem && size>=0x800000u) {
            unsigned scene=mem[0x76a0a8/4];
            int valid=dk64_constructor_matches(mem);
            int active=gate && mapActive && valid && scene>0 && scene<216 &&
                scene!=40 && scene!=76 && scene!=80 && scene!=81 &&
                (mem[0x750ab4/4]>>24)==1 && !(mem[0x7fbb60/4]&0x100002u);
            int actors=rmgxr_cull_apply(&rmgxr_dk64_actor_range,mem,size,
                ROM_SETTINGS.MD5,active,rmgxr_sm64_invalidate,&g_dev.r4300);
            int reserve=selected && valid && (mem[0x755318/4]>>24)==6 &&
                mem[0x7444e4/4]==176 && (mem[0x750ab4/4]>>24)==1;
            int gfx=rmgxr_cull_apply(&dk64_dl,mem,size,ROM_SETTINGS.MD5,reserve,
                rmgxr_sm64_invalidate,&g_dev.r4300);
            int ready=active && dk64_has_space(mem);
            int swarm=RMGXR_CULL_IDLE;
            if (known && (dk64_bat_map(scene) || mem[0x24804/4]==0x00a08825u ||
                          mem[0x2602c/4]==0x10000094u || mem[0x26024/4]==0x3c010004u)) {
                struct r4300_core *cpu=&g_dev.r4300;
                const uint32_t *regs=r4300_cp0_regs(&cpu->cp0);
                swarm=dk64_update_swarm(mem,size,ROM_SETTINGS.MD5,active ? policy : DK64_OFF,
                    *r4300_pc(cpu),(uint32_t)r4300_regs(cpu)[31],
                    (regs[CP0_STATUS_REG]&CP0_STATUS_EXL) ? regs[CP0_EPC_REG] : 0u,
                    rmgxr_sm64_invalidate,cpu);
            }
            /* Reverse the old draw-only workaround if loaded from a state.
             * Do not draw an AI actor which the game has put to sleep. */
            if (known && mem[0x727ebc/4]==dk64_sleep_words[0].replacement) {
                struct r4300_core *cpu=&g_dev.r4300;
                const uint32_t *regs=r4300_cp0_regs(&cpu->cp0);
                int status=dk64_sleep_tick(mem,size,ROM_SETTINGS.MD5,0,*r4300_pc(cpu),
                    (uint32_t)r4300_regs(cpu)[31],(regs[CP0_STATUS_REG]&CP0_STATUS_EXL) ?
                    regs[CP0_EPC_REG] : 0u,rmgxr_sm64_invalidate,cpu);
                if (status==RMGXR_CULL_APPLIED || status==RMGXR_CULL_RESTORED)
                    DebugMessage(M64MSG_INFO,"RMG XR DK64 Isles suspended draw status=%d",status);
            }
            if (known) {
                int moving=active && (actors==RMGXR_CULL_ACTIVE || actors==RMGXR_CULL_APPLIED) &&
                    mem[0x727ebc/4]==dk64_sleep_words[0].original;
                /* Unwind the old Isles pair before entering a different map.
                 * The field path uses distinct witnesses, including on load. */
                if (scene!=34 && mem[0x75eb8c/4]==0xaa46140cu)
                    dk64_isles_motion(mem,size,0);
                dk64_field_motion(mem,size,moving ? policy : DK64_OFF);
                if (valid)
                    dk64_tag_barrels(mem,moving ? policy : DK64_OFF);
                if (mem[0x727a08/4]==dk64_enc_words[0].replacement ||
                    (moving && dk64_enc_layout(scene,0))) {
                    struct r4300_core *cpu=&g_dev.r4300;
                    const uint32_t *regs=r4300_cp0_regs(&cpu->cp0);
                    dk64_enc_tick(mem,size,moving ? policy : DK64_OFF,ROM_SETTINGS.MD5,
                        *r4300_pc(cpu),(uint32_t)r4300_regs(cpu)[31],
                        (regs[CP0_STATUS_REG]&CP0_STATUS_EXL) ? regs[CP0_EPC_REG] : 0u,
                        rmgxr_sm64_invalidate,cpu);
                }
                if (scene==34) {
                    int change=dk64_isles_motion(mem,size,moving && isles==DK64_ISLES_PORTAL);
                    if (change)
                        DebugMessage(M64MSG_INFO,"RMG XR DK64 Isles patrol range %s",change>0?"extended":"restored");
                }
            }
            if (valid && (selected || actors==RMGXR_CULL_RESTORED || lastgate==1 || swarm==RMGXR_CULL_RESTORED)) {
                const int mode=active ? policy : DK64_OFF;
                dk64_counts ranges=dk64_range_tick(mem,size,mode);
                const int islesMode=isles==DK64_ISLES_PORTAL ? mode : DK64_OFF;
                unsigned hub=dk64_isles_hub(mem,islesMode);
                int vines=(int)dk64_vines(mem,mode);
                int barrels=(int)dk64_training(mem,ready);
                if (selected && (lastvines!=vines || lastbarrels!=barrels || lastswarm!=swarm ||
                    scene!=lastmap || lastgate!=active || lastactor!=actors || ranges.cues)) {
                    const char *path=getenv("RMG_XR_DK64_VISIBILITY_LOG");
                    if (path && *path) {
                        FILE *log=fopen(path,"a");
                        if (log) {
                            fprintf(log,"DK64 range map=%u active=%d meshes=%u cards=%u cueChanges=%u actorStatus=%d critters=%d barrels=%d gfx=%d commands=%u mode=%d vines=%d hub=%u\n",
                                scene,active,ranges.meshes,ranges.cards,ranges.cues,actors,swarm,barrels,gfx,mem[0x76a058/4],mode,vines,hub);
                            fclose(log);
                        }
                    }
                }
                lastgate=active;lastmap=scene;lastactor=actors;lastswarm=swarm;lastbarrels=barrels;lastvines=vines;
            }
        }
    }
}
#include "RmgXrConkerSkySectors.h"
void rmgxr_conker_sky_mapped(uint32_t start,uint32_t end,uint32_t physical)
{
    const char* flag=getenv("RMG_XR_CONKER_SKY_SECTORS");
    const char* horizontal=getenv("RMG_XR_CONKER_SKY_HORIZONTAL");
    int capacity,result;static unsigned notes=0;
    static uint32_t lastBanks[10];static unsigned bankNotes=0;uint32_t banks[10];unsigned bank;
    if(!flag||flag[0]!='1'||strcmp(ROM_SETTINGS.MD5,"00E2920665F2329B95797A7EAABC2390"))return;
    if(!rmgxr_visibility_requested(getenv("RMG_XR_GAME_VISIBILITY_FIXES"),flag,
        getenv("RMG_XR_NATIVE_CAMERA"),getenv("RMG_XR_DIRECT_EYES")))return;
    result=rmgxr_conker_sky_page(g_dev.rdram.dram,g_dev.rdram.dram_size,ROM_SETTINGS.MD5,
        start,end,physical,&rmgxr_conker_sky_allocator,1,rmgxr_sm64_invalidate,&g_dev.r4300);
    if(result==1)DebugMessage(M64MSG_INFO,"RMG XR 0.80C CONKER-SKY allocator expanded=4 before page publication; exact code fingerprint verified.");
    capacity=rmgxr_conker_sky_capacity(g_dev.rdram.dram,g_dev.rdram.dram_size);
    /* Bounded numeric metadata only, not a memory/texture dump. Observe actual
     * allocation state changes before changing any failed capacity guard. */
    if(g_dev.rdram.dram_size>=0xdbea8U){
        banks[0]=g_dev.rdram.dram[0x82fa0U/4];banks[1]=(uint32_t)capacity;
        for(bank=0;bank<8;++bank)banks[bank+2]=g_dev.rdram.dram[0xdbe88U/4+bank];
        if(bankNotes<32&&(!bankNotes||memcmp(banks,lastBanks,sizeof(banks)))){
            memcpy(lastBanks,banks,sizeof(banks));++bankNotes;
            DebugMessage(M64MSG_INFO,"RMG XR 0.80C SKY-BANKS sample=%u last-camera=%u capacity=%u pairs=%08x/%08x,%08x/%08x,%08x/%08x,%08x/%08x",bankNotes,banks[0],banks[1],banks[2],banks[3],banks[4],banks[5],banks[6],banks[7],banks[8],banks[9]);
        }
    }
    result=rmgxr_conker_sky_page(g_dev.rdram.dram,g_dev.rdram.dram_size,ROM_SETTINGS.MD5,
        start,end,physical,&rmgxr_conker_sky_sector,capacity,rmgxr_sm64_invalidate,&g_dev.r4300);
    if(result==1||((result==2||result<0)&&notes++<12))
        DebugMessage(M64MSG_INFO,"RMG XR 0.80C CONKER-SKY sectors result=%d capacity=%d; threshold=%u.",result,capacity,capacity?180U:95U);
    if(horizontal&&horizontal[0]=='1'){
        static unsigned sphereNotes=0;
        result=rmgxr_conker_sky_page(g_dev.rdram.dram,g_dev.rdram.dram_size,ROM_SETTINGS.MD5,
            start,end,physical,&rmgxr_conker_sky_horizontal,capacity,rmgxr_sm64_invalidate,&g_dev.r4300);
        if(result==1||((result==2||result<0)&&sphereNotes++<8))
            DebugMessage(M64MSG_INFO,"RMG XR 0.80C CONKER-HORIZONTAL result=%d capacity=%d; one local scale; original vertical/near/far retained.",result,capacity);
    }
}
static void rmgxr_conker_sky_tick(void)
{
    const char* flag=getenv("RMG_XR_CONKER_SKY_SECTORS");unsigned i;
    const uint32_t pages[3]={0x15000000U,0x15111000U,0x150a6000U};
    if(!flag||flag[0]!='1'||strcmp(ROM_SETTINGS.MD5,"00E2920665F2329B95797A7EAABC2390"))return;
    /* Recheck already-mapped code after allocation/state load. A page can be
     * resident before the expanded bank pointers become available. */
    for(i=0;i<3;++i){
        uint32_t mapping=g_dev.r4300.cp0.tlb.LUT_r[pages[i]>>12];
        if(mapping)rmgxr_conker_sky_mapped(pages[i],pages[i]+4095U,mapping&0x1ffff000U);
    }
}

void new_vi(void)
{
    if (rmgxr_vi_flip(&xr_last_origin,g_dev.vi.regs[VI_ORIGIN_REG],g_dev.vi.regs[VI_STATUS_REG]))
        atomic_fetch_add(&xr_flips,1);
    atomic_fetch_add(&xr_vi_count,1);
    if(rmgxr_core_timing_active)rmgxr_ct_enter(&rmgxr_core_times,SDL_GetPerformanceCounter());
    rmgxr_conker_sky_tick(); /* same CPU-thread/cache-safe point as visibility adapters */
    rmgxr_sm64_cull_tick(); // CPU thread, same scheduling point as cheat cache-safe writes.
    rmgxr_conker_cull_tick();
    const unsigned live=atomic_load(&xr_visibility_request)&3u;
    const int next=live==3u ? -1 : (int)live;
    if (next!=xr_visibility_mode) {
        memset(&banjo_budget,0,sizeof(banjo_budget));
        memset(&bk_load,0,sizeof(bk_load));
        memset(&tooie_load,0,sizeof(tooie_load));
        memset(&banjo_margin,0,sizeof(banjo_margin));
        memset(&dk64_extra_budget,0,sizeof(dk64_extra_budget));
        xr_visibility_mode=next;
    }
    const int video_mode=rmgxr_banjo_visibility_tick(next);
    if (banjo_rate.game) banjo_rate_vi();
    rmgxr_dk64_visibility_tick();
    if (atomic_load(&xr_visibility_applied)!=video_mode) atomic_store(&xr_visibility_applied,video_mode);
    rmgxr_core_timing_mark(RMGXR_CT_HOOKS);
    new_frame();
    rmgxr_core_timing_mark(RMGXR_CT_FRAME);
#if defined(PROFILE)
    timed_sections_refresh();
#endif

    gs_apply_cheats(&g_cheat_ctx);
    rmgxr_core_timing_mark(RMGXR_CT_CHEATS);

    /* Charge foreground work only, from the last limiter exit to this
     * entry. Keep the CPU budget unchanged when reducing the draw rate. */
    if (banjo_mode==-1 && banjo_pressure.start) {
        const uint64_t now=SDL_GetPerformanceCounter();
        if (now>banjo_pressure.start)
            banjo_rate_sample(&banjo_pressure,(double)(now-banjo_pressure.start) *
                              g_dev.vi.expected_refresh_rate / SDL_GetPerformanceFrequency());
    }
    apply_speed_limiter();
    if (banjo_mode==-1) banjo_pressure.start=SDL_GetPerformanceCounter();
    rmgxr_core_timing_mark(RMGXR_CT_LIMITER);
    main_check_inputs();
    rmgxr_core_timing_mark(RMGXR_CT_INPUT);

    pause_loop();
    rmgxr_core_timing_mark(RMGXR_CT_PAUSE);

    netplay_check_sync(&g_dev.r4300.cp0);
    rmgxr_core_timing_mark(RMGXR_CT_NETPLAY);
    if(rmgxr_core_timing_active){
        rmgxr_core_times.tlb_maps+=rmgxr_core_timing_tlb_maps;rmgxr_core_timing_tlb_maps=0;
        rmgxr_ct_leave(&rmgxr_core_times,SDL_GetPerformanceCounter());
        rmgxr_core_times.end=SDL_GetPerformanceCounter(); /* exclude log flushing */
    }
}

static void main_switch_pak(int control_id)
{
    struct game_controller* cont = &g_dev.controllers[control_id];

    change_pak(cont, l_paks[control_id][l_paks_idx[control_id]], l_ipaks[l_paks_idx[control_id]]);

    if (cont->ipak != NULL) {
        DebugMessage(M64MSG_INFO, "Controller %u pak changed to %s", control_id, cont->ipak->name);
    }
    else {
        DebugMessage(M64MSG_INFO, "Removing pak from controller %u", control_id);
    }
}

void main_switch_next_pak(int control_id)
{
    if (l_ipaks[l_paks_idx[control_id]] == NULL ||
        ++l_paks_idx[control_id] >= PAK_MAX_SIZE) {
        l_paks_idx[control_id] = 0;
    }

    main_switch_pak(control_id);
}

void main_switch_plugin_pak(int control_id)
{
    //Don't switch to the selected pak if it's not available for the game
    if (l_ipaks[l_pak_type_idx[Controls[control_id].Plugin]] == NULL) {
        Controls[control_id].Plugin = PLUGIN_NONE;
    }

    l_paks_idx[control_id] = l_pak_type_idx[Controls[control_id].Plugin];

    main_switch_pak(control_id);
}

static void open_mpk_file(struct file_storage* fstorage)
{
    unsigned int i;
    int ret = open_file_storage(fstorage, GAME_CONTROLLERS_COUNT*MEMPAK_SIZE, get_mempaks_path());

    if (ret == (int)file_open_error) {
        /* if file doesn't exists provide default content */
        for(i = 0; i < GAME_CONTROLLERS_COUNT; ++i) {

            /* Generate a random serial ID */
            uint32_t serial[6];
            size_t k;
            for (k = 0; k < 6; ++k) {
                serial[k] = xoshiro256pp_next(&l_mpk_idgen);
            }

            format_mempak(fstorage->data + i * MEMPAK_SIZE,
                serial,
                DEFAULT_MEMPAK_DEVICEID,
                DEFAULT_MEMPAK_BANKS,
                DEFAULT_MEMPAK_VERSION);
        }
    }
}

static void open_fla_file(struct file_storage* fstorage)
{
    int ret = open_file_storage(fstorage, FLASHRAM_SIZE, get_flashram_path());

    if (ret == (int)file_open_error) {
        /* if file doesn't exists provide default content */
        format_flashram(fstorage->data);
    }
}

static void open_sra_file(struct file_storage* fstorage)
{
    int ret = open_file_storage(fstorage, SRAM_SIZE, get_sram_path());

    if (ret == (int)file_open_error) {
        /* if file doesn't exists provide default content */
        format_sram(fstorage->data);
    }
}

static void open_eep_file(struct file_storage* fstorage)
{
    /* Note: EEP files are all EEPROM_MAX_SIZE bytes long,
     * whatever the real EEPROM size is.
     */
    enum { EEPROM_MAX_SIZE = 0x800 };

    int ret = open_file_storage(fstorage, EEPROM_MAX_SIZE, get_eeprom_path());

    if (ret == (int)file_open_error) {
        /* if file doesn't exists provide default content */
        format_eeprom(fstorage->data, EEPROM_MAX_SIZE);
    }

    /* Truncate to 4k bit if necessary */
    if (ROM_SETTINGS.savetype != SAVETYPE_EEPROM_16K) {
        fstorage->size = 0x200;
    }
}

static void load_dd_rom(uint8_t* rom, size_t* rom_size, uint8_t* disk_region)
{
    /* set the DD rom region */
    if (g_media_loader.set_dd_rom_region != NULL)
    {
        g_media_loader.set_dd_rom_region(g_media_loader.cb_data, *disk_region);
    }

    /* ask the core loader for DD disk filename */
    char* dd_ipl_rom_filename = (g_media_loader.get_dd_rom == NULL)
        ? NULL
        : g_media_loader.get_dd_rom(g_media_loader.cb_data);

    if ((dd_ipl_rom_filename == NULL) || (strlen(dd_ipl_rom_filename) == 0)) {
        goto no_dd;
    }

    struct file_storage dd_rom;
    memset(&dd_rom, 0, sizeof(dd_rom));

    if (open_rom_file_storage(&dd_rom, dd_ipl_rom_filename) != file_ok) {
        DebugMessage(M64MSG_ERROR, "Failed to load DD IPL ROM: %s. Disabling 64DD", dd_ipl_rom_filename);
        goto no_dd;
    }

    DebugMessage(M64MSG_INFO, "DD IPL ROM: %s", dd_ipl_rom_filename);

    /* load and swap DD IPL ROM */
    *rom_size = g_ifile_storage_ro.size(&dd_rom);
    memcpy(rom, g_ifile_storage_ro.data(&dd_rom), *rom_size);
    close_file_storage(&dd_rom);

    /* fetch 1st word to identify IPL ROM format */
    /* FIXME: use more robust ROM detection heuristic - do the same for regular ROMs */
    uint32_t pi_bsd_dom1_config = 0
        | ((uint32_t)rom[0] << 24)
        | ((uint32_t)rom[1] << 16)
        | ((uint32_t)rom[2] <<  8)
        | ((uint32_t)rom[3] <<  0);

    switch (pi_bsd_dom1_config)
    {
    case 0x80270740: /* Z64 - big endian */
        to_big_endian_buffer(rom, 4, *rom_size/4);
        break;

    case 0x40072780: /* N64 - little endian */
        to_little_endian_buffer(rom, 4, *rom_size/4);
        break;

    case 0x27804007: /* V64 - bi-endian */
        swap_buffer(rom, 2, *rom_size/2);
        break;

    default: /* unknown */
        DebugMessage(M64MSG_ERROR, "Invalid DD IPL ROM: Disabling 64DD.");
        *rom_size = 0;
        return;
    }

    return;

no_dd:
    free(dd_ipl_rom_filename);
    *rom_size = 0;
}

static int load_dd_disk(struct dd_disk* dd_disk, const struct storage_backend_interface** dd_idisk)
{
    /* ask the core loader for DD disk filename */
    char* dd_disk_filename = (g_media_loader.get_dd_disk == NULL)
        ? NULL
        : g_media_loader.get_dd_disk(g_media_loader.cb_data);

    /* handle the no disk case */
    if (dd_disk_filename == NULL || strlen(dd_disk_filename) == 0) {
        goto no_disk;
    }

    /* Get DD Disk size */
    size_t dd_size = 0;
    if (get_file_size(dd_disk_filename, &dd_size) != file_ok) {
        DebugMessage(M64MSG_ERROR, "Can't get DD disk file size");
        goto no_disk;
    }

    struct file_storage* fstorage = malloc(sizeof(struct file_storage));
    struct file_storage* fstorage_save = malloc(sizeof(struct file_storage));
    if (fstorage == NULL || fstorage_save == NULL) {
        DebugMessage(M64MSG_ERROR, "Failed to allocate DD file_storage");
        if (fstorage != NULL)      { free(fstorage);      fstorage = NULL; }
        if (fstorage_save != NULL) { free(fstorage_save); fstorage_save = NULL; }
        goto no_disk;
    }

    /* Determine disk save format */
    int save_format = ConfigGetParamInt(g_CoreConfig, "SaveDiskFormat");
    /* MAME disks only support full disk save */
    if (dd_size == MAME_FORMAT_DUMP_SIZE && save_format != 0) {
        DebugMessage(M64MSG_WARNING, "MAME disks only support full disk save format, switching to full disk format !");
        save_format = 0;
    }

    /* Determine save file name */
    char* save_filename = get_dd_disk_save_path(namefrompath(dd_disk_filename), save_format);
    if (save_filename == NULL) {
        DebugMessage(M64MSG_ERROR, "Failed to get DD save path, DD will be read-only.");
        save_format = -1;
    }

    /* Try loading *.{nd,d6}r file first (if SaveDiskFormat == 0) */
    if (save_format == 0)
    {
        if (open_rom_file_storage(fstorage, save_filename) != file_ok) {
            DebugMessage(M64MSG_WARNING, "Failed to load DD Disk save: %s.", save_filename);

            /* Try loading regular disk file */
            if (open_rom_file_storage(fstorage, dd_disk_filename) != file_ok) {
                DebugMessage(M64MSG_ERROR, "Failed to load DD Disk: %s.", dd_disk_filename);
                goto free_fstorage;
            }
        }
    }
    else
    {
        /* Try loading regular disk file */
        if (open_rom_file_storage(fstorage, dd_disk_filename) != file_ok) {
            DebugMessage(M64MSG_ERROR, "Failed to load DD Disk: %s.", dd_disk_filename);
            goto free_fstorage;
        }
    }

    /* Force fstorage to point to save_filename, to redirect all writes to save file,
     * (and to avoid corrupting 64DD dump)
     * save_filename is now owned by fstorage.
     * dd_disk_filename is not owned anymore and must be freed individually.
     */
    fstorage->filename = save_filename;

    /* Scan disk to deduce disk format and other parameters and expand its size for D64 */
    unsigned int format = 0;
    unsigned int development = 0;
    size_t offset_sys = 0;
    size_t offset_id = 0;
    size_t offset_ram = 0;
    size_t size_ram = 0;
    uint8_t* new_data = scan_and_expand_disk_format(fstorage->data, fstorage->size, &format, &development, &offset_sys, &offset_id, &offset_ram, &size_ram);
    if (new_data == NULL) {
        DebugMessage(M64MSG_ERROR, "Wrong disk format");
        goto wrong_disk_format;
    }
    else {
        fstorage->data = new_data;
    }

    /* Load RAM save data (if SaveDiskFormat == 1) */
    if (save_format == 1)
    {
        if (read_from_file(save_filename, &fstorage->data[offset_ram], size_ram) != file_ok)
        {
            DebugMessage(M64MSG_WARNING, "Failed to load DD Disk RAM area (*.ram): %s.", save_filename);
        }
    }

    switch(save_format)
    {
    case 0: /* Full disk */
        *dd_idisk = &g_istorage_disk_full;
        fstorage_save->filename = save_filename;
        fstorage_save->data = fstorage->data;
        fstorage_save->size = fstorage->size;
        fstorage_save->first_access = 1;
        break;
    case 1: /* RAM only */
        *dd_idisk = &g_istorage_disk_ram_only;
        fstorage_save->filename = save_filename;
        fstorage_save->data = &fstorage->data[offset_ram];
        fstorage_save->size = size_ram;
        fstorage_save->first_access = 1;
        break;
    default: /* read only */
        *dd_idisk = &g_istorage_disk_read_only;
        free(fstorage_save);
        fstorage_save = NULL;
    }

    /* Setup dd_disk */
    dd_disk->storage = fstorage;
    dd_disk->istorage = &g_ifile_storage_ro;
    dd_disk->save_storage = fstorage_save;
    dd_disk->isave_storage = (save_format >= 0) ? &g_ifile_storage : NULL;
    dd_disk->format = format;
    dd_disk->development = development;
    dd_disk->region = DDREGION_UNKNOWN;
    dd_disk->offset_sys = offset_sys;
    dd_disk->offset_id = offset_id;
    dd_disk->offset_ram = offset_ram;

    /* Generate LBA conversion table */
    GenerateLBAToPhysTable(dd_disk);

    DebugMessage(M64MSG_INFO, "DD Disk: %s - %zu - %s",
            dd_disk_filename,
            (*dd_idisk)->size(dd_disk),
            get_disk_format_name(format));

    /* Get region from disk and byteswap it as needed */
    uint32_t w = *(uint32_t*)(*dd_idisk)->data(dd_disk);
    if (dd_disk->format == DISK_FORMAT_SDK) {
        swap_buffer(&w, sizeof(w), 1);
    }
    
    /* Set region in dd_disk */
    if (w == DD_REGION_DV || development) {
        dd_disk->region = DDREGION_DEV;
    } else if (w == DD_REGION_JP) {
        dd_disk->region = DDREGION_JAPAN;
    } else if (w == DD_REGION_US) {
        dd_disk->region = DDREGION_US;
    }

    if (w == DD_REGION_JP || w == DD_REGION_US || w == DD_REGION_DV) {
        DebugMessage(M64MSG_WARNING, "Loading a saved disk");
    }

    free(dd_disk_filename);
    return 1;

wrong_disk_format:
    /* no need to close save_storage as it is a child of disk->storage */
    close_file_storage(fstorage);
free_fstorage:
    free(fstorage);
    free(fstorage_save);
no_disk:
    free(dd_disk_filename);
    *dd_idisk = NULL;

    return 0;
}

static void close_dd_disk(struct dd_disk* disk)
{
    if (disk->save_storage != NULL) {
        /* no need to close save_storage as it is a child of disk->storage */
        free(disk->save_storage);
        disk->save_storage = NULL;
    }

    if (disk->storage != NULL) {
        close_file_storage(disk->storage);
        free(disk->storage);
        disk->storage = NULL;
    }
}


struct gb_cart_data
{
    int control_id;
    struct file_storage rom_fstorage;
    struct file_storage ram_fstorage;
    void* gbcam_backend;
    const struct video_capture_backend_interface* igbcam_backend;
};

static struct gb_cart_data l_gb_carts_data[GAME_CONTROLLERS_COUNT];

static void init_gb_rom(void* opaque, void** storage, const struct storage_backend_interface** istorage)
{
    struct gb_cart_data* data = (struct gb_cart_data*)opaque;

    /* Ask the core loader for rom filename */
    char* rom_filename = (g_media_loader.get_gb_cart_rom == NULL)
        ? NULL
        : g_media_loader.get_gb_cart_rom(g_media_loader.cb_data, data->control_id);

    /* Handle the no cart case */
    if (rom_filename == NULL || strlen(rom_filename) == 0) {
        goto no_cart;
    }

    /* Open ROM file */
    if (open_rom_file_storage(&data->rom_fstorage, rom_filename) != file_ok) {
        DebugMessage(M64MSG_ERROR, "Failed to load ROM file: %s", rom_filename);
        goto no_cart;
    }

    DebugMessage(M64MSG_INFO, "GB Loader ROM: %s - %zu",
            data->rom_fstorage.filename,
            data->rom_fstorage.size);

    /* init GB ROM storage */
    *storage = &data->rom_fstorage;
    *istorage = &g_ifile_storage_ro;
    return;

no_cart:
    free(rom_filename);
    *storage = NULL;
    *istorage = NULL;
}

static void release_gb_rom(void* opaque)
{
    struct gb_cart_data* data = (struct gb_cart_data*)opaque;

    close_file_storage(&data->rom_fstorage);

    memset(&data->rom_fstorage, 0, sizeof(data->rom_fstorage));
}

static void init_gb_ram(void* opaque, size_t ram_size, void** storage, const struct storage_backend_interface** istorage)
{
    struct gb_cart_data* data = (struct gb_cart_data*)opaque;

    /* Ask the core loader for ram filename */
    char* ram_filename = (g_media_loader.get_gb_cart_ram == NULL)
        ? NULL
        : g_media_loader.get_gb_cart_ram(g_media_loader.cb_data, data->control_id);

    /* Handle the no RAM case
     * if NULL or empty string generate a filename
     */
    if (ram_filename == NULL || strlen(ram_filename) == 0) {
        free(ram_filename);
        ram_filename = get_gb_ram_path(namefrompath(data->rom_fstorage.filename), data->control_id+1);
    }

    /* Open RAM file
     * if file doesn't exists provide default content */
    int err = open_file_storage(&data->ram_fstorage, ram_size, ram_filename);
    if (err == file_open_error) {
        memset(data->ram_fstorage.data, 0, data->ram_fstorage.size);
        DebugMessage(M64MSG_INFO, "Providing default RAM content");
    }
    else if (err == file_read_error) {
        DebugMessage(M64MSG_WARNING, "Size mismatch between expected RAM size and effective file size");
    }

    DebugMessage(M64MSG_INFO, "GB Loader RAM: %s - %zu",
            data->ram_fstorage.filename,
            data->ram_fstorage.size);

    /* init GB RAM storage */
    *storage = &data->ram_fstorage;
    *istorage = &g_ifile_storage;
}

static void release_gb_ram(void* opaque)
{
    struct gb_cart_data* data = (struct gb_cart_data*)opaque;

    close_file_storage(&data->ram_fstorage);

    memset(&data->ram_fstorage, 0, sizeof(data->ram_fstorage));
}

void main_change_gb_cart(int control_id)
{
    struct transferpak* tpk = &g_dev.transferpaks[control_id];
    struct gb_cart* gb_cart = &g_dev.gb_carts[control_id];
    struct gb_cart_data* data = &l_gb_carts_data[control_id];

    /* reset gb_cart_data */
    memset(data, 0, sizeof(*data));
    data->control_id = control_id;

    init_gb_cart(gb_cart,
            data, init_gb_rom, release_gb_rom,
            data, init_gb_ram, release_gb_ram,
            NULL, &g_iclock_ctime_plus_delta,
            &data->control_id, &g_irumble_backend_plugin_compat,
            data->gbcam_backend, data->igbcam_backend);

    if (gb_cart->read_gb_cart == NULL) {
        gb_cart = NULL;
    }

    change_gb_cart(tpk, gb_cart);

    if (tpk->gb_cart != NULL) {
        const uint8_t* rom_data = gb_cart->irom_storage->data(gb_cart->rom_storage);
        DebugMessage(M64MSG_INFO, "Inserting GB cart %s into transferpak %u", rom_data + 0x134, control_id);
    }
    else {
        DebugMessage(M64MSG_INFO, "Removing GB cart from transferpak %u", control_id);
    }
}


/*********************************************************************************************************
* emulation thread - runs the core
*/


static void rmgxr_paper_stop_noop(void *user, uint32_t address, size_t length)
{
    (void)user;
    (void)address;
    (void)length;
}

m64p_error main_run(void)
{
    size_t i, k;
    size_t rdram_size;
    uint32_t count_per_op;
    uint32_t count_per_op_denom_pot;
    uint32_t emumode;
    uint32_t disable_extra_mem;
    int32_t si_dma_duration;
    int32_t no_compiled_jump;
    int32_t randomize_interrupt;
    struct file_storage eep;
    struct file_storage fla;
    struct file_storage sra;
    size_t dd_rom_size;
    struct dd_disk dd_disk;
    m64p_error failure_rval;

    int control_ids[GAME_CONTROLLERS_COUNT];
    struct controller_input_compat cin_compats[GAME_CONTROLLERS_COUNT];

    struct file_storage mpk_storages[GAME_CONTROLLERS_COUNT];
    struct file_storage mpk;

    void* gbcam_backend;
    const struct video_capture_backend_interface* igbcam_backend;

    memset(&banjo_budget,0,sizeof(banjo_budget));
    memset(&tooie_load,0,sizeof(tooie_load));
    memset(&bk_load,0,sizeof(bk_load));
    memset(&banjo_margin,0,sizeof(banjo_margin));
    memset(&dk64_extra_budget,0,sizeof(dk64_extra_budget));
    banjo_last_gate=-1;
    banjo_last_status=-99;
    /* XXX: select type of flashram from db */
    uint32_t flashram_type = MX29L1100_ID;

    uint16_t eeprom_type = JDT_NONE;
    switch (ROM_SETTINGS.savetype) {
        case SAVETYPE_EEPROM_4K:
            eeprom_type = JDT_EEPROM_4K;
            break;
        case SAVETYPE_EEPROM_16K:
            eeprom_type = JDT_EEPROM_16K;
            break;
    }

    /* Seed MPK ID gen using current time */
    uint64_t mpk_seed = !netplay_is_init() ? (uint64_t)time(NULL) : 0;
    l_mpk_idgen = xoshiro256pp_seed(mpk_seed);

    /* take the r4300 emulator mode from the config file at this point and cache it in a global variable */
    emumode = ConfigGetParamInt(g_CoreConfig, "R4300Emulator");

    /* set some other core parameters based on the config file values */
    savestates_set_autoinc_slot(ConfigGetParamBool(g_CoreConfig, "AutoStateSlotIncrement"));
    savestates_select_slot(ConfigGetParamInt(g_CoreConfig, "CurrentStateSlot"));
    no_compiled_jump = ConfigGetParamBool(g_CoreConfig, "NoCompiledJump");
    //We disable any randomness for netplay
    randomize_interrupt = !netplay_is_init() ? ConfigGetParamBool(g_CoreConfig, "RandomizeInterrupt") : 0;
    count_per_op = ConfigGetParamInt(g_CoreConfig, "CountPerOp");
    count_per_op_denom_pot = ConfigGetParamInt(g_CoreConfig, "CountPerOpDenomPot");

    if (ROM_SETTINGS.disableextramem)
        disable_extra_mem = ROM_SETTINGS.disableextramem;
    else
        disable_extra_mem = ConfigGetParamInt(g_CoreConfig, "DisableExtraMem");

    if (count_per_op <= 0)
        count_per_op = ROM_SETTINGS.countperop;

    if (count_per_op_denom_pot > 20)
        count_per_op_denom_pot = 20;
    banjo_rate_init(&count_per_op,&count_per_op_denom_pot);

    si_dma_duration = ConfigGetParamInt(g_CoreConfig, "SiDmaDuration");
    if (si_dma_duration < 0)
        si_dma_duration = ROM_SETTINGS.sidmaduration;

    //During netplay, player 1 is the source of truth for these settings
    netplay_sync_settings(&count_per_op, &count_per_op_denom_pot, &disable_extra_mem, &si_dma_duration, &emumode, &no_compiled_jump);

    rdram_size = (disable_extra_mem == 0) ? 0x800000 : 0x400000;

    cheat_add_hacks(&g_cheat_ctx, ROM_PARAMS.cheats);

    /* do byte-swapping if it hasn't been done yet */
#if !defined(M64P_BIG_ENDIAN)
    if (g_RomWordsLittleEndian == 0)
    {
        swap_buffer((uint8_t*)mem_base_u32(g_mem_base, MM_CART_ROM), 4, g_rom_size/4);
        g_RomWordsLittleEndian = 1;
    }
#endif

    /* Fill-in l_pak_type_idx and l_ipaks according to game compatibility */
    k = 0;
    if (ROM_SETTINGS.biopak) {
        l_ipaks[k++] = &g_ibiopak;
    }
    if (ROM_SETTINGS.mempak) {
        l_pak_type_idx[PLUGIN_MEMPAK] = k;
        l_ipaks[k] = &g_imempak;
        ++k;
    }
    if (ROM_SETTINGS.rumble) {
        l_pak_type_idx[PLUGIN_RUMBLE_PAK] = k;
        l_pak_type_idx[PLUGIN_RAW] = k;
        l_ipaks[k] = &g_irumblepak;
        ++k;
    }
    if (ROM_SETTINGS.transferpak) {
        l_pak_type_idx[PLUGIN_TRANSFER_PAK] = k;
        l_ipaks[k] = &g_itransferpak;
        ++k;
    }
    l_pak_type_idx[PLUGIN_NONE] = k;
    l_ipaks[k] = NULL;

    if (!ROM_SETTINGS.mempak) {
        l_pak_type_idx[PLUGIN_MEMPAK] = k;
    }
    if (!ROM_SETTINGS.rumble) {
        l_pak_type_idx[PLUGIN_RUMBLE_PAK] = k;
        l_pak_type_idx[PLUGIN_RAW] = k;
    }
    if (!ROM_SETTINGS.transferpak) {
        l_pak_type_idx[PLUGIN_TRANSFER_PAK] = k;
    }

    /* init GbCamera backend specified in the configuration file */
    init_video_capture_backend(&igbcam_backend, &gbcam_backend,
        g_CoreConfig, "GbCameraVideoCaptureBackend1");    

    /* open storage files, provide default content if not present */
    open_mpk_file(&mpk);
    open_eep_file(&eep);
    open_fla_file(&fla);
    open_sra_file(&sra);

    /* Load 64DD IPL ROM and Disk */
    const struct clock_backend_interface* dd_rtc_iclock = NULL;
    const struct storage_backend_interface* dd_idisk = NULL;
    memset(&dd_disk, 0, sizeof(dd_disk));

    /* try to load DD disk first, if that succeeds, pass the region to load_dd_rom */
    if (load_dd_disk(&dd_disk, &dd_idisk))
    {
        dd_rtc_iclock = &g_iclock_ctime_plus_delta;
        load_dd_rom((uint8_t*)mem_base_u32(g_mem_base, MM_DD_ROM), &dd_rom_size, &dd_disk.region);
    }
    else
    {
        dd_rom_size = 0;
    }

    /* ensure the 64DD rom & disk are loaded,
     * otherwise we have to bail right now */
    if (g_rom_size == 0 && dd_rom_size == 0)
    {
        goto on_disk_failure;
    }

    /* setup pif channel devices */
    void* joybus_devices[PIF_CHANNELS_COUNT];
    const struct joybus_device_interface* ijoybus_devices[PIF_CHANNELS_COUNT];

    memset(&g_dev.gb_carts, 0, GAME_CONTROLLERS_COUNT*sizeof(*g_dev.gb_carts));
    memset(&l_gb_carts_data, 0, GAME_CONTROLLERS_COUNT*sizeof(*l_gb_carts_data));
    memset(cin_compats, 0, GAME_CONTROLLERS_COUNT*sizeof(*cin_compats));

    netplay_read_registration(cin_compats);

    for (i = 0; i < GAME_CONTROLLERS_COUNT; ++i) {

        //During netplay, we "trick" the input plugin
        //by replacing the regular control_id with the ID that is controlling the player during netplay
        control_ids[i] = netplay_is_init() ? netplay_get_controller(i) : (int)i;

        /* if input plugin requests RawData let the input plugin do the channel device processing */
        if (Controls[i].RawData) {
            joybus_devices[i] = &control_ids[i];
            ijoybus_devices[i] = &g_ijoybus_device_plugin_compat;
        }
        else if (Controls[i].Type == CONT_TYPE_VRU) {
            const struct game_controller_flavor* cont_flavor =
                &g_vru_controller_flavor;
            joybus_devices[i] = &g_dev.controllers[i];
            ijoybus_devices[i] = &g_ijoybus_vru_controller;

            cin_compats[i].control_id = (int)i;
            cin_compats[i].cont = &g_dev.controllers[i];
            cin_compats[i].last_pak_type = Controls[i].Plugin;
            cin_compats[i].last_input = 0;
            cin_compats[i].netplay_count = 0;
            cin_compats[i].event_first = NULL;

            Controls[i].Plugin = PLUGIN_NONE;

            /* init vru_controller */
            init_game_controller(&g_dev.controllers[i],
                    cont_flavor,
                    &cin_compats[i], &g_icontroller_input_backend_plugin_compat,
                    NULL, NULL);
        }
        /* otherwise let the core do the processing */
        else {
            /* select appropriate controller
             * FIXME: assume for now that only standard controller is compatible
             * Use the rom db to know if other peripherals are compatibles (VRU, mouse, train, ...)
             */
            const struct game_controller_flavor* cont_flavor =
                &g_standard_controller_flavor;

            joybus_devices[i] = &g_dev.controllers[i];
            ijoybus_devices[i] = &g_ijoybus_device_controller;

            cin_compats[i].control_id = (int)i;
            cin_compats[i].cont = &g_dev.controllers[i];
            cin_compats[i].tpk = &g_dev.transferpaks[i];
            cin_compats[i].last_pak_type = Controls[i].Plugin;
            cin_compats[i].last_input = 0;
            cin_compats[i].netplay_count = 0;
            cin_compats[i].event_first = NULL;

            l_gb_carts_data[i].control_id = (int)i;

            l_gb_carts_data[i].gbcam_backend = gbcam_backend;
            l_gb_carts_data[i].igbcam_backend = igbcam_backend;

            l_paks_idx[i] = 0;

            //Don't use the selected pak if it's not available for the game, instead use NONE
            if (l_ipaks[l_pak_type_idx[Controls[i].Plugin]] == NULL) {
                Controls[i].Plugin = PLUGIN_NONE;
            }

            /* init all compatibles paks */
            for(k = 0; k < PAK_MAX_SIZE; ++k) {
                /* Bio Pak */
                if (l_ipaks[k] == &g_ibiopak) {
                    init_biopak(&g_dev.biopaks[i], 64);
                    l_paks[i][k] = &g_dev.biopaks[i];

                    if (Controls[i].Plugin == PLUGIN_BIO_PAK) {
                        l_paks_idx[i] = k;
                    }
                }
                /* Memory Pak */
                else if (l_ipaks[k] == &g_imempak) {
                    mpk_storages[i].data = mpk.data + i * MEMPAK_SIZE;
                    mpk_storages[i].size = MEMPAK_SIZE;
                    mpk_storages[i].offset = i * MEMPAK_SIZE;
                    mpk_storages[i].filename = (void*)&mpk; /* OK for isubfile_storage */

                    init_mempak(&g_dev.mempaks[i], &mpk_storages[i], &g_isubfile_storage);
                    l_paks[i][k] = &g_dev.mempaks[i];

                    if (Controls[i].Plugin == PLUGIN_MEMPAK) {
                        l_paks_idx[i] = k;
                    }
                }
                /* Rumble Pak */
                else if (l_ipaks[k] == &g_irumblepak) {
                    init_rumblepak(&g_dev.rumblepaks[i], &control_ids[i], &g_irumble_backend_plugin_compat);
                    l_paks[i][k] = &g_dev.rumblepaks[i];

                    if (Controls[i].Plugin == PLUGIN_RUMBLE_PAK
                     || Controls[i].Plugin == PLUGIN_RAW) {
                        l_paks_idx[i] = k;
                    }
                }
                /* Transfer Pak */
                else if (l_ipaks[k] == &g_itransferpak) {

                    /* init GB cart */
                    init_gb_cart(&g_dev.gb_carts[i],
                            &l_gb_carts_data[i], init_gb_rom, release_gb_rom,
                            &l_gb_carts_data[i], init_gb_ram, release_gb_ram,
                            NULL, &g_iclock_ctime_plus_delta,
                            &l_gb_carts_data[i].control_id, &g_irumble_backend_plugin_compat,
                            l_gb_carts_data[i].gbcam_backend, l_gb_carts_data[i].igbcam_backend);

                    init_transferpak(&g_dev.transferpaks[i], (g_dev.gb_carts[i].read_gb_cart == NULL) ? NULL : &g_dev.gb_carts[i]);
                    l_paks[i][k] = &g_dev.transferpaks[i];

                    if (Controls[i].Plugin == PLUGIN_TRANSFER_PAK) {
                        l_paks_idx[i] = k;
                    }

                    /* enable GB cart switch */
                    cin_compats[i].gb_cart_switch_enabled = 1;
                }
                /* No Pak */
                else {
                    l_ipaks[k] = NULL;
                    l_paks[i][k] = NULL;

                    if (Controls[i].Plugin == PLUGIN_NONE) {
                        l_paks_idx[i] = k;
                    }

                    break;
                }
            }

            /* init game_controller */
            init_game_controller(&g_dev.controllers[i],
                    cont_flavor,
                    &cin_compats[i], &g_icontroller_input_backend_plugin_compat,
                    l_paks[i][l_paks_idx[i]], l_ipaks[l_paks_idx[i]]);

            if (l_ipaks[l_paks_idx[i]] != NULL) {
                DebugMessage(M64MSG_INFO, "Game controller %u (%s) has a %s plugged in",
                    (uint32_t) i, cont_flavor->name, l_ipaks[l_paks_idx[i]]->name);
            } else {
                DebugMessage(M64MSG_INFO, "Game controller %u (%s) has nothing plugged in",
                    (uint32_t) i, cont_flavor->name);
            }
        }
    }
    for (i = GAME_CONTROLLERS_COUNT; i < PIF_CHANNELS_COUNT; ++i) {
        joybus_devices[i] = &g_dev.cart;
        ijoybus_devices[i] = &g_ijoybus_device_cart;
    }

    init_device(&g_dev,
                g_mem_base,
                emumode,
                count_per_op,
                count_per_op_denom_pot,
                no_compiled_jump,
                randomize_interrupt,
                g_start_address,
                &g_dev.ai, &g_iaudio_out_backend_plugin_compat, ((float)ROM_SETTINGS.aidmamodifier / 100.0),
                si_dma_duration,
                rdram_size,
                joybus_devices, ijoybus_devices,
                vi_clock_from_tv_standard(ROM_PARAMS.systemtype), vi_expected_refresh_rate_from_tv_standard(ROM_PARAMS.systemtype),
                NULL, &g_iclock_ctime_plus_delta,
                g_rom_size,
                eeprom_type,
                &eep, &g_ifile_storage,
                flashram_type,
                &fla, &g_ifile_storage,
                &sra, &g_ifile_storage,
                NULL, dd_rtc_iclock,
                dd_rom_size,
                &dd_disk, dd_idisk);

    // Attach rom to plugins
    failure_rval = M64ERR_PLUGIN_FAIL;
    if (!gfx.romOpen())
    {
        goto on_gfx_open_failure;
    }
    if (!audio.romOpen())
    {
        goto on_audio_open_failure;
    }
    if (!input.romOpen())
    {
        goto on_input_open_failure;
    }

    /* set up the SDL key repeat and event filter to catch keyboard/joystick commands for the core */
    event_initialize();

    /* initialize frame counter */
    l_CurrentFrame = 0;

    /* initialize the on-screen display */
    if (ConfigGetParamBool(g_CoreConfig, "OnScreenDisplay"))
    {
        // init on-screen display
        int width = 640, height = 480;
        gfx.readScreen(NULL, &width, &height, 0); // read screen to get width and height
        osd_init(width, height);
    }

    // setup rendering callback from video plugin to the core, for screenshots and On-Screen-Display
    gfx.setRenderingCallback(video_plugin_render_callback);

#ifdef WITH_LIRC
    lircStart();
#endif // WITH_LIRC

#ifdef DBG
    if (ConfigGetParamBool(g_CoreConfig, "EnableDebugger"))
        init_debugger();
#endif

    /* Startup message on the OSD */
    osd_new_message(OSD_MIDDLE_CENTER, "Mupen64Plus Started...");

    reset_limiter_schedule = 1;
    g_EmulatorRunning = 1;
    xr_visibility_session(1);
    banjo_rate_publish(1);
    StateChanged(M64CORE_EMU_STATE, M64EMU_RUNNING);

    rmgxr_ct_open(&rmgxr_core_times,getenv("RMG_XR_CORE_TIMING_LOG"),SDL_GetPerformanceFrequency(),emumode,count_per_op,count_per_op_denom_pot,ROM_SETTINGS.MD5);
    rmgxr_core_timing_active=rmgxr_core_times.file!=NULL;rmgxr_core_timing_tlb_maps=0;
    poweron_device(&g_dev);
    pif_bootrom_hle_execute(&g_dev.r4300);
    run_device(&g_dev);
    xr_visibility_session(0);
    banjo_rate_publish(0);
    banjo_rate.game=banjo_rate.owns_wait=0;
    rmgxr_core_timing_active=0;rmgxr_ct_close(&rmgxr_core_times);

    /* now begin to shut down */
#ifdef WITH_LIRC
    lircStop();
#endif // WITH_LIRC

#ifdef DBG
    if (g_DebuggerActive)
        destroy_debugger();
#endif
    /* release gb_carts */
    for(i = 0; i < GAME_CONTROLLERS_COUNT; ++i) {
        if (!Controls[i].RawData  && (Controls[i].Type == CONT_TYPE_STANDARD) && g_dev.gb_carts[i].read_gb_cart != NULL) {
            release_gb_rom(&l_gb_carts_data[i]);
            release_gb_ram(&l_gb_carts_data[i]);
        }
    }

    igbcam_backend->close(gbcam_backend);
    igbcam_backend->release(gbcam_backend);

    close_file_storage(&sra);
    close_file_storage(&fla);
    close_file_storage(&eep);
    close_file_storage(&mpk);
    close_dd_disk(&dd_disk);

    /* reset pif */
    close_pif();

    if (ConfigGetParamBool(g_CoreConfig, "OnScreenDisplay"))
    {
        osd_exit();
    }

    const int paper_restore = rmgxr_paper_general_restore(
        g_dev.rdram.dram, g_dev.rdram.dram_size, ROM_SETTINGS.MD5,
        0, rmgxr_paper_stop_noop, NULL);
    if (paper_restore == 3)
        DebugMessage(M64MSG_INFO, "PAPER-GENERAL RESTORED both function windows at stopped CPU boundary");
    else if (paper_restore < 0)
        DebugMessage(M64MSG_WARNING, "PAPER-GENERAL stop restoration REFUSED guard=%d", paper_restore);
    rsp.romClosed();
    input.romClosed();
    audio.romClosed();
    gfx.romClosed();

    // clean up
    g_EmulatorRunning = 0;
    StateChanged(M64CORE_EMU_STATE, M64EMU_STOPPED);

    return M64ERR_SUCCESS;

on_disk_failure:
    failure_rval = M64ERR_INVALID_STATE;
    rsp.romClosed();
    input.romClosed();
on_input_open_failure:
    audio.romClosed();
on_audio_open_failure:
    gfx.romClosed();
on_gfx_open_failure:
    /* release gb_carts */
    for(i = 0; i < GAME_CONTROLLERS_COUNT; ++i) {
        if (!Controls[i].RawData  && (Controls[i].Type == CONT_TYPE_STANDARD) && g_dev.gb_carts[i].read_gb_cart != NULL) {
            release_gb_rom(&l_gb_carts_data[i]);
            release_gb_ram(&l_gb_carts_data[i]);
        }
    }

    igbcam_backend->close(gbcam_backend);
    igbcam_backend->release(gbcam_backend);

    /* release storage files */
    close_file_storage(&sra);
    close_file_storage(&fla);
    close_file_storage(&eep);
    close_file_storage(&mpk);
    close_dd_disk(&dd_disk);

    /* reset pif */
    close_pif();

    return failure_rval;
}

void main_stop(void)
{
    /* note: this operation is asynchronous.  It may be called from a thread other than the
       main emulator thread, and may return before the emulator is completely stopped */
    if (!g_EmulatorRunning)
        return;

    DebugMessage(M64MSG_STATUS, "Stopping emulation.");
    if(l_msgPause)
    {
        osd_delete_message(l_msgPause);
        l_msgPause = NULL;
    }
    if(l_msgFF)
    {
        osd_delete_message(l_msgFF);
        l_msgFF = NULL;
    }
    if(l_msgVol)
    {
        osd_delete_message(l_msgVol);
        l_msgVol = NULL;
    }
    if (g_rom_pause)
    {
        g_rom_pause = 0;
        StateChanged(M64CORE_EMU_STATE, M64EMU_RUNNING);
    }

    stop_device(&g_dev);

#ifdef DBG
    if(g_DebuggerActive)
    {
        debugger_step();
    }
#endif
}

m64p_error open_pif(const unsigned char* pifimage, unsigned int size)
{
    md5_byte_t old_pif_ntsc_md5[] = {0x49, 0x21, 0xD5, 0xF2, 0x16, 0x5D, 0xEE, 0x6E, 0x24, 0x96, 0xF4, 0x38, 0x8C, 0x4C, 0x81, 0xDA};
    md5_byte_t old_pif_pal_md5[]  = {0x2B, 0x6E, 0xEC, 0x58, 0x6F, 0xAA, 0x43, 0xF3, 0x46, 0x23, 0x33, 0xB8, 0x44, 0x83, 0x45, 0x54};

    md5_byte_t pif_ntsc_md5[] = {0x5C, 0x12, 0x4E, 0x79, 0x48, 0xAD, 0xA8, 0x5D, 0xA6, 0x03, 0xA5, 0x22, 0x78, 0x29, 0x40, 0xD0};
    md5_byte_t pif_pal_md5[]  = {0xD4, 0x23, 0x2D, 0xC9, 0x35, 0xCA, 0xD0, 0x65, 0x0A, 0xC2, 0x66, 0x4D, 0x52, 0x28, 0x1F, 0x3A};

    uint32_t *dst32 = mem_base_u32(g_mem_base, MM_PIF_MEM);
    uint32_t *src32 = (uint32_t*) pifimage;
    md5_state_t state;
    md5_byte_t digest[16];

    md5_init(&state);
    md5_append(&state, (const md5_byte_t*)pifimage, size);
    md5_finish(&state, digest);

    if (memcmp(digest, old_pif_ntsc_md5, 16) == 0 ||
        memcmp(digest, pif_ntsc_md5, 16) == 0)
    {
        DebugMessage(M64MSG_INFO, "Using NTSC PIF ROM");
    }
    else if (memcmp(digest, old_pif_pal_md5, 16) == 0 ||
             memcmp(digest, pif_pal_md5, 16) == 0)
    {
        DebugMessage(M64MSG_INFO, "Using PAL PIF ROM");
    }
    else
    {
        DebugMessage(M64MSG_ERROR, "Invalid PIF ROM");
        return M64ERR_INPUT_INVALID;
    }

    for (unsigned int i = 0; i < size; i += 4)
        *dst32++ = big32(*src32++);

    g_start_address = UINT32_C(0xbfc00000);
    return M64ERR_SUCCESS;
}

m64p_error close_pif(void)
{
    g_start_address = UINT32_C(0xa4000040);
    return M64ERR_SUCCESS;
}
