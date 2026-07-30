//
//  kern_start.cpp
//  FeatureUnlock.kext
//
//  Copyright © 2020 osy86, DhinakG, 2021-2022 Mykola Grymalyuk. All rights reserved.
//

#include <Headers/plugin_start.hpp>
#include <Headers/kern_api.hpp>
#include <Headers/kern_user.hpp>
#include <Headers/kern_devinfo.hpp>
#include <stdatomic.h>
#include <kern/clock.h>
#include <kern/thread_call.h>
#include <mach/clock_types.h>
#include <sys/sysctl.h>
#include "kern_dyld_patch.hpp"
#include "kern_usr_patch.hpp"
#include "kern_model_info.hpp"

#define MODULE_SHORT "fu_fix"

// Original function pointers
static mach_vm_address_t orig_cs_validate {};

// Boot-arg configurations
bool allow_sidecar_ipad;
bool disable_sidecar_mac;
bool disable_nightshift;
bool force_universal_control;

// This opt-in is private to the native TCP Screen Mirroring route-selector
// diagnostic. It does not enable a codec, VideoProcessing, or Sidecar patch.
bool cdfx_screen_selector_requested;
bool cdfx_screen_selector_eligible;

// OS Feature Set
bool os_supports_nightshift_old;
bool os_supports_nightshift_new;
bool os_supports_sidecar;
bool os_supports_airplay_to_mac;
bool os_supports_airplay_to_mac_vmm_checks;
bool os_supports_universal_control;

// Host needs patches
bool host_needs_nightshift_patch;
bool host_needs_sidecar_patch;
bool host_needs_airplay_to_mac_patch;
bool host_needs_airplay_to_mac_vmm_patch;
bool host_needs_universal_control_patch;
bool host_needs_continuity_patch;
int  host_needs_vmm_patch;

// Model family detected
bool model_is_iMac_pre_2012;        // iMac7,1 - iMac12,x
bool model_is_iMac_2012;            // iMac13,x
bool model_is_iMac_2013;            // iMac14,x
bool model_is_iMac_2014;            // iMac15,1
bool model_is_iMac_2015_broadwell;  // iMac16,x
bool model_is_iMac_2015_2017;       // iMac17,x - iMac18,x

bool model_is_MacBook_pre_2015;     // MacBook4,1 - MacBook7,1
bool model_is_MacBook_2015;         // MacBook8,1

bool model_is_MacBookAir_pre_2012;  // MacBookAir2,1 - MacBookAir4,x
bool model_is_MacBookAir_2012;      // MacBookAir5,x
bool model_is_MacBookAir_2013;      // MacBookAir6,x
bool model_is_MacBookAir_2015;      // MacBookAir7,x

bool model_is_MacBookPro_pre_2012;  // MacBookPro4,1 - MacBookPro8,x
bool model_is_MacBookPro_2012;      // MacBookPro9,x - MacBookPro10,x
bool model_is_MacBookPro_2013;      // MacBookPro11,1 - 3
bool model_is_MacBookPro_2015;      // MacBookPro11,4 - 5 - MacBookPro12,1
bool model_is_MacBookPro_2016;      // MacBookPro13,x
bool model_is_MacBookPro_2017;      // MacBookPro14,x

bool model_is_Macmini_pre_2012;     // Macmini3,1 - Macmini5,x
bool model_is_Macmini_2012;         // Macmini6,x
bool model_is_Macmini_2014;         // Macmini7,x
bool model_is_Macmini_2018;         // Macmini8,x

bool model_is_MacPro_pre_2013;      // MacPro3,1 - MacPro5,x
bool model_is_MacPro_2010_2012;     // MacPro5,x
bool model_is_MacPro_2013;          // MacPro6,x

bool has_applied_nightshift_patch;
bool has_applied_airplay_to_mac_vmm_patch;
bool has_applied_iPad_sidecar_patch;
bool has_applied_continuity_patch;


// Misc variables
int number_of_loops = 0;
int total_allowed_loops = 0;

uint64_t start_time;
uint64_t current_time;

bool time_to_exit = false;

#pragma mark - Native TCP Screen Mirroring route selector

// AirPlaySender's screen-specific policy computes
// AVConferenceBasedMirroringAvailable and stores it for the common stream
// factory. T2 changes only the unique final true normalization into false, so
// Apple's unmodified factory selects APEndpointStreamScreenCreate. Direct
// constructor substitution is deliberately avoided because it would bypass
// Apple's branch-specific argument preparation and ownership.
//
// The target belongs to outgoing AirPlay Screen Mirroring. Sidecar does not
// use this selector and is intentionally excluded. Every runtime context is
// exact and the candidate fails closed on a missing, moved, duplicate, mixed,
// or already-replaced context.
static constexpr char cdfxScreenSelectorSharedCachePath[] =
    "/System/Volumes/Preboot/Cryptexes/OS/System/Library/dyld/"
    "dyld_shared_cache_x86_64h.02";
static constexpr char cdfxScreenSelectorTargetSubcache[] =
    "dyld_shared_cache_x86_64h.02";
static constexpr char cdfxScreenSelectorVersion[] = "1.2.0";
static constexpr char cdfxScreenSelectorScope[] =
    "outgoing-AirPlay-Screen-Mirroring-exact-multicontext-native-TCP-"
    "route-selector-only";
static constexpr size_t cdfxScreenSelectorResultOffset = 0x29;
static constexpr size_t cdfxScreenSelectorResultLength = 3;
static constexpr size_t cdfxScreenSelectorContextLength = 96;

static constexpr uint8_t cdfxScreenSelector25F71OriginalContext[] {
    0x84, 0xC0, 0x0F, 0x84, 0x87, 0x00, 0x00, 0x00,
    0xE8, 0xCD, 0x00, 0x09, 0x00, 0x84, 0xC0, 0x74,
    0x7E, 0x49, 0x8B, 0x7E, 0x28, 0x48, 0x8D, 0x05,
    0xEC, 0x00, 0x7F, 0x3A, 0x48, 0x8B, 0x30, 0x31,
    0xD2, 0xE8, 0x60, 0x00, 0x09, 0x00, 0x48, 0x85,
    0xC0, 0x0F, 0x95, 0xC0, 0xEB, 0x63, 0x8B, 0x05,
    0x2C, 0x21, 0x9A, 0x3C, 0x83, 0xF8, 0x32, 0x0F,
    0x8F, 0xA6, 0x00, 0x00, 0x00, 0x83, 0xF8, 0xFF,
    0x75, 0x15, 0x48, 0x8D, 0x3D, 0x17, 0x21, 0x9A,
    0x3C, 0xBE, 0x32, 0x00, 0x00, 0x02, 0xE8, 0xF1,
    0x14, 0x09, 0x00, 0x84, 0xC0, 0x74, 0x38, 0x48,
    0x8B, 0x7D, 0xD0, 0xE8, 0x03, 0x7D, 0x08, 0x00
};

static constexpr uint8_t cdfxScreenSelector25F71ReplacementContext[] {
    0x84, 0xC0, 0x0F, 0x84, 0x87, 0x00, 0x00, 0x00,
    0xE8, 0xCD, 0x00, 0x09, 0x00, 0x84, 0xC0, 0x74,
    0x7E, 0x49, 0x8B, 0x7E, 0x28, 0x48, 0x8D, 0x05,
    0xEC, 0x00, 0x7F, 0x3A, 0x48, 0x8B, 0x30, 0x31,
    0xD2, 0xE8, 0x60, 0x00, 0x09, 0x00, 0x48, 0x85,
    0xC0, 0xB0, 0x00, 0x90, 0xEB, 0x63, 0x8B, 0x05,
    0x2C, 0x21, 0x9A, 0x3C, 0x83, 0xF8, 0x32, 0x0F,
    0x8F, 0xA6, 0x00, 0x00, 0x00, 0x83, 0xF8, 0xFF,
    0x75, 0x15, 0x48, 0x8D, 0x3D, 0x17, 0x21, 0x9A,
    0x3C, 0xBE, 0x32, 0x00, 0x00, 0x02, 0xE8, 0xF1,
    0x14, 0x09, 0x00, 0x84, 0xC0, 0x74, 0x38, 0x48,
    0x8B, 0x7D, 0xD0, 0xE8, 0x03, 0x7D, 0x08, 0x00
};

static constexpr uint8_t cdfxScreenSelector25F84OriginalContext[] {
    0x84, 0xC0, 0x0F, 0x84, 0x87, 0x00, 0x00, 0x00,
    0xE8, 0xCD, 0x00, 0x09, 0x00, 0x84, 0xC0, 0x74,
    0x7E, 0x49, 0x8B, 0x7E, 0x28, 0x48, 0x8D, 0x05,
    0x5C, 0x01, 0x7F, 0x3A, 0x48, 0x8B, 0x30, 0x31,
    0xD2, 0xE8, 0x60, 0x00, 0x09, 0x00, 0x48, 0x85,
    0xC0, 0x0F, 0x95, 0xC0, 0xEB, 0x63, 0x8B, 0x05,
    0x2C, 0x61, 0x9A, 0x3C, 0x83, 0xF8, 0x32, 0x0F,
    0x8F, 0xA6, 0x00, 0x00, 0x00, 0x83, 0xF8, 0xFF,
    0x75, 0x15, 0x48, 0x8D, 0x3D, 0x17, 0x61, 0x9A,
    0x3C, 0xBE, 0x32, 0x00, 0x00, 0x02, 0xE8, 0xF1,
    0x14, 0x09, 0x00, 0x84, 0xC0, 0x74, 0x38, 0x48,
    0x8B, 0x7D, 0xD0, 0xE8, 0x03, 0x7D, 0x08, 0x00
};

static constexpr uint8_t cdfxScreenSelector25F84ReplacementContext[] {
    0x84, 0xC0, 0x0F, 0x84, 0x87, 0x00, 0x00, 0x00,
    0xE8, 0xCD, 0x00, 0x09, 0x00, 0x84, 0xC0, 0x74,
    0x7E, 0x49, 0x8B, 0x7E, 0x28, 0x48, 0x8D, 0x05,
    0x5C, 0x01, 0x7F, 0x3A, 0x48, 0x8B, 0x30, 0x31,
    0xD2, 0xE8, 0x60, 0x00, 0x09, 0x00, 0x48, 0x85,
    0xC0, 0xB0, 0x00, 0x90, 0xEB, 0x63, 0x8B, 0x05,
    0x2C, 0x61, 0x9A, 0x3C, 0x83, 0xF8, 0x32, 0x0F,
    0x8F, 0xA6, 0x00, 0x00, 0x00, 0x83, 0xF8, 0xFF,
    0x75, 0x15, 0x48, 0x8D, 0x3D, 0x17, 0x61, 0x9A,
    0x3C, 0xBE, 0x32, 0x00, 0x00, 0x02, 0xE8, 0xF1,
    0x14, 0x09, 0x00, 0x84, 0xC0, 0x74, 0x38, 0x48,
    0x8B, 0x7D, 0xD0, 0xE8, 0x03, 0x7D, 0x08, 0x00
};

