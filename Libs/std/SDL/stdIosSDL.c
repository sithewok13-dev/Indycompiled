// iOS builds: game data in the app's Documents folder, the log, run-loop waits and the ANGLE (Metal) GL context.
//
// Game data: the player copies their own copy of the game into Files > On My iPhone > Infernal Machine (the app's
// Documents folder), anywhere up to two folders down: the installed game folder, its Resource folder, or just the
// GOB files. Nothing of the game is in the app. The folder holding CD1.GOB becomes the working dir, as on the other
// platforms, so Jones.cfg and JonesLog.txt are written next to the GOBs and the saves go to ../SaveGames: all of it in
// Documents, where the Files app shows it.
//
// Rendering: SDL3's UIKit video backend only offers EAGL (Apple's deprecated GLES) and no EGL, so the GLES 3 context
// comes from ANGLE on a CAMetalLayer that SDL makes for the window (SDL_Metal_CreateView). The renderer's GLSL ES
// 3.00 shaders stay as they are; ANGLE turns them into Metal shaders. The same design as the owner's Jedi Knight port.
#include "stdIosSDL.h"

#ifdef INDY_IOS

#include <CoreFoundation/CoreFoundation.h>
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <EGL/eglext_angle.h>
#include <SDL3/SDL.h>
#include <SDL3/SDL_metal.h>

#include <dirent.h>
#include <dlfcn.h>
#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

// ---- game data ---------------------------------------------------------------------------------------------------

static const char* stdIos_aNeeded[] = { "Jones3D.GOB", "CD1.GOB", "CD2.GOB" };

static bool stdIos_IsDir(const char* pPath)
{
    struct stat st;
    return stat(pPath, &st) == 0 && S_ISDIR(st.st_mode);
}

// Whether folder pDir holds a file named pName, in any letter case
static bool stdIos_HasFile(const char* pDir, const char* pName)
{
    DIR* pDirp = opendir(pDir);
    if ( !pDirp ) return false;
    bool bFound = false;
    struct dirent* pEnt;
    while ( !bFound && (pEnt = readdir(pDirp)) != NULL )
    {
        bFound = strcasecmp(pEnt->d_name, pName) == 0;
    }
    closedir(pDirp);
    return bFound;
}

// The first folder holding CD1.GOB: pDir itself, then up to depth folders down (alphabetical order is not needed:
// one copy of the game is expected). Hidden folders and .Trash are skipped.
static bool stdIos_FindData(const char* pDir, int depth, char* pOut, size_t outSize)
{
    if ( stdIos_HasFile(pDir, "CD1.GOB") )
    {
        snprintf(pOut, outSize, "%s", pDir);
        return true;
    }
    if ( depth <= 0 ) return false;

    DIR* pDirp = opendir(pDir);
    if ( !pDirp ) return false;
    bool bFound = false;
    struct dirent* pEnt;
    while ( !bFound && (pEnt = readdir(pDirp)) != NULL )
    {
        if ( pEnt->d_name[0] == '.' ) continue;
        char aSub[1024];
        snprintf(aSub, sizeof(aSub), "%s/%s", pDir, pEnt->d_name);
        if ( stdIos_IsDir(aSub) ) bFound = stdIos_FindData(aSub, depth - 1, pOut, outSize);
    }
    closedir(pDirp);
    return bFound;
}

// The GOB files missing from pDir, as a list for the message ("" when none are)
static void stdIos_MissingFiles(const char* pDir, char* pOut, size_t outSize)
{
    pOut[0] = '\0';
    for ( size_t i = 0; i < sizeof(stdIos_aNeeded) / sizeof(stdIos_aNeeded[0]); ++i )
    {
        if ( !stdIos_HasFile(pDir, stdIos_aNeeded[i]) )
        {
            size_t len = strlen(pOut);
            snprintf(pOut + len, outSize - len, "%s%s", len ? ", " : "", stdIos_aNeeded[i]);
        }
    }
}

// A note in Documents, so the app's folder shows in the Files app from the first start and says what goes there
static void stdIos_WriteNote(const char* pDocs)
{
    char aPath[1024];
    snprintf(aPath, sizeof(aPath), "%s/Put your game files here.txt", pDocs);
    FILE* pFile = fopen(aPath, "w");
    if ( !pFile ) return;
    fputs("Indiana Jones and the Infernal Machine (unofficial iOS port)\n\n"
          "Copy your own copy of the game (Steam or GOG) into this folder: the whole installed game folder, its\n"
          "Resource folder, or just the files Jones3D.GOB, CD1.GOB and CD2.GOB. Anywhere up to two folders down works.\n"
          "The movie files (*.snm) and the KeySets folder are welcome too.\n\n"
          "Saves, settings (Jones.cfg) and logs (JonesLog.txt, IndyLog.txt) are written in this folder as well.\n", pFile);
    fclose(pFile);
}

