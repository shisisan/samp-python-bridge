#pragma once

#include "amx/amx.h"
#include "plugincommon.h"

#include <string>
#include <vector>
#include <functional>

typedef void* (*logprintf_t)(const char* fmt, ...);
extern logprintf_t logprintf;