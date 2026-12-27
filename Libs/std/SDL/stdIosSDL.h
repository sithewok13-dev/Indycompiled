// iOS builds: where the game data is (the app's Documents folder, filled with the Files app), the log, waits that
// keep UIKit's touches flowing, and the OpenGL ES 3 context through ANGLE (Metal). See stdIosSDL.c.
#ifndef STD_IOSSDL_H
#define STD_IOSSDL_H
#include <stdbool.h>
#include <stdint.h>

#ifdef INDY_IOS

typedef struct SDL_Window SDL_Window;

// Sends stdout and stderr to Documents/IndyLog.txt, finds the game data in Documents (a folder holding CD1.GOB, up
// to two folders down: the game folder, its Resource folder or the GOBs alone), and makes that folder the working
// dir, as the game's install layout expects (Jones.cfg and JonesLog.txt there, saves in ../SaveGames). Until the
// data is there it shows a screen saying where to copy it. Returns 0 on success.
int stdIos_PrepareDataDir(void);

// A wait on the main thread that runs its run loop instead of sleeping: a sleeping main thread has UIKit hold the
// touches back for seconds
void stdIos_Wait(uint64_t ns);

// The OpenGL ES 3 context through ANGLE on a CAMetalLayer of pWindow (SDL3's UIKit backend has no EGL). Drop-ins
// for SDL_GL_CreateContext, SDL_GL_DestroyContext, SDL_GL_SwapWindow, SDL_GL_SetSwapInterval, SDL_GL_GetProcAddress.
bool stdIos_CreateGLContext(SDL_Window* pWindow);
void stdIos_DestroyGLContext(void);
void stdIos_SwapBuffers(void);
void stdIos_SetSwapInterval(int interval);
void* stdIos_GetProcAddress(const char* pName);

#endif // INDY_IOS
#endif // STD_IOSSDL_H