int stdIos_PrepareDataDir(void)
{
    const char* pHome = getenv("HOME");
    if ( !pHome ) pHome = ".";
    char aDocs[1024];
    snprintf(aDocs, sizeof(aDocs), "%s/Documents", pHome);
    mkdir(aDocs, 0755);

    // The log: everything the engine and SDL print, readable in the Files app (the previous run's kept as .old)
    char aLog[1100], aOld[1100];
    snprintf(aLog, sizeof(aLog), "%s/IndyLog.txt", aDocs);
    snprintf(aOld, sizeof(aOld), "%s/IndyLog.old.txt", aDocs);
    rename(aLog, aOld);
    if ( freopen(aLog, "w", stderr) ) setvbuf(stderr, NULL, _IONBF, 0);
    if ( freopen(aLog, "a", stdout) ) setvbuf(stdout, NULL, _IOLBF, 0);

    char aData[1024];
    for ( ;; )
    {
        if ( stdIos_FindData(aDocs, 2, aData, sizeof(aData)) )
        {
            char aMissing[128];
            stdIos_MissingFiles(aData, aMissing, sizeof(aMissing));
            if ( !aMissing[0] ) break;

            char aMsg[1400];
            snprintf(aMsg, sizeof(aMsg),
                     "The game files are only partly there.\n\nMissing next to CD1.GOB: %s\n\n"
                     "Folder: %s\n\nCopy them in with the Files app, then tap Check again.",
                     aMissing, aData + strlen(pHome) + 1);
            const SDL_MessageBoxButtonData aButtons[] = { { SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, 0, "Check again" } };
            const SDL_MessageBoxData box = { SDL_MESSAGEBOX_WARNING, NULL, "Game files incomplete", aMsg, 1, aButtons, NULL };
            int button;
            SDL_ShowMessageBox(&box, &button);
            continue;
        }

        stdIos_WriteNote(aDocs);
        fprintf(stderr, "stdIos: no game data in %s yet\n", aDocs);
        const SDL_MessageBoxButtonData aButtons[] = { { SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, 0, "Check again" } };
        const SDL_MessageBoxData box = {
            SDL_MESSAGEBOX_INFORMATION, NULL, "Add your game files",
            "This app needs your own copy of Indiana Jones and the Infernal Machine (Steam or GOG). None of the game "
            "comes with the app.\n\n"
            "Open the Files app, go to On My iPhone > Infernal Machine, and copy in the game's folder, its Resource "
            "folder, or just Jones3D.GOB, CD1.GOB and CD2.GOB (up to two folders down is fine).\n\n"
            "Then come back and tap Check again.",
            1, aButtons, NULL
        };
        int button;
        SDL_ShowMessageBox(&box, &button);
    }

    if ( chdir(aData) != 0 )
    {
        fprintf(stderr, "stdIos: chdir %s failed: %s\n", aData, strerror(errno));
        return 1;
    }
    char aSaves[1100];
    snprintf(aSaves, sizeof(aSaves), "%s/../SaveGames", aData);
    mkdir(aSaves, 0755);
    fprintf(stderr, "stdIos: game data in %s\n", aData);
    return 0;
}

// ---- waits ---------------------------------------------------------------------------------------------------------

static uint64_t stdIos_Ns(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
}

void stdIos_Wait(uint64_t ns)
{
    if ( !pthread_main_np() ) // other threads (sound, movies' decoder) may sleep
    {
        struct timespec ts = { (time_t)(ns / 1000000000ull), (long)(ns % 1000000000ull) };
        nanosleep(&ts, NULL);
        return;
    }
    const uint64_t until = stdIos_Ns() + ns;
    for ( ;; )
    {
        const uint64_t now = stdIos_Ns();
        if ( now + 200000ull >= until ) break;
        CFRunLoopRunInMode(kCFRunLoopDefaultMode, (double)(until - now - 100000ull) * 1e-9, true); // back after a source
    }
    const uint64_t now = stdIos_Ns();
    if ( now < until )
    {
        struct timespec ts = { 0, (long)(until - now) }; // under 0.2 ms
        nanosleep(&ts, NULL);
    }
}

// ---- OpenGL ES 3 through ANGLE -----------------------------------------------------------------------------------

static SDL_MetalView stdIos_metalView = NULL;
static EGLDisplay    stdIos_display   = EGL_NO_DISPLAY;
static EGLSurface    stdIos_surface   = EGL_NO_SURFACE;
static EGLContext    stdIos_context   = EGL_NO_CONTEXT;

static bool stdIos_GLFail(const char* pWhat)
{
    fprintf(stderr, "stdIos: %s (EGL error 0x%04x)\n", pWhat, (unsigned)eglGetError());
    SDL_SetError("%s", pWhat);
    stdIos_DestroyGLContext();
    return false;
}

