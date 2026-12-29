#pragma once
#include "Common.h"

// Event headers
#include "EventHandler.h"

// Memory hearders
#include "BlockAllocator.h"
#include "Handle.h"
#include "HandlePool.h"
#include "TypedAllocator.h"
#include "ObjectPool.h"

// Meta headers
#include "Meta.h"
#include "MetaRegistration.h"

// Plataform headers (Win32 only, until the SDL3 port)
#if defined(_WIN32)
#include "DialogBoxUtil.h"
#include "Window.h"
#include "WindowMessageHandler.h"
#endif

// Util headers
#include "DebugUtil.h"
#include "FileUtil.h"
#include "TimeUtil.h"
#include "FpsHelper.h"
