//
//  sidecar_bridge_policy.hpp
//  FeatureUnlock.kext
//
//  Private generic Darwin-25 MacPro7,1 BridgeEncode policy research.
//

#ifndef sidecar_bridge_policy_hpp
#define sidecar_bridge_policy_hpp

#include <mach/memory_object_types.h>
#include <sys/vnode.h>

namespace SidecarBridgePolicy {

void configure(
    bool requested,
    bool darwin25X86Eligible,
    bool exactMacPro71Identity
);
void observerInstalled(bool installed);
void startPreflight();
void startDiagnostics();

// Called only after Apple's original _cs_validate_page implementation.
// All cache, image, function, string, and value-flow analysis is completed by
// the deferred read-only preflight.  This callback performs only immutable
// vnode/page/offset checks, exact bounded comparisons, a two-byte write,
// verification/rollback, and lock-free state updates.
void handleValidatedPage(
    vnode_t vnode,
    memory_object_offset_t pageOffset,
    const void *pageData
);

} // namespace SidecarBridgePolicy

#endif /* sidecar_bridge_policy_hpp */
