#ifndef HHC_CHUNKING_DEBUG_TOOLS_INTERNAL_H
#define HHC_CHUNKING_DEBUG_TOOLS_INTERNAL_H

#include "deps/fossil/common/types.h"

#include "deps/fossil/memory/memory_types.h"

/**
 *  @brief memory arena for all chunking debug tools' requirements.
 *
 *  @internal
 *
 *  initialized once in @ref chunking_debug_init_internal().
 */
extern fsl_mem_arena memory_arena_chunk_debug_internal;

/**
 *  @return non-zero on failure and @ref *GAME_ERR is set accordingly.
 */
u32 chunk_gizmo_init_internal(fsl_len chunk_count);

void chunk_gizmo_free_internal(void);

#endif /* HHC_CHUNKING_DEBUG_TOOLS_INTERNAL_H */
