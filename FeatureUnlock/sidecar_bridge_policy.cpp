//
//  sidecar_bridge_policy.cpp
//  FeatureUnlock.kext
//
//  Exact, fail-closed 25F84 VideoProcessing research mutation. This is a
//  shared platform-policy experiment and is not intrinsically Sidecar-only.
//  It must not be enabled on genuine Apple MacPro7,1 hardware.
//

#include "sidecar_bridge_policy.hpp"

#include <IOKit/IORegistryEntry.h>
#include <libkern/c++/OSBoolean.h>
#include <libkern/c++/OSNumber.h>
#include <libkern/c++/OSString.h>
#include <kern/clock.h>
#include <kern/thread_call.h>
#include <mach/clock_types.h>
#include <stdint.h>
#include <stdatomic.h>
#include <string.h>

namespace SidecarBridgePolicy {
namespace {

static constexpr char kVersion[] = "2.2.0";
static constexpr char kSharedCachePath[] =
    "/System/Volumes/Preboot/Cryptexes/OS/System/Library/dyld/"
    "dyld_shared_cache_x86_64h.01";
static constexpr char kTargetImageUuid[] =
    "66734A51-84D2-33A7-81A7-234A6EB364F2";
static constexpr char kTargetSubcache[] = "dyld_shared_cache_x86_64h.01";
static constexpr char kScope[] =
    "MacPro7,1-Hackintosh-generic-BridgeEncode-policy-research;"
    "not-Sidecar-only;do-not-enable-on-genuine-MacPro7,1";
static constexpr char kResearchStatus[] =
    "MacPro7,1-local-H.264-sender-path-experiment;"
    "unresolved-receiver-boundary;not-a-Sidecar-fix";
static constexpr char kTargetFunction[] =
    "VideoProcessing-common-board-policy-helper-image-offset-0x2C24D";
static constexpr char kTargetBoard[] = "Mac-27AD2F918AE68F61";
static constexpr char kSemantics[] =
    "neutralize-only-MacPro7,1-immediate-true-branch;"
    "fall-through-to-native-BridgeEncode-policy";
static constexpr char kConsumers[] =
    "_VCPCodecCopyProperties-and-_VCPCompressionSessionCreate;"
    "both-call-sites-native-and-unmodified";

static constexpr size_t kPageSize = 4096;
static constexpr memory_object_offset_t kPageOffset = 0x1276C000ULL;
static constexpr size_t kContextPageOffset = 0x24D;
static constexpr size_t kBranchContextOffset = 0x3D;
static constexpr size_t kBranchPageOffset =
    kContextPageOffset + kBranchContextOffset;
static constexpr size_t kBranchLength = 2;
static constexpr size_t kFallthroughContextOffset = 0x3F;
static constexpr size_t kXorEbxContextOffset = 0x55;
static constexpr uint32_t kMaximumRecordedCount = 2;

static constexpr uint8_t kOriginalContext[] {
    0x55, 0x48, 0x89, 0xE5, 0x53, 0x50, 0xE8, 0x4C,
    0xFF, 0xFF, 0xFF, 0x48, 0x85, 0xC0, 0x74, 0x37,
    0x48, 0x89, 0xC3, 0x48, 0x8D, 0x35, 0x29, 0xC2,
    0x66, 0x2F, 0x48, 0x89, 0xC7, 0x31, 0xD2, 0xE8,
    0x63, 0xDA, 0x25, 0x00, 0x48, 0x85, 0xC0, 0x74,
    0x4D, 0x48, 0x8D, 0x35, 0x33, 0xC2, 0x66, 0x2F,
    0x48, 0x89, 0xDF, 0x31, 0xD2, 0xE8, 0x4D, 0xDA,
    0x25, 0x00, 0x48, 0x85, 0xC0, 0x74, 0x37, 0x48,
    0x89, 0xDF, 0xE8, 0x10, 0xDA, 0x25, 0x00, 0x48,
    0x8D, 0x3D, 0x75, 0xCF, 0x66, 0x2F, 0x48, 0x8D,
    0x35, 0xEE, 0xC0, 0x66, 0x2F, 0x31, 0xDB, 0x31,
    0xD2, 0xE8, 0xE7, 0xD9, 0x25, 0x00, 0x84, 0xC0
};

static constexpr uint8_t kReplacementContext[] {
    0x55, 0x48, 0x89, 0xE5, 0x53, 0x50, 0xE8, 0x4C,
    0xFF, 0xFF, 0xFF, 0x48, 0x85, 0xC0, 0x74, 0x37,
    0x48, 0x89, 0xC3, 0x48, 0x8D, 0x35, 0x29, 0xC2,
    0x66, 0x2F, 0x48, 0x89, 0xC7, 0x31, 0xD2, 0xE8,
    0x63, 0xDA, 0x25, 0x00, 0x48, 0x85, 0xC0, 0x74,
    0x4D, 0x48, 0x8D, 0x35, 0x33, 0xC2, 0x66, 0x2F,
    0x48, 0x89, 0xDF, 0x31, 0xD2, 0xE8, 0x4D, 0xDA,
    0x25, 0x00, 0x48, 0x85, 0xC0, 0x90, 0x90, 0x48,
    0x89, 0xDF, 0xE8, 0x10, 0xDA, 0x25, 0x00, 0x48,
    0x8D, 0x3D, 0x75, 0xCF, 0x66, 0x2F, 0x48, 0x8D,
    0x35, 0xEE, 0xC0, 0x66, 0x2F, 0x31, 0xDB, 0x31,
    0xD2, 0xE8, 0xE7, 0xD9, 0x25, 0x00, 0x84, 0xC0
};

static constexpr uint8_t kOriginalBranch[kBranchLength] {0x74, 0x37};
static constexpr uint8_t kReplacementBranch[kBranchLength] {0x90, 0x90};

static_assert(sizeof(kOriginalContext) == 96, "Sidecar context length");
static_assert(
    sizeof(kReplacementContext) == sizeof(kOriginalContext),
    "Sidecar replacement length"
);
static_assert(
    kContextPageOffset + sizeof(kOriginalContext) <= kPageSize,
    "Sidecar context page containment"
);
static_assert(
    kBranchPageOffset == 0x28A,
    "Sidecar branch page offset"
);
static_assert(
    kBranchContextOffset + kBranchLength <= sizeof(kOriginalContext),
    "Sidecar branch context containment"
);
static_assert(
    kOriginalContext[kBranchContextOffset] == 0x74 &&
        kOriginalContext[kBranchContextOffset + 1] == 0x37,
    "Native MacPro7,1 branch"
);
static_assert(
    kReplacementContext[kBranchContextOffset] == 0x90 &&
        kReplacementContext[kBranchContextOffset + 1] == 0x90,
    "Neutralized MacPro7,1 branch"
);
static_assert(
    kOriginalContext[kFallthroughContextOffset] == 0x48 &&
        kOriginalContext[kFallthroughContextOffset + 1] == 0x89 &&
        kOriginalContext[kFallthroughContextOffset + 2] == 0xDF,
    "Ownership-safe mov rbx,rdi fallthrough"
);
static_assert(
    kOriginalContext[kXorEbxContextOffset] == 0x31 &&
        kOriginalContext[kXorEbxContextOffset + 1] == 0xDB,
    "Native xor ebx,ebx initialization"
);
static_assert(ATOMIC_INT_LOCK_FREE == 2, "32-bit atomics must be lock-free");

enum class Stage : uint32_t {
    Unrequested = 0,
    Eligible,
    TargetVnodeObserved,
    TargetPageObserved,
    ContextUnique,
    OriginalMatched,
    MutationApplied,
    PostWriteVerified,
    AlreadyReplaced,
    OriginalMissing,
    ContextAmbiguous,
    PostWriteFailedRestored,
    RestoreFailed,
    FailedClosed
};

enum class FailReason : uint32_t {
    None = 0,
    UnsupportedDarwinOrArchitecture,
    NullPageData,
    OriginalContextMissing,
    DuplicateOriginalContext,
    DuplicateReplacementContext,
    MixedOriginalAndReplacement,
    OriginalContextMisplaced,
    ReplacementContextMisplaced,
    ReplacementAlreadyPresent,
    SelectorBytesUnexpected,
    PostWriteVerificationFailed,
    RestorationFailed,
    UnexpectedMatchState
};

static constexpr uint32_t kStageMask = 0xFF;
static constexpr uint32_t kReasonMask = 0xFF;
static constexpr uint32_t kReasonShift = 8;
static constexpr uint32_t kOriginalCountShift = 16;
static constexpr uint32_t kReplacementCountShift = 18;
static constexpr uint32_t kCountMask = 0x3;

static _Atomic(uint32_t) gStatus =
    ATOMIC_VAR_INIT(static_cast<uint32_t>(Stage::Unrequested));
static bool gRequested {};
static bool gEligible {};
static thread_call_t gPublisherCall {};
static uint32_t gPublisherPass {};

static constexpr uint32_t boundCount(size_t count) {
    return count < kMaximumRecordedCount ?
        static_cast<uint32_t>(count) :
        kMaximumRecordedCount;
}

static constexpr uint32_t packStatus(
    Stage stage,
    FailReason reason = FailReason::None,
    size_t originalCount = 0,
    size_t replacementCount = 0
) {
    return static_cast<uint32_t>(stage) |
        (static_cast<uint32_t>(reason) << kReasonShift) |
        (boundCount(originalCount) << kOriginalCountShift) |
        (boundCount(replacementCount) << kReplacementCountShift);
}

static constexpr Stage unpackStage(uint32_t status) {
    return static_cast<Stage>(status & kStageMask);
}

static constexpr FailReason unpackReason(uint32_t status) {
    return static_cast<FailReason>(
        (status >> kReasonShift) & kReasonMask
    );
}

static constexpr uint32_t unpackOriginalCount(uint32_t status) {
    return (status >> kOriginalCountShift) & kCountMask;
}

static constexpr uint32_t unpackReplacementCount(uint32_t status) {
    return (status >> kReplacementCountShift) & kCountMask;
}

static bool isApplied(Stage stage) {
    return stage == Stage::MutationApplied ||
        stage == Stage::PostWriteVerified;
}

static bool isFailure(Stage stage) {
    return stage == Stage::AlreadyReplaced ||
        stage == Stage::OriginalMissing ||
        stage == Stage::ContextAmbiguous ||
        stage == Stage::PostWriteFailedRestored ||
        stage == Stage::RestoreFailed ||
        stage == Stage::FailedClosed;
}

static bool isTerminal(Stage stage) {
    return stage == Stage::Unrequested ||
        stage == Stage::PostWriteVerified ||
        isFailure(stage);
}

static void advance(
    Stage stage,
    FailReason reason = FailReason::None,
    size_t originalCount = 0,
    size_t replacementCount = 0
) {
    const uint32_t desired = packStatus(
        stage,
        reason,
        originalCount,
        replacementCount
    );
    uint32_t current = atomic_load_explicit(&gStatus, memory_order_relaxed);
    while (
        static_cast<uint32_t>(stage) >
            static_cast<uint32_t>(unpackStage(current)) &&
        !atomic_compare_exchange_weak_explicit(
            &gStatus,
            &current,
            desired,
            memory_order_release,
            memory_order_relaxed
        )
    ) {}
}

struct Counts {
    size_t original {};
    size_t replacement {};
    size_t originalOffset {};
    size_t replacementOffset {};
};

static Counts countContexts(const uint8_t *bytes) {
    Counts counts {};
    constexpr size_t lastOffset = kPageSize - sizeof(kOriginalContext);
    for (size_t offset = 0; offset <= lastOffset; offset++) {
        if (memcmp(bytes + offset, kOriginalContext, sizeof(kOriginalContext)) == 0) {
            counts.originalOffset = offset;
            if (counts.original < kMaximumRecordedCount)
                counts.original++;
        }
        if (memcmp(bytes + offset, kReplacementContext, sizeof(kReplacementContext)) == 0) {
            counts.replacementOffset = offset;
            if (counts.replacement < kMaximumRecordedCount)
                counts.replacement++;
        }
    }
    return counts;
}

static const char *stageName(Stage stage) {
    switch (stage) {
        case Stage::Unrequested: return "sidecar-research-unrequested";
        case Stage::Eligible: return "sidecar-research-eligible";
        case Stage::TargetVnodeObserved: return "sidecar-research-target-vnode-observed";
        case Stage::TargetPageObserved: return "sidecar-research-target-page-observed";
        case Stage::ContextUnique: return "sidecar-research-context-unique";
        case Stage::OriginalMatched: return "sidecar-research-original-matched";
        case Stage::MutationApplied: return "sidecar-research-mutation-applied";
        case Stage::PostWriteVerified: return "sidecar-research-post-write-verified";
        case Stage::AlreadyReplaced: return "sidecar-research-already-replaced";
        case Stage::OriginalMissing: return "sidecar-research-original-missing";
        case Stage::ContextAmbiguous: return "sidecar-research-context-ambiguous";
        case Stage::PostWriteFailedRestored: return "sidecar-research-post-write-failed-restored";
        case Stage::RestoreFailed: return "sidecar-research-restore-failed";
        case Stage::FailedClosed: return "sidecar-research-failed-closed";
    }
    return "sidecar-research-invalid";
}

static const char *reasonName(FailReason reason) {
    switch (reason) {
        case FailReason::None: return "none";
        case FailReason::UnsupportedDarwinOrArchitecture: return "unsupported-Darwin-or-architecture";
        case FailReason::NullPageData: return "null-page-data";
        case FailReason::OriginalContextMissing: return "original-context-missing";
        case FailReason::DuplicateOriginalContext: return "duplicate-original-context";
        case FailReason::DuplicateReplacementContext: return "duplicate-replacement-context";
        case FailReason::MixedOriginalAndReplacement: return "mixed-original-and-replacement";
        case FailReason::OriginalContextMisplaced: return "original-context-misplaced";
        case FailReason::ReplacementContextMisplaced: return "replacement-context-misplaced";
        case FailReason::ReplacementAlreadyPresent: return "replacement-already-present";
        case FailReason::SelectorBytesUnexpected: return "selector-bytes-unexpected";
        case FailReason::PostWriteVerificationFailed: return "post-write-verification-failed";
        case FailReason::RestorationFailed: return "restoration-failed";
        case FailReason::UnexpectedMatchState: return "unexpected-match-state";
    }
    return "invalid-fail-closed-reason";
}

static void setStringProperty(
    IORegistryEntry *root,
    const char *key,
    const char *value
) {
    if (root == nullptr || value == nullptr)
        return;
    OSString *string = OSString::withCString(value);
    if (string != nullptr) {
        root->setProperty(key, string);
        string->release();
    }
}

static void setNumberProperty(
    IORegistryEntry *root,
    const char *key,
    uint64_t value
) {
    if (root == nullptr)
        return;
    OSNumber *number = OSNumber::withNumber(value, 64);
    if (number != nullptr) {
        root->setProperty(key, number);
        number->release();
    }
}

static void publishDiagnostics() {
    IORegistryEntry *root = IORegistryEntry::getRegistryRoot();
    if (root == nullptr)
        return;
    const uint32_t status =
        atomic_load_explicit(&gStatus, memory_order_acquire);
    const Stage stage = unpackStage(status);
    const FailReason reason = unpackReason(status);
    setStringProperty(root, "CDFXSidecarBridgePolicyCandidateVersion", kVersion);
    setStringProperty(root, "CDFXSidecarBridgePolicyScope", kScope);
    setStringProperty(root, "CDFXSidecarBridgePolicyResearchStatus", kResearchStatus);
    root->setProperty(
        "CDFXSidecarBridgePolicyRequested",
        gRequested ? kOSBooleanTrue : kOSBooleanFalse
    );
    root->setProperty(
        "CDFXSidecarBridgePolicyEligible",
        gEligible ? kOSBooleanTrue : kOSBooleanFalse
    );
    setStringProperty(root, "CDFXSidecarBridgePolicyTargetImageUUID", kTargetImageUuid);
    setStringProperty(root, "CDFXSidecarBridgePolicyTargetSubcache", kTargetSubcache);
    setStringProperty(root, "CDFXSidecarBridgePolicyTargetFunction", kTargetFunction);
    setStringProperty(root, "CDFXSidecarBridgePolicyTargetBoard", kTargetBoard);
    setStringProperty(root, "CDFXSidecarBridgePolicyPolicySemantics", kSemantics);
    setStringProperty(root, "CDFXSidecarBridgePolicyConsumers", kConsumers);
    setStringProperty(root, "CDFXSidecarBridgePolicyStage", stageName(stage));
    setStringProperty(root, "CDFXSidecarBridgePolicyTerminalStage", stageName(stage));
    setStringProperty(root, "CDFXSidecarBridgePolicyFailClosedReason", reasonName(reason));
    setNumberProperty(root, "CDFXSidecarBridgePolicyTargetPage", kPageOffset);
    setNumberProperty(root, "CDFXSidecarBridgePolicyContextPageOffset", kContextPageOffset);
    setNumberProperty(root, "CDFXSidecarBridgePolicyBranchPageOffset", kBranchPageOffset);
    setNumberProperty(
        root,
        "CDFXSidecarBridgePolicyOriginalMatchCount",
        unpackOriginalCount(status)
    );
    setNumberProperty(
        root,
        "CDFXSidecarBridgePolicyReplacementMatchCount",
        unpackReplacementCount(status)
    );
    root->setProperty(
        "CDFXSidecarBridgePolicyApplied",
        stage == Stage::PostWriteVerified ?
            kOSBooleanTrue :
            kOSBooleanFalse
    );
    root->setProperty(
        "CDFXSidecarBridgePolicyPostWriteVerified",
        stage == Stage::PostWriteVerified ?
            kOSBooleanTrue :
            kOSBooleanFalse
    );
    root->setProperty(
        "CDFXSidecarBridgePolicyPublisherExpired",
        kOSBooleanFalse
    );
    setNumberProperty(
        root,
        "CDFXSidecarBridgePolicyPublisherPass",
        gPublisherPass
    );
    setStringProperty(
        root,
        "CDFXSidecarBridgePolicyPublisherState",
        isTerminal(stage) ?
            "terminal-state-published" :
            "monitoring"
    );
}

static void schedulePublisher(uint32_t delaySeconds) {
    if (gPublisherCall == nullptr)
        return;
    uint64_t deadline {};
    clock_interval_to_deadline(
        delaySeconds,
        static_cast<uint32_t>(NSEC_PER_SEC),
        &deadline
    );
    thread_call_enter_delayed(gPublisherCall, deadline);
}

static void publisherWorker(thread_call_param_t, thread_call_param_t) {
    if (gPublisherPass != UINT32_MAX)
        gPublisherPass++;
    publishDiagnostics();
    const Stage stage = unpackStage(
        atomic_load_explicit(&gStatus, memory_order_acquire)
    );
    if (isTerminal(stage)) {
        thread_call_t call = gPublisherCall;
        gPublisherCall = nullptr;
        if (call != nullptr)
            thread_call_free(call);
        return;
    }
    schedulePublisher(gPublisherPass < 180 ? 5 : 60);
}

} // namespace

void configure(bool requested, bool darwin25X86Eligible) {
    gRequested = requested;
    gEligible = requested && darwin25X86Eligible;
    if (!requested)
        return;
    if (!darwin25X86Eligible) {
        advance(
            Stage::FailedClosed,
            FailReason::UnsupportedDarwinOrArchitecture
        );
        return;
    }
    advance(Stage::Eligible);
}

void startDiagnostics() {
    gPublisherCall = thread_call_allocate(publisherWorker, nullptr);
    if (gPublisherCall != nullptr)
        schedulePublisher(2);
}

void handleValidatedPage(
    const char *vnodePath,
    memory_object_offset_t pageOffset,
    const void *pageData
) {
    if (!gEligible || vnodePath == nullptr ||
        strcmp(vnodePath, kSharedCachePath) != 0)
        return;

    advance(Stage::TargetVnodeObserved);
    if (pageOffset != kPageOffset)
        return;
    advance(Stage::TargetPageObserved);

    if (pageData == nullptr) {
        advance(Stage::FailedClosed, FailReason::NullPageData);
        return;
    }

    const uint32_t prior =
        atomic_load_explicit(&gStatus, memory_order_acquire);
    const Stage priorStage = unpackStage(prior);
    if (isFailure(priorStage))
        return;
    const bool previouslyApplied = isApplied(priorStage);
    const auto bytes = static_cast<const uint8_t *>(pageData);
    const Counts before = countContexts(bytes);
    const bool originalMisplaced =
        before.original == 1 &&
        before.originalOffset != kContextPageOffset;
    const bool replacementMisplaced =
        before.replacement == 1 &&
        before.replacementOffset != kContextPageOffset;

    if (before.original > 1 || before.replacement > 1 ||
        (before.original != 0 && before.replacement != 0) ||
        originalMisplaced || replacementMisplaced) {
        FailReason reason = FailReason::UnexpectedMatchState;
        if (before.original > 1)
            reason = FailReason::DuplicateOriginalContext;
        else if (before.replacement > 1)
            reason = FailReason::DuplicateReplacementContext;
        else if (before.original != 0 && before.replacement != 0)
            reason = FailReason::MixedOriginalAndReplacement;
        else if (originalMisplaced)
            reason = FailReason::OriginalContextMisplaced;
        else if (replacementMisplaced)
            reason = FailReason::ReplacementContextMisplaced;
        advance(
            Stage::ContextAmbiguous,
            reason,
            before.original,
            before.replacement
        );
        return;
    }

    if (before.original == 0 && before.replacement == 1) {
        if (previouslyApplied)
            return;
        advance(
            Stage::AlreadyReplaced,
            FailReason::ReplacementAlreadyPresent,
            before.original,
            before.replacement
        );
        return;
    }

    if (before.original == 0 && before.replacement == 0) {
        advance(
            Stage::OriginalMissing,
            FailReason::OriginalContextMissing
        );
        return;
    }

    if (before.original != 1 || before.replacement != 0 ||
        before.originalOffset != kContextPageOffset) {
        advance(
            Stage::FailedClosed,
            FailReason::UnexpectedMatchState,
            before.original,
            before.replacement
        );
        return;
    }

    if (memcmp(bytes + kBranchPageOffset, kOriginalBranch, kBranchLength) != 0) {
        advance(
            Stage::FailedClosed,
            FailReason::SelectorBytesUnexpected,
            before.original,
            before.replacement
        );
        return;
    }

    advance(
        Stage::ContextUnique,
        FailReason::None,
        before.original,
        before.replacement
    );
    advance(
        Stage::OriginalMatched,
        FailReason::None,
        before.original,
        before.replacement
    );

    auto mutableBytes = const_cast<uint8_t *>(bytes);
    memcpy(
        mutableBytes + kBranchPageOffset,
        kReplacementBranch,
        kBranchLength
    );
    advance(
        Stage::MutationApplied,
        FailReason::None,
        before.original,
        before.replacement
    );

    const Counts after = countContexts(bytes);
    if (after.original == 0 && after.replacement == 1 &&
        after.replacementOffset == kContextPageOffset &&
        memcmp(
            bytes + kContextPageOffset,
            kReplacementContext,
            sizeof(kReplacementContext)
        ) == 0) {
        advance(
            Stage::PostWriteVerified,
            FailReason::None,
            before.original,
            before.replacement
        );
        return;
    }

    memcpy(
        mutableBytes + kBranchPageOffset,
        kOriginalBranch,
        kBranchLength
    );
    const Counts restored = countContexts(bytes);
    if (restored.original == 1 && restored.replacement == 0 &&
        restored.originalOffset == kContextPageOffset &&
        memcmp(
            bytes + kContextPageOffset,
            kOriginalContext,
            sizeof(kOriginalContext)
        ) == 0) {
        advance(
            Stage::PostWriteFailedRestored,
            FailReason::PostWriteVerificationFailed,
            restored.original,
            restored.replacement
        );
        return;
    }

    advance(
        Stage::RestoreFailed,
        FailReason::RestorationFailed,
        restored.original,
        restored.replacement
    );
}

} // namespace SidecarBridgePolicy
