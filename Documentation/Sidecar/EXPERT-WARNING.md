# Sidecar Expert Warning

> **RESEARCH PREVIEW FOR EXPERIENCED DEVELOPERS ONLY. THIS IS NOT A SIDECAR
> FIX.**

Sidecar had no previously working visible baseline on this Hackintosh and was
black from the beginning of testing. Its onset predates and is historically
separate from the later outgoing Screen Mirroring regression. The successful
Screen route correction did not repair Sidecar. The two investigations are
compared only because they expose related Apple display-transmission,
bridgeOS/T2-routing, encoder-policy, and receiver-feedback boundaries; no
shared historical cause or identical fault is proved.

The research path:

- supports only the exact macOS 26.5.2 / 25F84 VideoProcessing identity and
  context;
- requires explicit `-cdfxsidecar`;
- is intended only for the documented MacPro7,1-identity X299 Hackintosh
  without the expected T2/bridgeOS device;
- must not be enabled on a genuine Apple MacPro7,1;
- changes a shared VideoProcessing policy helper;
- is not intrinsically Sidecar-only;
- may affect other consumers of `_VCPCodecCopyProperties` and
  `_VCPCompressionSessionCreate`;
- has unresolved receiver/RTCP behavior;
- produced black iPad output in the retained tests;
- is not production-ready.

The combined FeatureUnlock 2.2.0 package was runtime tested only on 25F84.
Its byte-identical 1.3.1 Screen module produced visible Screen Mirroring
before and after the Sidecar attempt. The Sidecar policy applied and advanced
the sender to payload 123, codec type 100, local H.264,
`VTEncoderXPCService`, RTP setup, limited FIR feedback, timeout, and error
`-401`; the iPad remained black.

There is no generic Sidecar matcher, no 25F71 or 25G72 Sidecar support, no
codec/payload/hardware forcing, and no exact Screen fallback. No claim is made
for another build or SMBIOS identity.

FeatureUnlock 2.2.0 is not a general replacement for official FeatureUnlock,
even when `-cdfxsidecar` is absent. It may be loaded only for the exact
documented 25F84/MacPro7,1-identity Hackintosh research scope. An expert may
select only the independently gated component needed for the intended
experiment, but the retained combined runtime evidence used both
`-cdfxscreen` and `-cdfxsidecar`; no standalone `-cdfxsidecar`-only runtime
validation is claimed.

Researchers with a genuinely working non-T2 Intel Sidecar system can review
the narrowly scoped
[Working Non-T2 Sidecar Reference Log Request](WORKING-NON-T2-REFERENCE-LOG-REQUEST.md).
Do not publicly attach raw sysdiagnoses, complete log archives, unreviewed
collector output, or identifying data. A reference trace may narrow the
boundary; it does not guarantee a fix.