static constexpr uint8_t cdfxScreenSelector25G72OriginalContext[] {
    0x84, 0xC0, 0x0F, 0x84, 0x87, 0x00, 0x00, 0x00,
    0xE8, 0x16, 0x0B, 0x09, 0x00, 0x84, 0xC0, 0x74,
    0x7E, 0x49, 0x8B, 0x7E, 0x28, 0x48, 0x8D, 0x05,
    0xE9, 0x47, 0x7D, 0x3A, 0x48, 0x8B, 0x30, 0x31,
    0xD2, 0xE8, 0xA9, 0x0A, 0x09, 0x00, 0x48, 0x85,
    0xC0, 0x0F, 0x95, 0xC0, 0xEB, 0x63, 0x8B, 0x05,
    0xC9, 0x01, 0x99, 0x3C, 0x83, 0xF8, 0x32, 0x0F,
    0x8F, 0xA6, 0x00, 0x00, 0x00, 0x83, 0xF8, 0xFF,
    0x75, 0x15, 0x48, 0x8D, 0x3D, 0xB4, 0x01, 0x99,
    0x3C, 0xBE, 0x32, 0x00, 0x00, 0x02, 0xE8, 0x3A,
    0x1F, 0x09, 0x00, 0x84, 0xC0, 0x74, 0x38, 0x48,
    0x8B, 0x7D, 0xD0, 0xE8, 0x4C, 0x87, 0x08, 0x00
};

static constexpr uint8_t cdfxScreenSelector25G72ReplacementContext[] {
    0x84, 0xC0, 0x0F, 0x84, 0x87, 0x00, 0x00, 0x00,
    0xE8, 0x16, 0x0B, 0x09, 0x00, 0x84, 0xC0, 0x74,
    0x7E, 0x49, 0x8B, 0x7E, 0x28, 0x48, 0x8D, 0x05,
    0xE9, 0x47, 0x7D, 0x3A, 0x48, 0x8B, 0x30, 0x31,
    0xD2, 0xE8, 0xA9, 0x0A, 0x09, 0x00, 0x48, 0x85,
    0xC0, 0xB0, 0x00, 0x90, 0xEB, 0x63, 0x8B, 0x05,
    0xC9, 0x01, 0x99, 0x3C, 0x83, 0xF8, 0x32, 0x0F,
    0x8F, 0xA6, 0x00, 0x00, 0x00, 0x83, 0xF8, 0xFF,
    0x75, 0x15, 0x48, 0x8D, 0x3D, 0xB4, 0x01, 0x99,
    0x3C, 0xBE, 0x32, 0x00, 0x00, 0x02, 0xE8, 0x3A,
    0x1F, 0x09, 0x00, 0x84, 0xC0, 0x74, 0x38, 0x48,
    0x8B, 0x7D, 0xD0, 0xE8, 0x4C, 0x87, 0x08, 0x00
};

enum class CdfxScreenSelectorContextIdentity : uint32_t {
    None = 0,
    Build25F71,
    Build25F84,
    Build25G72
};

struct CdfxScreenSelectorDescriptor {
    CdfxScreenSelectorContextIdentity identity;
    const char *diagnosticBuildLabel;
    const char *targetImageUUID;
    const char *targetVnode;
    const char *targetSubcache;
    memory_object_offset_t validationPageOffset;
    size_t contextPageOffset;
    size_t selectorPageOffset;
    size_t selectorContextOffset;
    size_t commonStorePageOffset;
    const uint8_t *originalContext;
    const uint8_t *replacementContext;
    size_t contextLength;
};

static constexpr CdfxScreenSelectorDescriptor
cdfxScreenSelectorDescriptors[] {
    {
        CdfxScreenSelectorContextIdentity::Build25F71,
        "25F71",
        "8DF5C224-1F77-334F-BF1E-B96F56953D24",
        cdfxScreenSelectorSharedCachePath,
        cdfxScreenSelectorTargetSubcache,
        0x6296000ULL,
        0xF50,
        0xF79,
        cdfxScreenSelectorResultOffset,
        0xFE7,
        cdfxScreenSelector25F71OriginalContext,
        cdfxScreenSelector25F71ReplacementContext,
        sizeof(cdfxScreenSelector25F71OriginalContext)
    },
    {
        CdfxScreenSelectorContextIdentity::Build25F84,
        "25F84",
        "8DF5C224-1F77-334F-BF1E-B96F56953D24",
        cdfxScreenSelectorSharedCachePath,
        cdfxScreenSelectorTargetSubcache,
        0x6296000ULL,
        0xF50,
        0xF79,
        cdfxScreenSelectorResultOffset,
        0xFE7,
        cdfxScreenSelector25F84OriginalContext,
        cdfxScreenSelector25F84ReplacementContext,
        sizeof(cdfxScreenSelector25F84OriginalContext)
    },
    {
        CdfxScreenSelectorContextIdentity::Build25G72,
        "25G72",
        "BBF6F620-20CE-306A-BABE-57D3102B6AE4",
        cdfxScreenSelectorSharedCachePath,
        cdfxScreenSelectorTargetSubcache,
        0x62B4000ULL,
        0xE53,
        0xE7C,
        cdfxScreenSelectorResultOffset,
        0xEEA,
        cdfxScreenSelector25G72OriginalContext,
        cdfxScreenSelector25G72ReplacementContext,
        sizeof(cdfxScreenSelector25G72OriginalContext)
    }
};

static constexpr size_t cdfxScreenSelectorDescriptorCount =
    sizeof(cdfxScreenSelectorDescriptors) /
        sizeof(cdfxScreenSelectorDescriptors[0]);

enum class CdfxScreenSelectorStage : uint32_t {
    Unrequested = 0,
    Eligible,
    TargetVnodeObserved,
    TargetPageObserved,
    ContextUnique,
    Applied,
    OriginalContextMissing,
    ContextAmbiguous,
    ReplacementAlreadyPresent,
    FailedClosed
};

enum class CdfxScreenSelectorFailReason : uint32_t {
    None = 0,
    UnsupportedArchitecture,
    UnsupportedOperatingSystem,
    NullPageData,
    DescriptorGeometryInvalid,
    DescriptorIdentityInvalid,
    OriginalContextMissing,
    DuplicateOriginalContext,
    DuplicateReplacementContext,
    MixedOriginalAndReplacement,
    OriginalContextMisplaced,
    ReplacementContextMisplaced,
    UnexpectedSelectorBytes,
    ReplacementAlreadyPresent,
    PostWriteVerificationFailed,
    UnexpectedMatchState
};

static constexpr uint32_t cdfxScreenSelectorStageMask = 0xFFU;
static constexpr uint32_t cdfxScreenSelectorReasonMask = 0xFFU;
static constexpr uint32_t cdfxScreenSelectorCountMask = 0x3U;
static constexpr uint32_t cdfxScreenSelectorIdentityMask = 0x3U;
static constexpr uint32_t cdfxScreenSelectorReasonShift = 8U;
static constexpr uint32_t cdfxScreenSelectorOriginalCountShift = 16U;
static constexpr uint32_t cdfxScreenSelectorReplacementCountShift = 18U;
static constexpr uint32_t cdfxScreenSelectorIdentityShift = 20U;
static constexpr uint32_t cdfxScreenSelectorMaxMatchCount = 2U;

static _Atomic(uint32_t) cdfxScreenSelectorStatus =
    ATOMIC_VAR_INIT(
        static_cast<uint32_t>(CdfxScreenSelectorStage::Unrequested)
    );
static _Atomic(uint32_t) cdfxScreenSelectorZeroPageMask =
    ATOMIC_VAR_INIT(0U);
static constexpr uint32_t cdfxScreenSelector25FPageZeroBit = 1U << 0;
static constexpr uint32_t cdfxScreenSelector25GPageZeroBit = 1U << 1;
static constexpr uint32_t cdfxScreenSelectorAllCandidatePagesZeroMask =
    cdfxScreenSelector25FPageZeroBit |
        cdfxScreenSelector25GPageZeroBit;
static_assert(
    ATOMIC_INT_LOCK_FREE == 2,
    "Screen selector diagnostics require lock-free 32-bit atomics"
);

static constexpr uint32_t cdfxScreenSelectorPublisherInitialDelaySeconds =
    2U;
static constexpr uint32_t cdfxScreenSelectorPublisherEarlyIntervalSeconds =
    5U;
static constexpr uint32_t cdfxScreenSelectorPublisherLongIntervalSeconds =
    60U;
static constexpr uint32_t cdfxScreenSelectorPublisherEarlyPasses = 180U;

static thread_call_t cdfxScreenSelectorPublisherCall {};
static uint32_t cdfxScreenSelectorPublisherPasses {};

static_assert(
    cdfxScreenSelectorDescriptorCount == 3,
    "Screen selector exact-context table must contain three records"
);

#define CDFX_VALIDATE_SCREEN_SELECTOR_CONTEXT(                         \
    original, replacement, contextPageOffset, selectorPageOffset,     \
    commonStorePageOffset)                                            \
    static_assert(                                                    \
        sizeof(original) == cdfxScreenSelectorContextLength,          \
        "Screen selector context must remain exactly 96 bytes"       \
    );                                                                \
    static_assert(                                                    \
        sizeof(replacement) == sizeof(original),                      \
        "Screen selector replacement must preserve context length"   \
    );                                                                \
    static_assert(                                                    \
        contextPageOffset + sizeof(original) <= PAGE_SIZE,            \
        "Screen selector context must remain within one page"        \
    );                                                                \
    static_assert(                                                    \
        selectorPageOffset ==                                        \
            contextPageOffset + cdfxScreenSelectorResultOffset,       \
        "Screen selector page coordinate must match the context"     \
    );                                                                \
    static_assert(                                                    \
        selectorPageOffset + cdfxScreenSelectorResultLength <=        \
            PAGE_SIZE,                                                \
        "Screen selector mutation must remain in the current page"   \
    );                                                                \
    static_assert(                                                    \
        contextPageOffset + sizeof(original) <=                       \
            commonStorePageOffset,                                   \
        "Screen selector context must precede the common store"      \
    );                                                                \
    static_assert(                                                    \
        original[cdfxScreenSelectorResultOffset] == 0x0F &&           \
        original[cdfxScreenSelectorResultOffset + 1] == 0x95 &&       \
        original[cdfxScreenSelectorResultOffset + 2] == 0xC0,         \
        "Screen selector original must remain setne al"              \
    );                                                                \
    static_assert(                                                    \
        replacement[cdfxScreenSelectorResultOffset] == 0xB0 &&        \
        replacement[cdfxScreenSelectorResultOffset + 1] == 0x00 &&    \
        replacement[cdfxScreenSelectorResultOffset + 2] == 0x90,      \
        "Screen selector replacement must remain mov al,0; nop"      \
    )

CDFX_VALIDATE_SCREEN_SELECTOR_CONTEXT(
    cdfxScreenSelector25F71OriginalContext,
    cdfxScreenSelector25F71ReplacementContext,
    0xF50,
    0xF79,
    0xFE7
);
CDFX_VALIDATE_SCREEN_SELECTOR_CONTEXT(
    cdfxScreenSelector25F84OriginalContext,
    cdfxScreenSelector25F84ReplacementContext,
    0xF50,
    0xF79,
    0xFE7
);
CDFX_VALIDATE_SCREEN_SELECTOR_CONTEXT(
    cdfxScreenSelector25G72OriginalContext,
    cdfxScreenSelector25G72ReplacementContext,
    0xE53,
    0xE7C,
    0xEEA
);