bool stdIos_CreateGLContext(SDL_Window* pWindow)
{
    if ( stdIos_context != EGL_NO_CONTEXT ) stdIos_DestroyGLContext();

    stdIos_metalView = SDL_Metal_CreateView(pWindow);
    if ( !stdIos_metalView ) return stdIos_GLFail("SDL_Metal_CreateView failed");
    void* pLayer = SDL_Metal_GetLayer(stdIos_metalView);
    if ( !pLayer ) return stdIos_GLFail("SDL_Metal_GetLayer failed");

    PFNEGLGETPLATFORMDISPLAYEXTPROC pfGetPlatformDisplay =
        (PFNEGLGETPLATFORMDISPLAYEXTPROC)eglGetProcAddress("eglGetPlatformDisplayEXT");
    if ( pfGetPlatformDisplay )
    {
        const EGLint aAttribs[] = { EGL_PLATFORM_ANGLE_TYPE_ANGLE, EGL_PLATFORM_ANGLE_TYPE_METAL_ANGLE, EGL_NONE };
        stdIos_display = pfGetPlatformDisplay(EGL_PLATFORM_ANGLE_ANGLE, EGL_DEFAULT_DISPLAY, aAttribs);
    }
    if ( stdIos_display == EGL_NO_DISPLAY ) stdIos_display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if ( stdIos_display == EGL_NO_DISPLAY ) return stdIos_GLFail("eglGetDisplay failed");

    EGLint major = 0, minor = 0;
    if ( !eglInitialize(stdIos_display, &major, &minor) ) return stdIos_GLFail("eglInitialize failed");
    fprintf(stderr, "stdIos: EGL %d.%d, %s\n", major, minor, eglQueryString(stdIos_display, EGL_VENDOR));

    const EGLint aConfig[] = {
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT, EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8,
        EGL_DEPTH_SIZE, 24, EGL_STENCIL_SIZE, 8, EGL_NONE
    };
    EGLConfig config = NULL;
    EGLint numConfigs = 0;
    if ( !eglChooseConfig(stdIos_display, aConfig, &config, 1, &numConfigs) || numConfigs < 1 )
    {
        return stdIos_GLFail("eglChooseConfig found no GLES 3 config");
    }

    stdIos_surface = eglCreateWindowSurface(stdIos_display, config, (EGLNativeWindowType)pLayer, NULL);
    if ( stdIos_surface == EGL_NO_SURFACE ) return stdIos_GLFail("eglCreateWindowSurface failed");

    const EGLint aContext[] = { EGL_CONTEXT_MAJOR_VERSION, 3, EGL_CONTEXT_MINOR_VERSION, 0, EGL_NONE };
    stdIos_context = eglCreateContext(stdIos_display, config, EGL_NO_CONTEXT, aContext);
    if ( stdIos_context == EGL_NO_CONTEXT ) return stdIos_GLFail("eglCreateContext failed");

    if ( !eglMakeCurrent(stdIos_display, stdIos_surface, stdIos_surface, stdIos_context) )
    {
        return stdIos_GLFail("eglMakeCurrent failed");
    }
    eglSwapInterval(stdIos_display, 1);
    return true;
}

void stdIos_DestroyGLContext(void)
{
    if ( stdIos_display != EGL_NO_DISPLAY )
    {
        eglMakeCurrent(stdIos_display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
        if ( stdIos_context != EGL_NO_CONTEXT ) eglDestroyContext(stdIos_display, stdIos_context);
        if ( stdIos_surface != EGL_NO_SURFACE ) eglDestroySurface(stdIos_display, stdIos_surface);
        eglTerminate(stdIos_display);
    }
    stdIos_context = EGL_NO_CONTEXT;
    stdIos_surface = EGL_NO_SURFACE;
    stdIos_display = EGL_NO_DISPLAY;
    if ( stdIos_metalView )
    {
        SDL_Metal_DestroyView(stdIos_metalView);
        stdIos_metalView = NULL;
    }
}

void stdIos_SwapBuffers(void)
{
    if ( stdIos_surface != EGL_NO_SURFACE ) eglSwapBuffers(stdIos_display, stdIos_surface);
}

void stdIos_SetSwapInterval(int interval)
{
    if ( stdIos_display != EGL_NO_DISPLAY ) eglSwapInterval(stdIos_display, interval);
}

void* stdIos_GetProcAddress(const char* pName)
{
    // ANGLE's eglGetProcAddress returns core functions too (EGL_KHR_get_all_proc_addresses). Else straight from
    // libGLESv2.framework: never dlsym(RTLD_DEFAULT), which would find the engine's own function pointers, named
    // like the GL functions (stdGLES.h).
    void* pFunc = (void*)eglGetProcAddress(pName);
    if ( pFunc ) return pFunc;
    static void* pLib = NULL;
    if ( !pLib ) pLib = dlopen("@executable_path/Frameworks/libGLESv2.framework/libGLESv2", RTLD_LAZY | RTLD_LOCAL);
    return pLib ? dlsym(pLib, pName) : NULL;
}

#endif // INDY_IOS
