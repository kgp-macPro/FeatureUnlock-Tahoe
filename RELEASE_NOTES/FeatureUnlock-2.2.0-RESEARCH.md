# FeatureUnlock 2.2.0 — Generic Screen T2 + Sidecar Research Preview

**RESEARCH PREVIEW FOR EXPERIENCED DEVELOPERS ONLY.  
THIS IS NOT A SIDECAR FIX.**

**Status: Pre-release / Experts only**

This branch contains:

- the byte-identical FeatureUnlock 1.3.1 Generic Screen T2 implementation;
- one isolated exact-25F84 MacPro7,1 Sidecar sender-path research module.

The Sidecar black-screen condition was not created by the later Screen
Mirroring regression. Sidecar had remained nonfunctional from the beginning
of testing on this Hackintosh and has no previously working visible baseline
here. FeatureUnlock 2.2.0 combines the proven generic Screen correction with
a separate exact Sidecar research module only to test their independent
behavior and possible cross-interference in one controlled 25F84 boot. The
modules use different mutations and do not imply one original failure or a
proved common cause.

The combined package was runtime tested only on macOS 26.5.2 / 25F84 with
MacPro7,1 identity on the documented X299 Hackintosh. Do not infer combined-
package support for 25F71, 25G72, another build, or another SMBIOS identity.
This experts-only package must not be used as a general FeatureUnlock
replacement, even when `-cdfxsidecar` is absent.

Within the exact documented 25F84/MacPro7,1-identity Hackintosh Sidecar
research scope, an expert may load 2.2.0 and enable only the independently
gated component needed for the intended experiment. The retained combined
integration evidence used both `-cdfxscreen` and `-cdfxsidecar`; it does not
establish a standalone `-cdfxsidecar`-only runtime validation.

Warnings:

- exact 25F84 Sidecar path only;
- use only on a MacPro7,1-identity Hackintosh without the expected
  T2/bridgeOS device;
- do not enable `-cdfxsidecar` on a genuine Apple MacPro7,1;
- the mutation changes a shared VideoProcessing policy helper;
- it is not intrinsically Sidecar-only;
- the iPad remains black;
- the receiver/RTCP boundary is unresolved;
- this is not production-ready.

Validated one-boot sequence on 25F84:

| Stage | Result |
|---|---|
| Sidecar policy | exact mutation applied and post-write verified |
| Screen Mirroring A | successful visible functional output |
| Sidecar research | payload 123; codec type 100; H.264; local `VTEncoderXPCService`; RTP setup; limited FIR; RTCP timeout; error `-401`; black iPad |
| Screen Mirroring B | successful visible functional output after Sidecar |

Use `-cdfxscreen` for Screen Mirroring and add `-cdfxsidecar` only for the
explicit expert research experiment.

The Screen A and Screen B results prove visible Screen function before and
after the Sidecar attempt in that single boot. They do not make Sidecar
functional: the iPad remained black and the receiver/RTCP/presentation
boundary remains unresolved.

See
[Working Non-T2 Sidecar Reference Log Request](../Documentation/Sidecar/WORKING-NON-T2-REFERENCE-LOG-REQUEST.md)
for the narrowly scoped request for a healthy native Intel control.
