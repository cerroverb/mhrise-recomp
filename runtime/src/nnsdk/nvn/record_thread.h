#pragma once
// The vkCmd* calls of the executor's command buffer on a second thread (record_thread.cpp)

#include "nnsdk/nvn/vk.h"

namespace nvn::record_thread {

// After volk has loaded the driver's functions: puts the queueing versions in their place
void install();
// The two the context loads by name (vk.cpp)
PFN_vkCmdDrawIndexedIndirectCountKHR draw_indexed_indirect_count(PFN_vkCmdDrawIndexedIndirectCountKHR real);
PFN_vkCmdDrawIndirectCountKHR draw_indirect_count(PFN_vkCmdDrawIndirectCountKHR real);

// From here the vkCmd* calls on cmd are queued, until end(), which returns once the driver has had them all
void begin(VkCommandBuffer cmd);
void end();

}  // namespace nvn::record_thread