#undef CDFX_VALIDATE_SCREEN_SELECTOR_CONTEXT

static constexpr uint32_t cdfxBoundScreenSelectorMatchCount(size_t count) {
    return count < cdfxScreenSelectorMaxMatchCount ?
        static_cast<uint32_t>(count) :
        cdfxScreenSelectorMaxMatchCount;
}

static constexpr uint32_t cdfxPackScreenSelectorStatus(
    CdfxScreenSelectorStage stage,
    CdfxScreenSelectorFailReason reason =
        CdfxScreenSelectorFailReason::None,
    size_t originalMatches = 0,
    size_t replacementMatches = 0,
    CdfxScreenSelectorContextIdentity identity =
        CdfxScreenSelectorContextIdentity::None
) {
    return static_cast<uint32_t>(stage) |
        (static_cast<uint32_t>(reason) <<
            cdfxScreenSelectorReasonShift) |
        (cdfxBoundScreenSelectorMatchCount(originalMatches) <<
            cdfxScreenSelectorOriginalCountShift) |
        (cdfxBoundScreenSelectorMatchCount(replacementMatches) <<
            cdfxScreenSelectorReplacementCountShift) |
        ((static_cast<uint32_t>(identity) &
            cdfxScreenSelectorIdentityMask) <<
            cdfxScreenSelectorIdentityShift);
}

static constexpr CdfxScreenSelectorStage cdfxScreenSelectorStage(
    uint32_t packedStatus
) {
    return static_cast<CdfxScreenSelectorStage>(
        packedStatus & cdfxScreenSelectorStageMask
    );
}

static constexpr CdfxScreenSelectorFailReason
cdfxScreenSelectorFailReason(uint32_t packedStatus) {
    return static_cast<CdfxScreenSelectorFailReason>(
        (packedStatus >> cdfxScreenSelectorReasonShift) &
            cdfxScreenSelectorReasonMask
    );
}

static constexpr uint32_t cdfxScreenSelectorOriginalMatchCount(
    uint32_t packedStatus
) {
    return (
        packedStatus >> cdfxScreenSelectorOriginalCountShift
    ) & cdfxScreenSelectorCountMask;
}

static constexpr uint32_t cdfxScreenSelectorReplacementMatchCount(
    uint32_t packedStatus
) {
    return (
        packedStatus >> cdfxScreenSelectorReplacementCountShift
    ) & cdfxScreenSelectorCountMask;
}

static constexpr CdfxScreenSelectorContextIdentity
cdfxScreenSelectorContextIdentity(uint32_t packedStatus) {
    return static_cast<CdfxScreenSelectorContextIdentity>(
        (packedStatus >> cdfxScreenSelectorIdentityShift) &
            cdfxScreenSelectorIdentityMask
    );
}

static inline void cdfxAdvanceScreenSelectorStatus(
    CdfxScreenSelectorStage stage,
    CdfxScreenSelectorFailReason reason =
        CdfxScreenSelectorFailReason::None,
    size_t originalMatches = 0,
    size_t replacementMatches = 0,
    CdfxScreenSelectorContextIdentity identity =
        CdfxScreenSelectorContextIdentity::None
) {
    const uint32_t desired = cdfxPackScreenSelectorStatus(
        stage,
        reason,
        originalMatches,
        replacementMatches,
        identity
    );
    uint32_t current = atomic_load_explicit(
        &cdfxScreenSelectorStatus,
        memory_order_relaxed
    );

    while (
        static_cast<uint32_t>(stage) >
            static_cast<uint32_t>(cdfxScreenSelectorStage(current)) &&
        !atomic_compare_exchange_weak_explicit(
            &cdfxScreenSelectorStatus,
            &current,
            desired,
            memory_order_release,
            memory_order_relaxed
        )
    ) {}
}

static bool cdfxScreenSelectorStageIsFailure(
    CdfxScreenSelectorStage stage
) {
    return stage == CdfxScreenSelectorStage::OriginalContextMissing ||
        stage == CdfxScreenSelectorStage::ContextAmbiguous ||
        stage == CdfxScreenSelectorStage::ReplacementAlreadyPresent ||
        stage == CdfxScreenSelectorStage::FailedClosed;
}

static bool cdfxScreenSelectorStageIsTerminal(
    CdfxScreenSelectorStage stage
) {
    return stage == CdfxScreenSelectorStage::Unrequested ||
        stage == CdfxScreenSelectorStage::Applied ||
        cdfxScreenSelectorStageIsFailure(stage);
}

struct CdfxScreenSelectorMatchState {
    size_t originalMatches;
    size_t replacementMatches;
    size_t originalMatchOffset;
    size_t replacementMatchOffset;
};

static inline bool cdfxScreenSelectorDescriptorGeometryIsValid(
    const CdfxScreenSelectorDescriptor &descriptor
) {
    return descriptor.targetVnode != nullptr &&
        descriptor.targetSubcache != nullptr &&
        descriptor.targetImageUUID != nullptr &&
        descriptor.diagnosticBuildLabel != nullptr &&
        descriptor.originalContext != nullptr &&
        descriptor.replacementContext != nullptr &&
        descriptor.contextLength == cdfxScreenSelectorContextLength &&
        descriptor.contextPageOffset + descriptor.contextLength <= PAGE_SIZE &&
        descriptor.selectorContextOffset == cdfxScreenSelectorResultOffset &&
        descriptor.selectorPageOffset ==
            descriptor.contextPageOffset +
                descriptor.selectorContextOffset &&
        descriptor.selectorContextOffset +
            cdfxScreenSelectorResultLength <= descriptor.contextLength &&
        descriptor.selectorPageOffset +
            cdfxScreenSelectorResultLength <= PAGE_SIZE &&
        descriptor.contextPageOffset + descriptor.contextLength <=
            descriptor.commonStorePageOffset;
}

static inline bool cdfxScreenSelectorDescriptorIdentityIsValid(
    const CdfxScreenSelectorDescriptor &descriptor
) {
    if (strcmp(
            descriptor.targetVnode,
            cdfxScreenSelectorSharedCachePath
        ) != 0 ||
        strcmp(
            descriptor.targetSubcache,
            cdfxScreenSelectorTargetSubcache
        ) != 0) {
        return false;
    }

    switch (descriptor.identity) {
        case CdfxScreenSelectorContextIdentity::Build25F71:
            return strcmp(
                descriptor.targetImageUUID,
                "8DF5C224-1F77-334F-BF1E-B96F56953D24"
            ) == 0 &&
                strcmp(descriptor.diagnosticBuildLabel, "25F71") == 0;
        case CdfxScreenSelectorContextIdentity::Build25F84:
            return strcmp(
                descriptor.targetImageUUID,
                "8DF5C224-1F77-334F-BF1E-B96F56953D24"
            ) == 0 &&
                strcmp(descriptor.diagnosticBuildLabel, "25F84") == 0;
        case CdfxScreenSelectorContextIdentity::Build25G72:
            return strcmp(
                descriptor.targetImageUUID,
                "BBF6F620-20CE-306A-BABE-57D3102B6AE4"
            ) == 0 &&
                strcmp(descriptor.diagnosticBuildLabel, "25G72") == 0;
        case CdfxScreenSelectorContextIdentity::None:
            return false;
    }
    return false;
}

static inline void cdfxCountScreenSelectorMatches(
    const uint8_t *bytes,
    const CdfxScreenSelectorDescriptor &descriptor,
    CdfxScreenSelectorMatchState &matches
) {
    matches = {};
    const size_t lastContextOffset =
        PAGE_SIZE - descriptor.contextLength;
    for (size_t offset = 0; offset <= lastContextOffset; offset++) {
        if (memcmp(
            bytes + offset,
            descriptor.originalContext,
            descriptor.contextLength
        ) == 0) {
            matches.originalMatchOffset = offset;
            if (matches.originalMatches <
                    cdfxScreenSelectorMaxMatchCount) {
                matches.originalMatches++;
            }
        }

        if (memcmp(
            bytes + offset,
            descriptor.replacementContext,
            descriptor.contextLength
        ) == 0) {
            matches.replacementMatchOffset = offset;
            if (matches.replacementMatches <
                    cdfxScreenSelectorMaxMatchCount) {
                matches.replacementMatches++;
            }
        }
    }
}

static inline bool cdfxScreenSelectorExactSiteHasUnexpectedSelector(
    const uint8_t *bytes,
    const CdfxScreenSelectorDescriptor &descriptor
) {
    const uint8_t *candidate = bytes + descriptor.contextPageOffset;
    for (size_t index = 0; index < descriptor.contextLength; index++) {
        if (index >= descriptor.selectorContextOffset &&
            index < descriptor.selectorContextOffset +
                cdfxScreenSelectorResultLength) {
            continue;
        }
        if (candidate[index] != descriptor.originalContext[index]) {
            return false;
        }
    }

    const uint8_t *selector =
        candidate + descriptor.selectorContextOffset;
    const bool originalSelector =
        memcmp(
            selector,
            descriptor.originalContext +
                descriptor.selectorContextOffset,
            cdfxScreenSelectorResultLength
        ) == 0;
    const bool replacementSelector =
        memcmp(
            selector,
            descriptor.replacementContext +
                descriptor.selectorContextOffset,
            cdfxScreenSelectorResultLength
        ) == 0;
    return !originalSelector && !replacementSelector;
}

static constexpr uint32_t cdfxScreenSelectorZeroPageBit(
    memory_object_offset_t pageOffset
) {
    return pageOffset == 0x6296000ULL ?
        cdfxScreenSelector25FPageZeroBit :
        (pageOffset == 0x62B4000ULL ?
            cdfxScreenSelector25GPageZeroBit :
            0U);
}

static const CdfxScreenSelectorDescriptor *
cdfxScreenSelectorDescriptorForIdentity(
    CdfxScreenSelectorContextIdentity identity
) {
    for (size_t index = 0;
         index < cdfxScreenSelectorDescriptorCount;
         index++) {
        if (cdfxScreenSelectorDescriptors[index].identity == identity) {
            return &cdfxScreenSelectorDescriptors[index];
        }
    }
    return nullptr;
}

