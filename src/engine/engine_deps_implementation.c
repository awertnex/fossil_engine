/**
 *  Copyright 2026 Lily Awertnex
 *
 *  Licensed under the Apache License, Version 2.0 (the "License");
 *  you may not use this file except in compliance with the License.
 *  You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 *  Unless required by applicable law or agreed to in writing, software
 *  distributed under the License is distributed on an "AS IS" BASIS,
 *  WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *  See the License for the specific language governing permissions and
 *  limitations under the License.
 */

/**
 *  @file engine_deps_implementation.c
 *
 *  @brief including engine's external dependencies in their own file.
 */

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wpedantic"
#   define STB_IMAGE_IMPLEMENTATION
#   include "../external/stb_image.h"
#   define STB_IMAGE_WRITE_IMPLEMENTATION
#   include "../external/stb_image_write.h"
#   define STB_TRUETYPE_IMPLEMENTATION
#   include "../external/stb_truetype.h"
#pragma GCC diagnostic pop /* ignored "-Wpedantic" */
