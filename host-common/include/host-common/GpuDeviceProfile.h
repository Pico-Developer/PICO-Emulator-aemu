// Copyright (C) 2026 ByteDance Ltd.
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//      http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#pragma once

#include <cstdint>
#include <string>

namespace android::emulation {

// Identity fields returned to guest applications. This intentionally excludes
// GLES API version strings and Vulkan UUIDs, which remain tied to the
// implementation that actually backs the emulator.
struct GpuDeviceProfile {
    bool enabled = false;

    std::string glVendor;
    std::string glRenderer;

    // These flags distinguish an absent profile value from a configured value
    // whose numeric representation happens to be zero.
    bool hasVkVendorId = false;
    uint32_t vkVendorId = 0;
    bool hasVkDeviceId = false;
    uint32_t vkDeviceId = 0;
    std::string vkDeviceName;

    std::string vkDriverName;
};

}  // namespace android::emulation