static inline void applyCdfxScreenSelector(
    const char *path,
    memory_object_offset_t pageOffset,
    const void *data
) {
    if (!cdfx_screen_selector_eligible || path == nullptr ||
        strcmp(path, cdfxScreenSelectorSharedCachePath) != 0) {
        return;
    }

    cdfxAdvanceScreenSelectorStatus(
        CdfxScreenSelectorStage::TargetVnodeObserved
    );

    bool pageHasApplicableDescriptor = false;
    for (size_t index = 0;
         index < cdfxScreenSelectorDescriptorCount;
         index++) {
        if (pageOffset ==
                cdfxScreenSelectorDescriptors[index].
                    validationPageOffset) {
            pageHasApplicableDescriptor = true;
            break;
        }
    }
    if (!pageHasApplicableDescriptor) {
        return;
    }

    cdfxAdvanceScreenSelectorStatus(
        CdfxScreenSelectorStage::TargetPageObserved
    );

    if (data == nullptr) {
        cdfxAdvanceScreenSelectorStatus(
            CdfxScreenSelectorStage::FailedClosed,
            CdfxScreenSelectorFailReason::NullPageData
        );
        return;
    }

    const uint32_t statusBeforeScan = atomic_load_explicit(
        &cdfxScreenSelectorStatus,
        memory_order_acquire
    );
    const CdfxScreenSelectorStage stageBeforeScan =
        cdfxScreenSelectorStage(statusBeforeScan);
    if (cdfxScreenSelectorStageIsFailure(stageBeforeScan)) {
        return;
    }
    const bool previouslyApplied =
        stageBeforeScan == CdfxScreenSelectorStage::Applied;

    const auto bytes = static_cast<const uint8_t *>(data);
    CdfxScreenSelectorMatchState
        matches[cdfxScreenSelectorDescriptorCount] {};
    bool applicable[cdfxScreenSelectorDescriptorCount] {};
    size_t totalOriginalMatches = 0;
    size_t totalReplacementMatches = 0;
    size_t selectedOriginalIndex = cdfxScreenSelectorDescriptorCount;
    size_t selectedReplacementIndex = cdfxScreenSelectorDescriptorCount;
    bool originalMisplaced = false;
    bool replacementMisplaced = false;
    bool unexpectedSelector = false;

    for (size_t index = 0;
         index < cdfxScreenSelectorDescriptorCount;
         index++) {
        const auto &descriptor = cdfxScreenSelectorDescriptors[index];
        if (descriptor.validationPageOffset != pageOffset) {
            continue;
        }
        applicable[index] = true;
        if (!cdfxScreenSelectorDescriptorGeometryIsValid(descriptor)) {
            cdfxAdvanceScreenSelectorStatus(
                CdfxScreenSelectorStage::FailedClosed,
                CdfxScreenSelectorFailReason::DescriptorGeometryInvalid
            );
            return;
        }
        if (!cdfxScreenSelectorDescriptorIdentityIsValid(descriptor)) {
            cdfxAdvanceScreenSelectorStatus(
                CdfxScreenSelectorStage::FailedClosed,
                CdfxScreenSelectorFailReason::DescriptorIdentityInvalid
            );
            return;
        }

        cdfxCountScreenSelectorMatches(bytes, descriptor, matches[index]);
        totalOriginalMatches += matches[index].originalMatches;
        totalReplacementMatches += matches[index].replacementMatches;
        if (matches[index].originalMatches != 0) {
            selectedOriginalIndex = index;
        }
        if (matches[index].replacementMatches != 0) {
            selectedReplacementIndex = index;
        }
        originalMisplaced = originalMisplaced ||
            (matches[index].originalMatches == 1 &&
                matches[index].originalMatchOffset !=
                    descriptor.contextPageOffset);
        replacementMisplaced = replacementMisplaced ||
            (matches[index].replacementMatches == 1 &&
                matches[index].replacementMatchOffset !=
                    descriptor.contextPageOffset);
        unexpectedSelector = unexpectedSelector ||
            cdfxScreenSelectorExactSiteHasUnexpectedSelector(
                bytes,
                descriptor
            );
    }

    const bool ambiguous =
        totalOriginalMatches > 1 ||
        totalReplacementMatches > 1 ||
        (totalOriginalMatches != 0 &&
            totalReplacementMatches != 0) ||
        originalMisplaced ||
        replacementMisplaced;
    if (ambiguous) {
        CdfxScreenSelectorFailReason reason =
            CdfxScreenSelectorFailReason::UnexpectedMatchState;
        if (totalOriginalMatches > 1) {
            reason =
                CdfxScreenSelectorFailReason::DuplicateOriginalContext;
        } else if (totalReplacementMatches > 1) {
            reason =
                CdfxScreenSelectorFailReason::DuplicateReplacementContext;
        } else if (
            totalOriginalMatches != 0 &&
                totalReplacementMatches != 0
        ) {
            reason =
                CdfxScreenSelectorFailReason::MixedOriginalAndReplacement;
        } else if (originalMisplaced) {
            reason =
                CdfxScreenSelectorFailReason::OriginalContextMisplaced;
        } else if (replacementMisplaced) {
            reason =
                CdfxScreenSelectorFailReason::ReplacementContextMisplaced;
        }

        cdfxAdvanceScreenSelectorStatus(
            previouslyApplied ?
                CdfxScreenSelectorStage::FailedClosed :
                CdfxScreenSelectorStage::ContextAmbiguous,
            reason,
            totalOriginalMatches,
            totalReplacementMatches
        );
        return;
    }

    if (totalOriginalMatches == 0 &&
        totalReplacementMatches == 1) {
        const auto &descriptor =
            cdfxScreenSelectorDescriptors[selectedReplacementIndex];
        if (!previouslyApplied) {
            cdfxAdvanceScreenSelectorStatus(
                CdfxScreenSelectorStage::ReplacementAlreadyPresent,
                CdfxScreenSelectorFailReason::
                    ReplacementAlreadyPresent,
                totalOriginalMatches,
                totalReplacementMatches,
                descriptor.identity
            );
        }
        return;
    }

    if (totalOriginalMatches == 0 &&
        totalReplacementMatches == 0) {
        if (unexpectedSelector) {
            cdfxAdvanceScreenSelectorStatus(
                CdfxScreenSelectorStage::FailedClosed,
                CdfxScreenSelectorFailReason::UnexpectedSelectorBytes
            );
            return;
        }

        const uint32_t zeroPageBit =
            cdfxScreenSelectorZeroPageBit(pageOffset);
        const uint32_t zeroPageMask =
            atomic_fetch_or_explicit(
                &cdfxScreenSelectorZeroPageMask,
                zeroPageBit,
                memory_order_acq_rel
            ) | zeroPageBit;
        if ((zeroPageMask &
                cdfxScreenSelectorAllCandidatePagesZeroMask) ==
                cdfxScreenSelectorAllCandidatePagesZeroMask) {
            cdfxAdvanceScreenSelectorStatus(
                previouslyApplied ?
                    CdfxScreenSelectorStage::FailedClosed :
                    CdfxScreenSelectorStage::OriginalContextMissing,
                CdfxScreenSelectorFailReason::OriginalContextMissing
            );
        }
        return;
    }

    if (totalOriginalMatches != 1 ||
        totalReplacementMatches != 0 ||
        selectedOriginalIndex >= cdfxScreenSelectorDescriptorCount) {
        cdfxAdvanceScreenSelectorStatus(
            CdfxScreenSelectorStage::FailedClosed,
            CdfxScreenSelectorFailReason::UnexpectedMatchState,
            totalOriginalMatches,
            totalReplacementMatches
        );
        return;
    }

    const auto &selectedDescriptor =
        cdfxScreenSelectorDescriptors[selectedOriginalIndex];
    const auto &selectedMatches = matches[selectedOriginalIndex];
    if (selectedMatches.originalMatches != 1 ||
        selectedMatches.originalMatchOffset !=
            selectedDescriptor.contextPageOffset ||
        memcmp(
            bytes + selectedDescriptor.selectorPageOffset,
            selectedDescriptor.originalContext +
                selectedDescriptor.selectorContextOffset,
            cdfxScreenSelectorResultLength
        ) != 0) {
        cdfxAdvanceScreenSelectorStatus(
            CdfxScreenSelectorStage::FailedClosed,
            CdfxScreenSelectorFailReason::UnexpectedSelectorBytes,
            totalOriginalMatches,
            totalReplacementMatches,
            selectedDescriptor.identity
        );
        return;
    }

    cdfxAdvanceScreenSelectorStatus(
        CdfxScreenSelectorStage::ContextUnique,
        CdfxScreenSelectorFailReason::None,
        totalOriginalMatches,
        totalReplacementMatches,
        selectedDescriptor.identity
    );

    auto mutableBytes = const_cast<uint8_t *>(bytes);
    for (size_t index = 0;
         index < cdfxScreenSelectorResultLength;
         index++) {
        mutableBytes[
            selectedDescriptor.selectorPageOffset + index
        ] = selectedDescriptor.replacementContext[
            selectedDescriptor.selectorContextOffset + index
        ];
    }

    bool postWriteVerified = true;
    for (size_t index = 0;
         index < cdfxScreenSelectorDescriptorCount;
         index++) {
        if (!applicable[index]) {
            continue;
        }
        CdfxScreenSelectorMatchState postWriteMatches {};
        cdfxCountScreenSelectorMatches(
            bytes,
            cdfxScreenSelectorDescriptors[index],
            postWriteMatches
        );
        if (index == selectedOriginalIndex) {
            postWriteVerified = postWriteVerified &&
                postWriteMatches.originalMatches == 0 &&
                postWriteMatches.replacementMatches == 1 &&
                postWriteMatches.replacementMatchOffset ==
                    selectedDescriptor.contextPageOffset;
        } else {
            postWriteVerified = postWriteVerified &&
                postWriteMatches.originalMatches == 0 &&
                postWriteMatches.replacementMatches == 0;
        }
    }

    if (!postWriteVerified) {
        for (size_t index = 0;
             index < cdfxScreenSelectorResultLength;
             index++) {
            mutableBytes[
                selectedDescriptor.selectorPageOffset + index
            ] = selectedDescriptor.originalContext[
                selectedDescriptor.selectorContextOffset + index
            ];
        }
        cdfxAdvanceScreenSelectorStatus(
            CdfxScreenSelectorStage::FailedClosed,
            CdfxScreenSelectorFailReason::PostWriteVerificationFailed,
            totalOriginalMatches,
            totalReplacementMatches,
            selectedDescriptor.identity
        );
        return;
    }

    cdfxAdvanceScreenSelectorStatus(
        CdfxScreenSelectorStage::Applied,
        CdfxScreenSelectorFailReason::None,
        totalOriginalMatches,
        totalReplacementMatches,
        selectedDescriptor.identity
    );
}

static const char *cdfxScreenSelectorStageName(
    CdfxScreenSelectorStage stage
) {
    switch (stage) {
        case CdfxScreenSelectorStage::Unrequested:
            return "screen-selector-unrequested";
        case CdfxScreenSelectorStage::Eligible:
            return "screen-selector-eligible";
        case CdfxScreenSelectorStage::TargetVnodeObserved:
            return "screen-selector-target-vnode-observed";
        case CdfxScreenSelectorStage::TargetPageObserved:
            return "screen-selector-target-page-observed";
        case CdfxScreenSelectorStage::ContextUnique:
            return "screen-selector-context-unique";
        case CdfxScreenSelectorStage::Applied:
            return "screen-selector-applied";
        case CdfxScreenSelectorStage::OriginalContextMissing:
            return "screen-selector-original-context-missing";
        case CdfxScreenSelectorStage::ContextAmbiguous:
            return "screen-selector-context-ambiguous";
        case CdfxScreenSelectorStage::ReplacementAlreadyPresent:
            return "screen-selector-replacement-already-present";
        case CdfxScreenSelectorStage::FailedClosed:
            return "screen-selector-failed-closed";
    }

    return "screen-selector-invalid";
}

