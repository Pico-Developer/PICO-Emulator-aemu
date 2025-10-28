// Copyright (C) 2019 The Android Open Source Project
// Copyright (C) 2019 Google Inc.
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
// http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.
#pragma once

#include <stdint.h>
#include <inttypes.h>
#include <string>
#include <set>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN 1
#include <windows.h>
#else
#include <pthread.h>
#endif

#if defined(AEMU_TRACING_SHARED) && defined(_MSC_VER)
#if defined(TRACING_EXPORTS)
#define TRACING_API __declspec(dllexport)
#define TRACING_API_TEMPLATE_DECLARE
#define TRACING_API_TEMPLATE_DEFINE __declspec(dllexport)
#else
#define TRACING_API __declspec(dllimport)
#define TRACING_API_TEMPLATE_DECLARE
#define TRACING_API_TEMPLATE_DEFINE __declspec(dllimport)
#endif  // defined(TRACING_EXPORTS)
#elif defined(AEMU_UI_SHARED)
#define TRACING_API __attribute__((visibility("default")))
#define TRACING_API_TEMPLATE_DECLARE __attribute__((visibility("default")))
#define TRACING_API_TEMPLATE_DEFINE
#else
#define TRACING_API
#define TRACING_API_TEMPLATE_DECLARE
#define TRACING_API_TEMPLATE_DEFINE
#endif
// Library to perform tracing. Talks to platform-specific
// tracing libraries.
namespace android {
namespace base {

enum GtopGraphicDomain {
    GTOP_DOMAIN_QEMU_VK = 0,
    GTOP_DOMAIN_ANGLE_VK = 1,
    GTOP_DOMAIN_MVK_VK = 2,
    GTOP_DOMAIN_MAX,
};

enum GraphicItemType {
/********** Memory Size **********/
    GTOP_MEMORY_VK = 0,
    GTOP_MEMORY_GL,
    GTOP_MEMORY_MVK,

/********** Graphic Item Type **********/
    // egl resources count
    GTOP_EGL_IMAGE = 128,

    // gles resources count
    GTOP_GL_TEXTURE,
    GTOP_GL_BUFFER,

    // vulkan resources count
    GTOP_VK_MEMORY = 256,
    GTOP_VK_IMAGE,
    GTOP_VK_IMAGE_VIEW,
    GTOP_VK_BUFFER,
    GTOP_VK_BUFFER_VIEW,

    // vulkan resource count in moltenvk
    GTOP_VK_MEMORY_MVK = 384,
    GTOP_VK_IMAGE_MVK,
    GTOP_VK_IMAGE_VIEW_MVK,
    GTOP_VK_BUFFER_MVK,
    GTOP_VK_BUFFER_VIEW_MVK,

    // graphic resource count in decode
    GTOP_EGL_IMAGE_DECODE = 512,

    GTOP_GL_TEXTURE_DECODE,
    GTOP_GL_BUFFER_DECODE,

    GTOP_VK_MEMORY_DECODE = 640,
    GTOP_VK_IMAGE_DECODE,
    GTOP_VK_IMAGE_VIEW_DECODE,
    GTOP_VK_BUFFER_DECODE,
    GTOP_VK_BUFFER_VIEW_DECODE,

    GTOP_RESOURCE_NUM_MAX = 768,
};

typedef struct {
    int64_t size;
    int64_t createThreadId;
} GtopVkMemoryInfo;

typedef void (*PFN_gtopTraceGraphicResourceCreate)(int64_t threadId, int type, int graphicDomain, int64_t rsDomain, int64_t rsId, int64_t sz_cnt);
typedef void (*PFN_gtopTraceGraphicResourceDestroy)(int64_t threadId, int type, int graphicDomain, int64_t rsDomain, int64_t rsId, int64_t sz_cnt);

typedef void* (*PFN_glGetThreadMemoryInfo)(PFN_gtopTraceGraphicResourceCreate, PFN_gtopTraceGraphicResourceDestroy);
typedef void* (*PFN_vkGetThreadMemoryInfoMVK)(PFN_gtopTraceGraphicResourceCreate, PFN_gtopTraceGraphicResourceDestroy); 

#define GTOP_DATA_BUF_SIZE (1024 * 1024)
#define ANGLE_MEM_BUF_SIZE (16 * 512)
#define MVK_MEM_BUF_SIZE (16 * 512)

typedef struct ThreadGraphicInfo {
    int64_t guestTid;
    int64_t hostTid;
    std::string guestThreadName;
    std::string hostThreadName;
    std::string guestProcName;
    std::string hostProcName;

    int threadCount;
    int64_t gtopCount[GTOP_RESOURCE_NUM_MAX];
    std::set<int64_t> hostTidSet;

} ThreadGraphicInfo;

#if defined(_WIN32) || defined(__linux__)
TRACING_API bool initNvml();
TRACING_API void shutdownNvml();
TRACING_API bool getNvmlInitializedState();
#endif

TRACING_API int64_t getGpuFreeMem();
TRACING_API int64_t getCurrentHostTid();
TRACING_API void addThreadGraphicInfo(uint32_t guestTid, int64_t hostTid, std::string procName);
TRACING_API void eraseThreadGraphicInfo(int64_t threadId = 0);

TRACING_API void gtopTraceGraphicResourceCreate(int64_t threadId, int type, int graphicDomain, int64_t rsDomain, int64_t rsId, int64_t sz_cnt);
TRACING_API void gtopTraceGraphicResourceDestroy(int64_t threadId, int type, int graphicDomain, int64_t rsDomain, int64_t rsId, int64_t sz_cnt);

TRACING_API void registerGtopCallback();

TRACING_API void setGtopLevel(int level);
TRACING_API int getGtopLevel();

} // namespace base
} // namespace android

extern "C" {
    TRACING_API char* gtop_get_graphic_data(int thread, int qemu, int angle, int mvk, int decode);
}