#ifndef DEBUG_H
#define DEBUG_H

#include "quickchat.h"
#include <tlhelp32.h>
#include <psapi.h>
#include <stdio.h>

void ShowDebugInfo(void);
void ShowEnvironmentInfo(void);
void ShowProcessInfo(HWND hWnd);
void TriggerCrash(void);

#endif