static const char *cdfxScreenSelectorFailReasonName(
    CdfxScreenSelectorFailReason reason
) {
    switch (reason) {
        case CdfxScreenSelectorFailReason::None:
            return "none";
        case CdfxScreenSelectorFailReason::UnsupportedArchitecture:
            return "unsupported-architecture";
        case CdfxScreenSelectorFailReason::UnsupportedOperatingSystem:
            return "unsupported-operating-system";
        case CdfxScreenSelectorFailReason::NullPageData:
            return "null-page-data";
        case CdfxScreenSelectorFailReason::DescriptorGeometryInvalid:
            return "descriptor-geometry-invalid";
        case CdfxScreenSelectorFailReason::DescriptorIdentityInvalid:
            return "descriptor-identity-invalid";
        case CdfxScreenSelectorFailReason::OriginalContextMissing:
            return "original-context-missing";
        case CdfxScreenSelectorFailReason::DuplicateOriginalContext:
            return "duplicate-original-context";
        case CdfxScreenSelectorFailReason::DuplicateReplacementContext:
            return "duplicate-replacement-context";
        case CdfxScreenSelectorFailReason::MixedOriginalAndReplacement:
            return "mixed-original-and-replacement";
        case CdfxScreenSelectorFailReason::OriginalContextMisplaced:
            return "original-context-misplaced";
        case CdfxScreenSelectorFailReason::ReplacementContextMisplaced:
            return "replacement-context-misplaced";
        case CdfxScreenSelectorFailReason::UnexpectedSelectorBytes:
            return "unexpected-selector-bytes";
        case CdfxScreenSelectorFailReason::ReplacementAlreadyPresent:
            return "replacement-already-present";
        case CdfxScreenSelectorFailReason::PostWriteVerificationFailed:
            return "post-write-verification-failed";
        case CdfxScreenSelectorFailReason::UnexpectedMatchState:
            return "unexpected-match-state";
    }

    return "invalid-fail-closed-reason";
}

static const char *cdfxScreenSelectorTerminalStageName(
    CdfxScreenSelectorStage stage
) {
    if (cdfxScreenSelectorStageIsFailure(stage)) {
        return "screen-selector-failed-closed";
    }
    if (stage == CdfxScreenSelectorStage::Applied) {
        return "screen-selector-applied";
    }
    if (stage == CdfxScreenSelectorStage::Unrequested) {
        return "screen-selector-unrequested";
    }
    return "screen-selector-nonterminal";
}

static const char *cdfxScreenSelectorContextIdentityName(
    CdfxScreenSelectorContextIdentity identity
) {
    const auto *descriptor =
        cdfxScreenSelectorDescriptorForIdentity(identity);
    return descriptor != nullptr ?
        descriptor->diagnosticBuildLabel :
        "exact-context-not-selected";
}

static bool publishCdfxScreenSelectorStatus(
    PRODUCT_NAME *service,
    uint32_t packedStatus,
    const char *publisherState,
    uint32_t publisherPass
) {
    if (service == nullptr)
        return false;

    const CdfxScreenSelectorStage stage =
        cdfxScreenSelectorStage(packedStatus);
    const CdfxScreenSelectorFailReason reason =
        cdfxScreenSelectorFailReason(packedStatus);
    const CdfxScreenSelectorContextIdentity identity =
        cdfxScreenSelectorContextIdentity(packedStatus);
    const auto *selectedDescriptor =
        cdfxScreenSelectorDescriptorForIdentity(identity);
    bool published = true;
    published = service->setProperty(
        "CDFXScreenSelectorCandidateVersion",
        cdfxScreenSelectorVersion
    ) && published;
    published = service->setProperty(
        "CDFXScreenSelectorScope",
        cdfxScreenSelectorScope
    ) && published;
    published = service->setProperty(
        "CDFXScreenSelectorRequested",
        cdfx_screen_selector_requested
    ) && published;
    published = service->setProperty(
        "CDFXScreenSelectorEligible",
        cdfx_screen_selector_eligible
    ) && published;
    published = service->setProperty(
        "CDFXScreenSelectorTargetImageUUID",
        selectedDescriptor != nullptr ?
            selectedDescriptor->targetImageUUID :
            "exact-context-not-selected"
    ) && published;
    published = service->setProperty(
        "CDFXScreenSelectorTargetSubcache",
        cdfxScreenSelectorTargetSubcache
    ) && published;
    published = service->setProperty(
        "CDFXScreenSelectorTargetPage",
        static_cast<unsigned long long>(
            selectedDescriptor != nullptr ?
                selectedDescriptor->validationPageOffset :
                0ULL
        ),
        64
    ) && published;
    published = service->setProperty(
        "CDFXScreenSelectorSupportedContextCount",
        static_cast<unsigned long long>(
            cdfxScreenSelectorDescriptorCount
        ),
        32
    ) && published;
    published = service->setProperty(
        "CDFXScreenSelectorSelectedContext",
        cdfxScreenSelectorContextIdentityName(identity)
    ) && published;
    published = service->setProperty(
        "CDFXScreenSelectorSelectedContextPageOffset",
        static_cast<unsigned long long>(
            selectedDescriptor != nullptr ?
                selectedDescriptor->contextPageOffset :
                0ULL
        ),
        64
    ) && published;
    published = service->setProperty(
        "CDFXScreenSelectorSelectedSelectorPageOffset",
        static_cast<unsigned long long>(
            selectedDescriptor != nullptr ?
                selectedDescriptor->selectorPageOffset :
                0ULL
        ),
        64
    ) && published;
    published = service->setProperty(
        "CDFXScreenSelectorStage",
        cdfxScreenSelectorStageName(stage)
    ) && published;
    published = service->setProperty(
        "CDFXScreenSelectorTerminalStage",
        cdfxScreenSelectorTerminalStageName(stage)
    ) && published;
    published = service->setProperty(
        "CDFXScreenSelectorFailClosedReason",
        cdfxScreenSelectorFailReasonName(reason)
    ) && published;
    published = service->setProperty(
        "CDFXScreenSelectorOriginalMatchCount",
        static_cast<unsigned long long>(
            cdfxScreenSelectorOriginalMatchCount(packedStatus)
        ),
        32
    ) && published;
    published = service->setProperty(
        "CDFXScreenSelectorReplacementMatchCount",
        static_cast<unsigned long long>(
            cdfxScreenSelectorReplacementMatchCount(packedStatus)
        ),
        32
    ) && published;
    published = service->setProperty(
        "CDFXScreenSelectorApplied",
        stage == CdfxScreenSelectorStage::Applied
    ) && published;
    published = service->setProperty(
        "CDFXScreenSelectorPostWriteVerified",
        stage == CdfxScreenSelectorStage::Applied
    ) && published;
    published = service->setProperty(
        "CDFXScreenSelectorPublisherState",
        publisherState
    ) && published;
    published = service->setProperty(
        "CDFXScreenSelectorPublisherPass",
        static_cast<unsigned long long>(publisherPass),
        32
    ) && published;
    published = service->setProperty(
        "CDFXScreenSelectorPublisherExpired",
        false
    ) && published;
    return published;
}

static void scheduleCdfxScreenSelectorPublisher(
    thread_call_t call,
    uint32_t delaySeconds
) {
    uint64_t deadline {};
    clock_interval_to_deadline(
        delaySeconds,
        static_cast<uint32_t>(NSEC_PER_SEC),
        &deadline
    );
    thread_call_enter_delayed(call, deadline);
}

static void cdfxScreenSelectorPublisher(
    thread_call_param_t,
    thread_call_param_t
) {
    thread_call_t call = cdfxScreenSelectorPublisherCall;
    if (call == nullptr)
        return;

    if (cdfxScreenSelectorPublisherPasses != UINT32_MAX)
        cdfxScreenSelectorPublisherPasses++;

    const uint32_t packedStatus = atomic_load_explicit(
        &cdfxScreenSelectorStatus,
        memory_order_acquire
    );
    const CdfxScreenSelectorStage stage =
        cdfxScreenSelectorStage(packedStatus);
    const bool terminal = cdfxScreenSelectorStageIsTerminal(stage);
    const char *publisherState =
        terminal ?
            "terminal-state-published" :
            (cdfxScreenSelectorPublisherPasses <
                    cdfxScreenSelectorPublisherEarlyPasses ?
                "early-observation" :
                "long-lived-monitoring");

    bool currentStatusPublished = false;
    PRODUCT_NAME *service = ADDPR(selfInstance);
    if (service != nullptr) {
        const IOOptionBits serviceState = service->getState();
        if ((serviceState & kIOServiceInactiveState) == 0 &&
            publishCdfxScreenSelectorStatus(
                service,
                packedStatus,
                publisherState,
                cdfxScreenSelectorPublisherPasses
            )) {
            currentStatusPublished = true;
        }
    }

    if (terminal && currentStatusPublished) {
        cdfxScreenSelectorPublisherCall = nullptr;
        thread_call_free(call);
        return;
    }

    const uint32_t nextInterval =
        cdfxScreenSelectorPublisherPasses <
                cdfxScreenSelectorPublisherEarlyPasses ?
            cdfxScreenSelectorPublisherEarlyIntervalSeconds :
            cdfxScreenSelectorPublisherLongIntervalSeconds;
    scheduleCdfxScreenSelectorPublisher(call, nextInterval);
}

static void startCdfxScreenSelectorPublisher() {
    cdfxScreenSelectorPublisherCall = thread_call_allocate(
        cdfxScreenSelectorPublisher,
        nullptr
    );
    if (cdfxScreenSelectorPublisherCall != nullptr) {
        scheduleCdfxScreenSelectorPublisher(
            cdfxScreenSelectorPublisherCall,
            cdfxScreenSelectorPublisherInitialDelaySeconds
        );
    }
}

#pragma mark - Kernel patching code

template <size_t findSize, size_t findMaskSize, size_t replaceSize, size_t replaceMaskSize>
static inline bool searchAndPatchWithMask(const void *haystack, size_t haystackSize, const char *path, const uint8_t (&needle)[findSize], const uint8_t (&findMask)[findMaskSize], const uint8_t (&patch)[replaceSize], const uint8_t (&patchMask)[replaceMaskSize], const char *name, bool is_dyld) {
    if (KernelPatcher::findAndReplaceWithMask(const_cast<void *>(haystack), haystackSize, needle, findSize, findMask, findMaskSize, patch, replaceSize, patchMask, replaceMaskSize, 0, 0)) {
        DBGLOG(MODULE_SHORT, "found function %s to patch at %s!", name, path);
        if (is_dyld) {
            number_of_loops++;
            DBGLOG(MODULE_SHORT, "number of loops: %d", number_of_loops);
            if (number_of_loops == total_allowed_loops) {
                DBGLOG(MODULE_SHORT, "Reached maximum loops (%d), no more dyld patching", total_allowed_loops);
            }
        }
        return true;
    }
    return false;
}

template <size_t findSize, size_t replaceSize>
static inline bool searchAndPatch(const void *haystack, size_t haystackSize, const char *path, const uint8_t (&needle)[findSize], const uint8_t (&patch)[replaceSize], const char *name, bool is_dyld) {
    if (UNLIKELY(KernelPatcher::findAndReplace(const_cast<void *>(haystack), haystackSize, needle, findSize, patch, replaceSize))) {
        DBGLOG(MODULE_SHORT, "found function %s to patch at %s!", name, path);
        if (is_dyld) {
            number_of_loops++;
            DBGLOG(MODULE_SHORT, "number of loops: %d", number_of_loops);
            if (number_of_loops == total_allowed_loops) {
                DBGLOG(MODULE_SHORT, "Reached maximum loops (%d), no more dyld patching", total_allowed_loops);
            }
        }
        return true;
    }
    return false;
}

