//
//  sidecar_bridge_policy.hpp
//  FeatureUnlock.kext
//
//  Private exact 25F84 MacPro7,1 generic BridgeEncode policy research.
//

#ifndef sidecar_bridge_policy_hpp
#define sidecar_bridge_policy_hpp

#include <mach/memory_object_types.h>

namespace SidecarBridgePolicy {

void configure(bool requested, bool darwin25X86Eligible);
void startDiagnostics();

// Called only after Apple's original _cs_validate_page implementation.
// The caller supplies the already-resolved vnode path used by FeatureUnlock's
// existing shared-cache callback. This function performs only bounded,
// page-local comparisons, a two-byte write, verification/rollback, and
// lock-free state updates.
void handleValidatedPage(
    const char *vnodePath,
    memory_object_offset_t pageOffset,
    const void *pageData
);

} // namespace SidecarBridgePolicy

#endif /* sidecar_bridge_policy_hpp */
