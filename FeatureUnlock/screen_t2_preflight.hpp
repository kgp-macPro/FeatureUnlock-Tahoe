//
//  screen_t2_preflight.hpp
//  FeatureUnlock.kext
//
//  Private Darwin-25 and Darwin-27 x86_64 Screen T2 preflight authorization.
//

#ifndef screen_t2_preflight_hpp
#define screen_t2_preflight_hpp

#include <mach/memory_object_types.h>
#include <sys/vnode.h>

namespace ScreenT2Preflight {

void configure(bool requested, bool darwin25Eligible, bool darwin27Eligible);
void observerInstalled(bool installed);
void startPreflight();
void startDiagnostics();

// Called only after Apple's original _cs_validate_page implementation.
void handleValidatedPage(
    vnode_t vnode,
    memory_object_offset_t pageOffset,
    const void *pageData
);

} // namespace ScreenT2Preflight

#endif /* screen_t2_preflight_hpp */