static inline bool check_time_elapsed() {
    current_time = mach_absolute_time();
    uint64_t elapsed_time = current_time - start_time;
    uint64_t elapsed_time_ms = elapsed_time / 1000000;
    // Check if 5 minutes have elapsed
    if (elapsed_time_ms > 300000) {
        DBGLOG(MODULE_SHORT, "Time elapsed since start: %llu ms, exiting", elapsed_time_ms);
        time_to_exit = true;
        return true;
    }
    return false;
}

#pragma mark - Patched functions

// pre Big Sur
static boolean_t patched_cs_validate_range(vnode_t vp, memory_object_t pager, memory_object_offset_t offset, const void *data, vm_size_t size, unsigned *result) {
    char path[PATH_MAX];
    int pathlen = PATH_MAX;
    boolean_t res = FunctionCast(patched_cs_validate_range, orig_cs_validate)(vp, pager, offset, data, size, result);
    // If patch was successful, exit early
    bool patch_result = false;

    if (res && vn_getpath(vp, path, &pathlen) == 0 && UserPatcher::matchSharedCachePath(path)) {
        if (number_of_loops >= total_allowed_loops) {
            return res;
        }
        if (!disable_nightshift && host_needs_nightshift_patch && !has_applied_nightshift_patch) {
            if (os_supports_nightshift_new) {
                patch_result = searchAndPatch(data, size, path, kNightShiftOriginal, kNightShiftPatched, "NightShift", true);
                if (patch_result) {
                    has_applied_nightshift_patch = true;
                    return res;
                }
            } else if (os_supports_nightshift_old) {
                patch_result = searchAndPatch(data, size, path, kNightShiftLegacyOriginal, kNightShiftLegacyPatched, "NightShift Legacy", true);
                if (patch_result) {
                    has_applied_nightshift_patch = true;
                    return res;
                }
            }
        }

        if (!disable_sidecar_mac && os_supports_sidecar) {
            if (host_needs_sidecar_patch) {
                if (model_is_MacBookPro_2012 || model_is_MacBookPro_2013 || model_is_MacBookPro_2015) {
                    patch_result = searchAndPatch(data, size, path, kSideCarAirPlayMacBookProOriginal, kSideCarAirPlayMacBookProPatched, "Sidecar (MacBookPro)", true);
                    if (patch_result) {
                        return res;
                    }
                } else if (model_is_MacBookAir_2012 || model_is_MacBookAir_2013 || model_is_MacBookAir_2015 || model_is_MacBook_2015) {
                    patch_result = searchAndPatch(data, size, path, kSideCarAirPlayMacBookOriginal, kSideCarAirPlayMacBookPatched, "Sidecar (MacBook/MacBookAir)", true);
                    if (patch_result) {
                        return res;
                    }
                } else if (model_is_iMac_2012 || model_is_iMac_2013 || model_is_iMac_2014 || model_is_iMac_2015_broadwell) {
                    patch_result = searchAndPatch(data, size, path, kSideCarAirPlayiMacOriginal, kSideCarAirPlayiMacPatched, "Sidecar (iMac)", true);
                    if (patch_result) {
                        return res;
                    }
                } else if (model_is_Macmini_2012 || model_is_Macmini_2014 || model_is_MacPro_2013 || model_is_MacPro_2010_2012) {
                    patch_result = searchAndPatch(data, size, path, kSideCarAirPlayStandaloneDesktopOriginal, kSideCarAirPlayStandaloneDesktopPatched, "Sidecar (Macmini/MacPro)", true);
                    if (patch_result) {
                        return res;
                    }
                }
            }
        }
        if (allow_sidecar_ipad && os_supports_sidecar && !has_applied_iPad_sidecar_patch) {
            patch_result = searchAndPatch(data, size, path, kSidecariPadModelOriginal, kSidecariPadModelPatched, "Sidecar (iPad)", true);
            if (patch_result) {
                has_applied_iPad_sidecar_patch = true;
                return res;
            }
        }
    }
    return res;
}

// For Big Sur and newer
static void patched_cs_validate_page(vnode_t vp, memory_object_t pager, memory_object_offset_t page_offset, const void *data, int *validated_p, int *tainted_p, int *nx_p) {
    char path[PATH_MAX];
    int pathlen = PATH_MAX;
    FunctionCast(patched_cs_validate_page, orig_cs_validate)(vp, pager, page_offset, data, validated_p, tainted_p, nx_p);

    // If patch was successful, exit early
    bool patch_result = false;
    bool patch_result_tmp = false;

    if (vn_getpath(vp, path, &pathlen) == 0) {
        // dyld_shared_cache patching
        if (UserPatcher::matchSharedCachePath(path)) {
            // Apple's validator has already run with its original arguments.
            // This bounded callback work performs only exact page matching,
            // the three-byte T2 normalization, and lock-free state updates.
            applyCdfxScreenSelector(path, page_offset, data);

            // If we've already patched everything we can, exit early
            if (number_of_loops >= total_allowed_loops) {
                return;
            }

            /*
            Check if too much time has passed since start
            We know the dyld patching should finish within 5 minutes, otherwise our patches
            are likely between pages and will never apply (ie. wasted loops)
            */
            if (time_to_exit) {
                return;
            } else if (check_time_elapsed()) {
                return;
            }
            
            // Continuity Camera patch
            if (!has_applied_continuity_patch && host_needs_continuity_patch) {
                patch_result = searchAndPatchWithMask(data, PAGE_SIZE, path, kContinuityCameraOriginal, kContinuityCameraOriginalMask, kContinuityCameraPatched, kContinuityCameraPatchedMask, "Continuity Camera", true);
                if (patch_result) {
                    has_applied_continuity_patch = true;
                    return;
                }
            }

            // Night Shift patch
            if (!disable_nightshift && os_supports_nightshift_new) {
                if (host_needs_nightshift_patch && !has_applied_nightshift_patch) {
                    patch_result = searchAndPatch(data, PAGE_SIZE, path, kNightShiftOriginal, kNightShiftPatched, "NightShift", true);
                    if (patch_result) {
                        has_applied_nightshift_patch = true;
                        return;
                    }
                }
            }

            // Sidecar, AirPlay and Universal Control patches
            if (!disable_sidecar_mac && (os_supports_sidecar || os_supports_airplay_to_mac || os_supports_universal_control || os_supports_airplay_to_mac_vmm_checks)) {
                if (host_needs_airplay_to_mac_patch || host_needs_sidecar_patch || host_needs_universal_control_patch || host_needs_vmm_patch) {
                    /* Note: VMM check may be inside the same page as the model check, thus don't return early
                             when patch has been applied.
                    */

                    // Sidecar and AirPlay model checks
                    if (model_is_MacBookPro_2012) {
                        patch_result_tmp = searchAndPatch(data, PAGE_SIZE, path, kSideCarAirPlayMacBookPro2012Original, kSideCarAirPlayMacBookPro2012Patched, "Sidecar/AirPlay (MacBook Pro 2012)", true);
                        if (patch_result_tmp) {
                            patch_result = true;
                        }
                    } else if (model_is_MacBookPro_2013 || model_is_MacBookPro_2015) {
                        patch_result_tmp = searchAndPatch(data, PAGE_SIZE, path, kSideCarAirPlayMacBookPro2013_2015Original, kSideCarAirPlayMacBookPro2013_2015Patched, "Sidecar/AirPlay (MacBook Pro 2013 - 2015)", true);
                        if (patch_result_tmp) {
                            patch_result = true;
                        }
                    } else if (model_is_MacBook_2015 || model_is_MacBookAir_2012) {
                        patch_result_tmp = searchAndPatch(data, PAGE_SIZE, path, kSideCarAirPlayMacBookMacBookAir2012Original, kSideCarAirPlayMacBooMacBookAir2012Patched, "Sidecar/AirPlay (MacBook 2015/MacBook Air 2012)", true);
                        if (patch_result_tmp) {
                            patch_result = true;
                        }
                    } else if (model_is_MacBookAir_2013 || model_is_MacBookAir_2015) {
                        patch_result_tmp = searchAndPatch(data, PAGE_SIZE, path, kSideCarAirPlayMacBookAir2013_2015Original, kSideCarAirPlayMacBookAir2013_2015Patched, "Sidecar/AirPlay (MacBook Air 2013 - 2015)", true);
                        if (patch_result_tmp) {
                            patch_result = true;
                        }
                    } else if (model_is_iMac_2012 || model_is_iMac_2013 || model_is_iMac_2014 || model_is_iMac_2015_broadwell) {
                        if (model_is_iMac_2012) {
                            patch_result_tmp = searchAndPatch(data, PAGE_SIZE, path, kSideCarAirPlayiMacAlternative2012Original, kSideCarAirPlayiMacAlternative2012Patched, "Sidecar/AirPlay (iMac 2012)", true);
                            if (patch_result_tmp) {
                                patch_result = true;
                            }
                        } else if (model_is_iMac_2013) {
                            patch_result_tmp = searchAndPatch(data, PAGE_SIZE, path, kSideCarAirPlayiMacAlternative2013Original, kSideCarAirPlayiMacAlternative2013Patched, "Sidecar/AirPlay (iMac 2013)", true);
                            if (patch_result_tmp) {
                                patch_result = true;
                            }
                        } else if (model_is_iMac_2014 || model_is_iMac_2015_broadwell) {
                            patch_result_tmp = searchAndPatch(data, PAGE_SIZE, path, kSideCarAirPlayiMacAlternative2014Original, kSideCarAirPlayiMacAlternative2014Patched, "Sidecar/AirPlay (iMac 2014)", true);
                            if (patch_result_tmp) {
                                patch_result = true;
                            }
                        }
                    } else if (model_is_Macmini_2012 || model_is_Macmini_2014) {
                        patch_result_tmp = searchAndPatch(data, PAGE_SIZE, path, kSideCarAirPlayMacminiOriginal, kSideCarAirPlayMacminiPatched, "Sidecar/AirPlay (Mac mini 2012 - 2014)", true);
                        if (patch_result_tmp) {
                            patch_result = true;
                        }
                    } else if (model_is_MacPro_2013 || model_is_MacPro_2010_2012) {
                        patch_result_tmp = searchAndPatch(data, PAGE_SIZE, path, kSideCarAirPlayMacProOriginal, kSideCarAirPlayMacProPatched, "Sidecar/AirPlay (Mac Pro 2010 - 2013)", true);
                        if (patch_result_tmp) {
                            patch_result = true;
                        }
                    }
                    else if (os_supports_airplay_to_mac && (model_is_MacBookPro_2016 || model_is_MacBookPro_2017 || model_is_iMac_2015_2017 || model_is_Macmini_2018)) {
                        patch_result_tmp = searchAndPatch(data, PAGE_SIZE, path, kMacModelAirplayExtendedOriginal, kMacModelAirplayExtendedPatched, "AirPlay to Mac (Extended)", true);
                        if (patch_result_tmp) {
                            patch_result = true;
                        }
                    }

                    // AirPlay to Mac VMM check
                    if (os_supports_airplay_to_mac_vmm_checks && !has_applied_airplay_to_mac_vmm_patch) {
                        if (host_needs_vmm_patch) {
                            patch_result_tmp = searchAndPatch(data, PAGE_SIZE, path, kAirPlayVmmOriginal, kAirPlayVmmPatched, "AirPlay to Mac (VMM)", true);
                            if (patch_result_tmp) {
                                has_applied_airplay_to_mac_vmm_patch = true;
                                patch_result = true;
                            }
                        }
                    }
                }
                // Sidecar iPad check
                if (allow_sidecar_ipad && !has_applied_iPad_sidecar_patch) {
                    patch_result = searchAndPatch(data, PAGE_SIZE, path, kSidecariPadModelOriginal, kSidecariPadModelPatched, "Sidecar (iPad)", true);
                    if (patch_result) {
                        has_applied_iPad_sidecar_patch = true;
                    }
                }

                if (patch_result) {
                    return;
                }
            }
        }
        // Individual binary patching
        else {
            // Universal Control.app patch
            if (!disable_sidecar_mac && os_supports_universal_control && host_needs_universal_control_patch) {
                if (UNLIKELY(strcmp(path, universalControlPath) == 0)) {
                    patch_result = searchAndPatch(data, PAGE_SIZE, path, kUniversalControlFind, kUniversalControlReplace, "Universal Control (app)", false);
                    if (patch_result) {
                        return;
                    }
                }
            }
            if (!disable_sidecar_mac && host_needs_airplay_to_mac_vmm_patch) {
                if (UNLIKELY(strcmp(path, controlCenterPath) == 0)) {
                    patch_result = searchAndPatch(data, PAGE_SIZE, path, kGenericVmmOriginal, kGenericVmmPatched, "Control Center (app)", false);
                    if (patch_result) {
                        return;
                    }
                }
            }
        }
    }
}

#pragma mark - Detect Model

static void detectMachineProperties() {
    // Detect Hypervisor
    size_t vmm_present_size = sizeof(host_needs_vmm_patch);
    if (sysctlbyname("kern.hv_vmm_present", &host_needs_vmm_patch, &vmm_present_size, NULL, 0) == 0) {
        if (host_needs_vmm_patch == 1) {
            DBGLOG(MODULE_SHORT, "Detected VMM system");
        }
    }

    // Detect model
    // Function will return once a match is found
    auto deviceInfo = BaseDeviceInfo::get();
    SYSLOG(MODULE_SHORT, "Host model detected: %s", deviceInfo.modelIdentifier);

    // Sometimes the model can have garbage on the end, so partial matches are used
    // ex. MacBookPro13,1DvcPtsupre
    if (strstr(deviceInfo.modelIdentifier, "Book", sizeof("Book")-1)) {
        if (strstr(deviceInfo.modelIdentifier, "Pro", sizeof("Pro")-1)) {
            // MacBook Pro
            for (size_t i = 0; i < arrsize(macbookpro_legacy_models); i++) {
                if (strncmp(deviceInfo.modelIdentifier, macbookpro_legacy_models[i], strlen(macbookpro_legacy_models[i])) == 0) {
                    model_is_MacBookPro_pre_2012 = true;
                    DBGLOG(MODULE_SHORT, "Detected legacy MacBookPro model");
                    return;
                }
            }
            for (size_t i = 0; i < arrsize(macbookpro_2012_models); i++) {
                if (strncmp(deviceInfo.modelIdentifier, macbookpro_2012_models[i], strlen(macbookpro_2012_models[i])) == 0) {
                    model_is_MacBookPro_2012 = true;
                    DBGLOG(MODULE_SHORT, "Detected MacBookPro 2012 model");
                    return;
                }
            }
            for (size_t i = 0; i < arrsize(macbookpro_2013_models); i++) {
                if (strncmp(deviceInfo.modelIdentifier, macbookpro_2013_models[i], strlen(macbookpro_2013_models[i])) == 0) {
                    model_is_MacBookPro_2013 = true;
                    DBGLOG(MODULE_SHORT, "Detected MacBookPro 2013 model");
                    return;
                }
            }
            for (size_t i = 0; i < arrsize(macbookpro_2015_models); i++) {
                if (strncmp(deviceInfo.modelIdentifier, macbookpro_2015_models[i], strlen(macbookpro_2015_models[i])) == 0) {
                    model_is_MacBookPro_2015 = true;
                    DBGLOG(MODULE_SHORT, "Detected MacBookPro 2015 model");
                    return;
                }
            }
            for (size_t i = 0; i < arrsize(macbookpro_2016_models); i++) {
                if (strncmp(deviceInfo.modelIdentifier, macbookpro_2016_models[i], strlen(macbookpro_2016_models[i])) == 0) {
                    model_is_MacBookPro_2016 = true;
                    DBGLOG(MODULE_SHORT, "Detected MacBookPro 2016 model");
                    return;
                }
            }
            for (size_t i = 0; i < arrsize(macbookpro_2017_models); i++) {
                if (strncmp(deviceInfo.modelIdentifier, macbookpro_2017_models[i], strlen(macbookpro_2017_models[i])) == 0) {
                    model_is_MacBookPro_2017 = true;
                    DBGLOG(MODULE_SHORT, "Detected MacBookPro 2017 model");
                    return;
                }
            }
        // MacBook Air
        } else if (strstr(deviceInfo.modelIdentifier, "Air", sizeof("Air")-1)) {
            for (size_t i = 0; i < arrsize(macbookair_legacy_models); i++) {
                if (strncmp(deviceInfo.modelIdentifier, macbookair_legacy_models[i], strlen(macbookair_legacy_models[i])) == 0) {
                    model_is_MacBookAir_pre_2012 = true;
                    DBGLOG(MODULE_SHORT, "Detected legacy MacBookAir model");
                    return;
                }
            }
            for (size_t i = 0; i < arrsize(macbookair_2012_models); i++) {
                if (strncmp(deviceInfo.modelIdentifier, macbookair_2012_models[i], strlen(macbookair_2012_models[i])) == 0) {
                    model_is_MacBookAir_2012 = true;
                    DBGLOG(MODULE_SHORT, "Detected MacBookAir 2012 model");
                    return;
                }
            }
            for (size_t i = 0; i < arrsize(macbookair_2013_models); i++) {
                if (strncmp(deviceInfo.modelIdentifier, macbookair_2013_models[i], strlen(macbookair_2013_models[i])) == 0) {
                    model_is_MacBookAir_2013 = true;
                    DBGLOG(MODULE_SHORT, "Detected MacBookAir 2013 model");
                    return;
                }
            }
            for (size_t i = 0; i < arrsize(macbookair_2015_models); i++) {
                if (strncmp(deviceInfo.modelIdentifier, macbookair_2015_models[i], strlen(macbookair_2015_models[i])) == 0) {
                    model_is_MacBookAir_2015 = true;
                    DBGLOG(MODULE_SHORT, "Detected MacBookAir 2015 model");
                    return;
                }
            }
        } else {
            // MacBook
            for (size_t i = 0; i < arrsize(macbook_legacy_models); i++) {
                if (strncmp(deviceInfo.modelIdentifier, macbook_legacy_models[i], strlen(macbook_legacy_models[i])) == 0) {
                    model_is_MacBook_pre_2015 = true;
                    DBGLOG(MODULE_SHORT, "Detected legacy MacBook model");
                    return;
                }
            }
            for (size_t i = 0; i < arrsize(macbook_modern_models); i++) {
                if (strncmp(deviceInfo.modelIdentifier, macbook_modern_models[i], strlen(macbook_modern_models[i])) == 0) {
                    model_is_MacBook_2015 = true;
                    DBGLOG(MODULE_SHORT, "Detected MacBook 2015 model");
                    return;
                }
            }
        }
    } else if (strstr(deviceInfo.modelIdentifier, "mini", sizeof("mini")-1)) {
        // Mac mini
        for (size_t i = 0; i < arrsize(macmini_legacy_models); i++) {
            if (strncmp(deviceInfo.modelIdentifier, macmini_legacy_models[i], strlen(macmini_legacy_models[i])) == 0) {
                model_is_Macmini_pre_2012 = true;
                DBGLOG(MODULE_SHORT, "Detected legacy Mac mini model");
                return;
            }
        }
        for (size_t i = 0; i < arrsize(macmini_2012_models); i++) {
            if (strncmp(deviceInfo.modelIdentifier, macmini_2012_models[i], strlen(macmini_2012_models[i])) == 0) {
                model_is_Macmini_2012 = true;
                DBGLOG(MODULE_SHORT, "Detected Mac mini 2012 model");
                return;
            }
        }
        for (size_t i = 0; i < arrsize(macmini_2014_models); i++) {
            if (strncmp(deviceInfo.modelIdentifier, macmini_2014_models[i], strlen(macmini_2014_models[i])) == 0) {
                model_is_Macmini_2014 = true;
                DBGLOG(MODULE_SHORT, "Detected Mac mini 2014 model");
                return;
            }
        }
        for (size_t i = 0; i < arrsize(macmini_2018_models); i++) {
            if (strncmp(deviceInfo.modelIdentifier, macmini_2018_models[i], strlen(macmini_2018_models[i])) == 0) {
                model_is_Macmini_2018 = true;
                DBGLOG(MODULE_SHORT, "Detected Mac mini 2018 model");
                return;
            }
        }

    } else if (strstr(deviceInfo.modelIdentifier, "Pro", sizeof("Pro")-1)) {
        // Mac Pro
        for (size_t i = 0; i < arrsize(macpro_legacy_models); i++) {
            if (strncmp(deviceInfo.modelIdentifier, macpro_legacy_models[i], strlen(macpro_legacy_models[i])) == 0) {
                model_is_MacPro_pre_2013 = true;
                DBGLOG(MODULE_SHORT, "Detected legacy Mac Pro model");
                for (size_t i = 0; i < arrsize(macpro_2010_2012_models); i++) {
                    if (strncmp(deviceInfo.modelIdentifier, macpro_2010_2012_models[i], strlen(macpro_2010_2012_models[i])) == 0) {
                        model_is_MacPro_2010_2012 = true;
                        DBGLOG(MODULE_SHORT, "Detected Mac Pro 2010-2012 model");
                        return;
                    }
                }
                return;
            }
        }
        for (size_t i = 0; i < arrsize(macpro_2013_models); i++) {
            if (strncmp(deviceInfo.modelIdentifier, macpro_2013_models[i], strlen(macpro_2013_models[i])) == 0) {
                model_is_MacPro_2013 = true;
                DBGLOG(MODULE_SHORT, "Detected Mac Pro 2013 model");
                return;
            }
        }
    } else if (strstr(deviceInfo.modelIdentifier, "iMac", sizeof("iMac")-1)) {
        // iMac
        for (size_t i = 0; i < arrsize(imac_legacy_models); i++) {
            if (strncmp(deviceInfo.modelIdentifier, imac_legacy_models[i], strlen(imac_legacy_models[i])) == 0) {
                model_is_iMac_pre_2012 = true;
                DBGLOG(MODULE_SHORT, "Detected legacy iMac model");
                return;
            }
        }
        for (size_t i = 0; i < arrsize(imac_2012_models); i++) {
            if (strncmp(deviceInfo.modelIdentifier, imac_2012_models[i], strlen(imac_2012_models[i])) == 0) {
                model_is_iMac_2012 = true;
                DBGLOG(MODULE_SHORT, "Detected iMac 2012 model");
                return;
            }
        }
        for (size_t i = 0; i < arrsize(imac_2013_models); i++) {
            if (strncmp(deviceInfo.modelIdentifier, imac_2013_models[i], strlen(imac_2013_models[i])) == 0) {
                model_is_iMac_2013 = true;
                DBGLOG(MODULE_SHORT, "Detected iMac 2013 model");
                return;
            }
        }
        for (size_t i = 0; i < arrsize(imac_2014_models); i++) {
            if (strncmp(deviceInfo.modelIdentifier, imac_2014_models[i], strlen(imac_2014_models[i])) == 0) {
                model_is_iMac_2014 = true;
                DBGLOG(MODULE_SHORT, "Detected iMac 2014 model");
                return;
            }
        }
        for (size_t i = 0; i < arrsize(imac_2015_broadwell_models); i++) {
            if (strncmp(deviceInfo.modelIdentifier, imac_2015_broadwell_models[i], strlen(imac_2015_broadwell_models[i])) == 0) {
                model_is_iMac_2015_broadwell = true;
                DBGLOG(MODULE_SHORT, "Detected iMac 2015 Broadwell model");
                return;
            }
        }
        for (size_t i = 0; i < arrsize(imac_2015_2017_models); i++) {
            if (strncmp(deviceInfo.modelIdentifier, imac_2015_2017_models[i], strlen(imac_2015_2017_models[i])) == 0) {
                model_is_iMac_2015_2017 = true;
                DBGLOG(MODULE_SHORT, "Detected iMac 2015-2017 model");
                return;
            }
        }
    } else {
        // Unsupported model
        DBGLOG(MODULE_SHORT, "Model is non-standard, assuming no SMBIOS patching is required");
        return;
    }
    DBGLOG(MODULE_SHORT, "Model appears to not require SMBIOS patching, assuming native");
}

#pragma mark - Detect Supported Patch sets

static void detectSupportedPatchSets() {
    // Find all supported patch sets

    // NightShift
    if ((getKernelVersion() == KernelVersion::HighSierra && getKernelMinorVersion() >= 2) || getKernelVersion() >= KernelVersion::Mojave) {
        DBGLOG(MODULE_SHORT, "OS implements Modern NightShift blacklist");
        os_supports_nightshift_new = true;
    } else if (getKernelVersion() == KernelVersion::Sierra && getKernelMinorVersion() >= 5) {
        DBGLOG(MODULE_SHORT, "OS implements Legacy NightShift blacklist");
        os_supports_nightshift_old = true;
    }
    // Sidecar
    if (getKernelVersion() >= KernelVersion::Catalina) {
        DBGLOG(MODULE_SHORT, "OS implements Sidecar blacklist");
        os_supports_sidecar = true;
    }
    // AirPlay and Universal Control
    if (getKernelVersion() >= KernelVersion::Monterey) {
        DBGLOG(MODULE_SHORT, "OS implements AirPlay to Mac blacklist");
        os_supports_airplay_to_mac = true;
        if (getKernelVersion() >= KernelVersion::Ventura) {
            // Apple added kern.hv_vmm_present checks in Ventura, in addition to their normal model checks...
            DBGLOG(MODULE_SHORT, "OS implements AirPlay to Mac VMM blacklist");
            os_supports_airplay_to_mac_vmm_checks = true;
        }
        if ((getKernelVersion() == KernelVersion::Monterey && getKernelMinorVersion() >= 4) || getKernelVersion() >= KernelVersion::Ventura) {
            DBGLOG(MODULE_SHORT, "OS implements Universal Control blacklist");
            os_supports_universal_control = true;
        }
    }

    // Determine if we need to patch the SMBIOS
    if (!disable_nightshift && (os_supports_nightshift_old || os_supports_nightshift_new)) {
        if (model_is_iMac_pre_2012 || model_is_MacPro_pre_2013 || model_is_Macmini_pre_2012 || model_is_MacBook_pre_2015 || model_is_MacBookAir_pre_2012 || model_is_MacBookPro_pre_2012) {
            DBGLOG(MODULE_SHORT, "Model requires NightShift patch");
            host_needs_nightshift_patch = true;
        }
    }
    if (!disable_sidecar_mac && (os_supports_sidecar || os_supports_airplay_to_mac || os_supports_universal_control)) {
        // Sidecar (iPad specific)
        if (allow_sidecar_ipad) {
            DBGLOG(MODULE_SHORT, "Model requested Sidecar iPad patch");
        }

        // Sidecar and AirPlay to Mac
        if (// Ivy Bridge to Broadwell (including MacPro5,1)
            model_is_iMac_2012 || model_is_iMac_2013 || model_is_iMac_2014 || model_is_iMac_2015_broadwell || \
            model_is_MacPro_2010_2012 || model_is_MacPro_2013 || model_is_Macmini_2012 || model_is_Macmini_2014 || \
            model_is_MacBook_2015 || model_is_MacBookAir_2012 || model_is_MacBookAir_2013 || model_is_MacBookAir_2015 || \
            model_is_MacBookPro_2012 || model_is_MacBookPro_2013 || model_is_MacBookPro_2015
        ) {
            DBGLOG(MODULE_SHORT, "Model requires Sidecar patch");
            host_needs_sidecar_patch = true;
            if (os_supports_airplay_to_mac) {
                DBGLOG(MODULE_SHORT, "Model requires AirPlay patch");
                host_needs_airplay_to_mac_patch = true;
            }
        }
        // AirPlay to Mac extended
        else if (model_is_MacBookPro_2016 || model_is_MacBookPro_2017 || model_is_iMac_2015_2017 || model_is_Macmini_2018) {
            DBGLOG(MODULE_SHORT, "Model requires AirPlay extended patch");
            host_needs_airplay_to_mac_patch = true;
        }
        if (host_needs_vmm_patch && os_supports_airplay_to_mac_vmm_checks) {
            DBGLOG(MODULE_SHORT, "Model requires AirPlay VMM patch");
            host_needs_airplay_to_mac_vmm_patch = true;
        }

        // Universal Control
        if (
            // Pre-Skylake models native to Monterey
            model_is_iMac_2015_broadwell || model_is_MacPro_2013 || model_is_Macmini_2014 || model_is_MacBook_2015 || model_is_MacBookAir_2015 || model_is_MacBookPro_2015
        ) {
            DBGLOG(MODULE_SHORT, "Model requires Universal Control patch");
            host_needs_universal_control_patch = true;
        }
        else if (force_universal_control) {
            DBGLOG(MODULE_SHORT, "Model requested Universal Control patch");
            host_needs_universal_control_patch = true;
        }
        
        // Continuity Camera
        if (getKernelVersion() >= KernelVersion::Ventura && BaseDeviceInfo::get().cpuGeneration < CPUInfo::CpuGeneration::KabyLake) {
            DBGLOG(MODULE_SHORT, "Model requires Continuity Camera patch");
            host_needs_continuity_patch = true;
        }
    }

}

static void detectNumberOfPatches() {
    // Detects Number of patches applied in dyld
    if ((os_supports_nightshift_new || os_supports_nightshift_old) && !disable_nightshift) {
        if (host_needs_nightshift_patch) {
            total_allowed_loops++;
        }
    }

    if (os_supports_sidecar) {
        if (!disable_sidecar_mac) {
            // Sidecar Models
            if (host_needs_sidecar_patch) {
                total_allowed_loops++;
            }
            if (os_supports_airplay_to_mac) {
                // AirPlay to Mac Models
                if (host_needs_airplay_to_mac_patch) {
                    total_allowed_loops++;
                }
                if (os_supports_universal_control && host_needs_universal_control_patch) {
                    total_allowed_loops++;
                }
                if (os_supports_airplay_to_mac_vmm_checks && host_needs_airplay_to_mac_vmm_patch) {
                    total_allowed_loops++;
                }
            }
        }
        if (allow_sidecar_ipad) {
            total_allowed_loops++;
        }
    }
    if (host_needs_continuity_patch) {
        total_allowed_loops++;
    }
    DBGLOG(MODULE_SHORT, "Total allowed loops: %d", total_allowed_loops);
}

#pragma mark - Boot Arguments

static void detectBootArgs() {
    allow_sidecar_ipad      = checkKernelArgument("-allow_sidecar_ipad");
    disable_sidecar_mac     = checkKernelArgument("-disable_sidecar_mac");
    disable_nightshift      = checkKernelArgument("-disable_nightshift");
    force_universal_control = checkKernelArgument("-force_uni_control");
    cdfx_screen_selector_requested =
        checkKernelArgument("-cdfxscreen");

    if (!cdfx_screen_selector_requested) {
        return;
    }

#if defined(__x86_64__)
    if (getKernelVersion() != KernelVersion::Tahoe) {
        cdfxAdvanceScreenSelectorStatus(
            CdfxScreenSelectorStage::FailedClosed,
            CdfxScreenSelectorFailReason::UnsupportedOperatingSystem
        );
        return;
    }

    cdfx_screen_selector_eligible = true;
    cdfxAdvanceScreenSelectorStatus(
        CdfxScreenSelectorStage::Eligible
    );
#else
    cdfxAdvanceScreenSelectorStatus(
        CdfxScreenSelectorStage::FailedClosed,
        CdfxScreenSelectorFailReason::UnsupportedArchitecture
    );
#endif
}

#pragma mark - Patches on start/stop

static void pluginStart() {
    DBGLOG(MODULE_SHORT, "start");
    start_time = mach_absolute_time();
    detectBootArgs();
    detectMachineProperties();
    detectSupportedPatchSets();
    detectNumberOfPatches();
    lilu.onPatcherLoadForce([](void *user, KernelPatcher &patcher) {
        KernelPatcher::RouteRequest csRoute =
            getKernelVersion() >= KernelVersion::BigSur ?
            KernelPatcher::RouteRequest("_cs_validate_page", patched_cs_validate_page, orig_cs_validate) :
            KernelPatcher::RouteRequest("_cs_validate_range", patched_cs_validate_range, orig_cs_validate);
        if (!patcher.routeMultipleLong(KernelPatcher::KernelID, &csRoute, 1))
            SYSLOG(MODULE_SHORT, "failed to route cs validation pages");
    });
    startCdfxScreenSelectorPublisher();
}

// Boot args.
static const char *bootargOff[] {
    "-caroff"
};
static const char *bootargDebug[] {
    "-cardbg"
};
static const char *bootargBeta[] {
    "-carbeta"
};

// Plugin configuration.
PluginConfiguration ADDPR(config) {
    xStringify(PRODUCT_NAME),
    parseModuleVersion(xStringify(MODULE_VERSION)),
    LiluAPI::AllowNormal,
    bootargOff,
    arrsize(bootargOff),
    bootargDebug,
    arrsize(bootargDebug),
    bootargBeta,
    arrsize(bootargBeta),
    KernelVersion::Sierra,
    KernelVersion::Tahoe,
    pluginStart
};
