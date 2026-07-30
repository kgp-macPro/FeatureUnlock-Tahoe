#!/bin/zsh

set -eu
setopt pipefail
export LC_ALL=C
umask 077

readonly collector_version="3"
readonly predicate_version="3"

redact_stream() {
  /usr/bin/perl -MSocket=AF_INET6,inet_pton -pe '
    s{(?<![[:xdigit:]])(?:[[:xdigit:]]{2}:){5}[[:xdigit:]]{2}(?![[:xdigit:]])}{[REDACTED-MAC]}g;
    s{(?<![[:xdigit:]])(?:[[:xdigit:]]{2}-){5}[[:xdigit:]]{2}(?![[:xdigit:]])}{[REDACTED-MAC]}g;
    s{(?<![0-9])(?:(?:25[0-5]|2[0-4][0-9]|1?[0-9]?[0-9])\.){3}(?:25[0-5]|2[0-4][0-9]|1?[0-9]?[0-9])(?![0-9])}{[REDACTED-IPV4]}g;
    s{(?<![0-9A-Fa-f:])([0-9A-Fa-f:]*:[0-9A-Fa-f:]+)(?![0-9A-Fa-f:])}{
      my $candidate = $1;
      my $colon_count = ($candidate =~ tr/:/:/);
      (($candidate =~ /::/ || $colon_count >= 3) &&
       defined(inet_pton(AF_INET6, $candidate)))
        ? "[REDACTED-IPV6]"
        : $candidate
    }gex;
    s{/Users/[^/\s]+}{/Users/[REDACTED-USER]}g;
  '
}

run_redaction_self_test() {
  local fixture expected actual
  fixture=$'12:34:56\n2026-07-30 12:34:56.789012+0000 Sidecar event\npeer 192.168.1.25\nmac aa:bb:cc:dd:ee:ff\nmac aa-bb-cc-dd-ee-ff\npeer 2001:db8::1\npath /Users/example/private/path\nbuild 25F84 payload 123 codec type 100 error -401 frames 456 packets 789 bytes 123456'
  expected=$'12:34:56\n2026-07-30 12:34:56.789012+0000 Sidecar event\npeer [REDACTED-IPV4]\nmac [REDACTED-MAC]\nmac [REDACTED-MAC]\npeer [REDACTED-IPV6]\npath /Users/[REDACTED-USER]/private/path\nbuild 25F84 payload 123 codec type 100 error -401 frames 456 packets 789 bytes 123456'
  actual=$(print -r -- "${fixture}" | redact_stream)

  if [[ "${actual}" != "${expected}" ]]; then
    print -u2 -- "Redaction self-test failed."
    print -u2 -- "Observed:"
    print -u2 -r -- "${actual}"
    return 1
  fi

  print -- "Redaction self-test passed: 8/8 fixtures."
}

fact_or_unavailable() {
  local value
  if value=$("$@" 2>/dev/null); then
    print -r -- "${value}"
  else
    print -- "unavailable"
  fi
}

find_containing_git_worktree() {
  local candidate="$1"
  while [[ "${candidate}" != "/" ]]; do
    if [[ -e "${candidate}/.git" ]]; then
      print -r -- "${candidate:A}"
      return 0
    fi
    candidate="${candidate:h}"
  done
  if [[ -e "/.git" ]]; then
    print -- "/"
    return 0
  fi
  return 1
}

validate_output_parent() {
  local candidate="$1"
  local resolved_candidate

  if [[ ! -d "${candidate}" ]]; then
    print -u2 -- "Output parent does not exist or is not a directory: ${candidate}"
    return 1
  fi

  resolved_candidate="${candidate:A}"
  if [[ "${resolved_candidate}" == "${repository_root}" ||
        "${resolved_candidate}" == "${repository_root}"/* ]]; then
    print -u2 -- "Refusing output inside the FeatureUnlock-Tahoe Git working tree: ${resolved_candidate}"
    return 1
  fi

  REPLY="${resolved_candidate}"
}

if [[ "${1:-}" == "--self-test-redaction" ]]; then
  if (( $# != 1 )); then
    print -u2 -- "--self-test-redaction accepts no additional arguments."
    exit 2
  fi
  run_redaction_self_test
  exit 0
fi

readonly collector_script_path="${0:A}"
readonly collector_script_dir="${collector_script_path:h}"
repository_root_raw=""
if ! repository_root_raw=$(find_containing_git_worktree "${collector_script_dir}"); then
  print -u2 -- "Unable to resolve the Git working tree containing this collector."
  exit 1
fi
readonly repository_root="${repository_root_raw:A}"

if [[ "${1:-}" == "--self-test-output-parent" ]]; then
  if (( $# != 2 )); then
    print -u2 -- "--self-test-output-parent requires exactly one directory."
    exit 2
  fi
  if ! validate_output_parent "$2"; then
    exit 1
  fi
  print -- "Output parent accepted: ${REPLY}"
  exit 0
fi

if (( $# > 1 )); then
  print -u2 -- "Usage: $0 [existing-output-parent]"
  exit 2
fi

readonly output_parent="${1:-${HOME}/Desktop}"
if ! validate_output_parent "${output_parent}"; then
  exit 1
fi
readonly resolved_output_parent="${REPLY}"

readonly timestamp=$(/bin/date -u '+%Y%m%dT%H%M%SZ')
readonly output_name="FeatureUnlock-Tahoe-Sidecar-Reference-${timestamp}"
readonly output_dir="${resolved_output_parent%/}/${output_name}"

if [[ -e "${output_dir}" ]]; then
  print -u2 -- "Refusing to reuse existing output path: ${output_dir}"
  exit 1
fi

print -- "This collector is for one already-working Sidecar reference session."
print -- "It does not verify eligibility and does not sanitize all private data."
print -- "Before continuing, confirm all of the following:"
print -- "  - Sidecar already produces visible output on this Mac."
print -- "  - FeatureUnlock-Tahoe is not loaded."
print -- "  - -cdfxsidecar is absent."
print -- "  - No experimental Sidecar or encoder-policy patch is active."
print -- "  - You will manually inspect every generated file before sharing."
print -n -- "Type YES to continue: "
read -r eligibility_confirmation

if [[ "${eligibility_confirmation}" != "YES" ]]; then
  print -- "Cancelled without collecting data."
  exit 1
fi

/bin/mkdir "${output_dir}"

readonly system_info="${output_dir}/MINIMAL-SYSTEM-INFO.txt"
readonly focused_log="${output_dir}/SIDECAR-REFERENCE.log"
readonly observations="${output_dir}/HUMAN-OBSERVATIONS.md"
readonly privacy_warning="${output_dir}/PRIVACY-REVIEW-REQUIRED.txt"
readonly manifest="${output_dir}/MANIFEST.txt"
readonly checksums="${output_dir}/SHA256SUMS.txt"
readonly incomplete_marker="${output_dir}/COLLECTION-INCOMPLETE.txt"
readonly error_marker="${output_dir}/COLLECTION-ERROR.txt"
readonly log_error_detail="${output_dir}/.LOG-QUERY-ERROR.tmp"
readonly start_time=$(/bin/date -u '+%Y-%m-%d %H:%M:%S+0000')

collector_hash="unavailable"
if [[ -f "$0" ]]; then
  collector_hash=$(/usr/bin/shasum -a 256 "$0" | /usr/bin/awk '{print $1}')
fi

metadata_finalized=0

append_result_metadata() {
  local classification="$1"
  local end_time="$2"
  if (( metadata_finalized == 0 )); then
    {
      print -- "CollectionEndUTC: ${end_time}"
      print -- "ResultClassification: ${classification}"
    } >> "${system_info}"
    metadata_finalized=1
  fi
}

write_manifest_and_checksums() {
  local classification="$1"
  local end_time="$2"
  local name purpose
  local -a names purposes checksum_names

  append_result_metadata "${classification}" "${end_time}"

  names=(
    "MINIMAL-SYSTEM-INFO.txt"
    "SIDECAR-REFERENCE.log"
    "HUMAN-OBSERVATIONS.md"
    "PRIVACY-REVIEW-REQUIRED.txt"
  )
  purposes=(
    "minimal non-sensitive Mac facts and bounded timestamps"
    "focused, redacted Sidecar-related unified-log view for the bounded session"
    "contributor-completed eligibility and visible-result record"
    "mandatory manual privacy-review warning"
  )

  if [[ -f "${incomplete_marker}" ]]; then
    names+=("COLLECTION-INCOMPLETE.txt")
    purposes+=("interruption marker; this output is not a complete reference")
  fi
  if [[ -f "${error_marker}" ]]; then
    names+=("COLLECTION-ERROR.txt")
    purposes+=("log-query failure marker and redacted diagnostic detail")
  fi

  {
    print -- "# FeatureUnlock-Tahoe Sidecar reference collector manifest"
    print -- "# Relative paths only. No file is uploaded or compressed."
    print -- "CollectorVersion: ${collector_version}"
    print -- "PredicateVersion: ${predicate_version}"
    print -- "CollectorScriptSHA256: ${collector_hash}"
    print -- "CollectionStartUTC: ${start_time}"
    print -- "CollectionEndUTC: ${end_time}"
    print -- "ResultClassification: ${classification}"
    print -- ""
    for (( name_index = 1; name_index <= ${#names}; name_index++ )); do
      name="${names[name_index]}"
      purpose="${purposes[name_index]}"
      if [[ -f "${output_dir}/${name}" ]]; then
        print -- "${name}\t$(/usr/bin/stat -f '%z' "${output_dir}/${name}")\t${purpose}"
      fi
    done
  } > "${manifest}"

  checksum_names=("${names[@]}" "MANIFEST.txt")
  : > "${checksums}"
  (
    cd "${output_dir}"
    for name in "${checksum_names[@]}"; do
      if [[ -f "${name}" ]]; then
        /usr/bin/shasum -a 256 "${name}"
      fi
    done
  ) >> "${checksums}"
}

print_privacy_failure_notice() {
  print -u2 -- ""
  print -u2 -- "COLLECTION NOT COMPLETE."
  print -u2 -- "Partial files were preserved at: ${output_dir}"
  print -u2 -- "Automated filtering is not sufficient. Manually inspect every"
  print -u2 -- "file and do not upload the directory without privacy review."
}

handle_signal() {
  local signal_name="$1"
  local exit_code="$2"
  local end_time
  trap - INT TERM HUP
  end_time=$(/bin/date -u '+%Y-%m-%d %H:%M:%S+0000')
  {
    print -- "COLLECTION INCOMPLETE"
    print -- ""
    print -- "The collector was interrupted by ${signal_name}."
    print -- "Preserve this marker and do not classify the output as a valid reference."
    if [[ -f "${log_error_detail}" ]]; then
      print -- ""
      print -- "Redacted command diagnostic captured before interruption:"
      redact_stream < "${log_error_detail}"
    fi
  } > "${incomplete_marker}"
  [[ -f "${log_error_detail}" ]] && /bin/rm -f "${log_error_detail}"
  [[ -f "${focused_log}" ]] || : > "${focused_log}"
  write_manifest_and_checksums "incomplete" "${end_time}"
  print_privacy_failure_notice
  exit "${exit_code}"
}

trap 'handle_signal INT 130' INT
trap 'handle_signal TERM 143' TERM
trap 'handle_signal HUP 129' HUP

{
  print -- "CollectorVersion: ${collector_version}"
  print -- "PredicateVersion: ${predicate_version}"
  print -- "CollectorScriptSHA256: ${collector_hash}"
  print -- "macOS ProductVersion: $(fact_or_unavailable /usr/bin/sw_vers -productVersion)"
  print -- "macOS BuildVersion: $(fact_or_unavailable /usr/bin/sw_vers -buildVersion)"
  print -- "DarwinVersion: $(fact_or_unavailable /usr/bin/uname -r)"
  print -- "Architecture: $(fact_or_unavailable /usr/bin/uname -m)"
  print -- "HardwareModelIdentifier: $(fact_or_unavailable /usr/sbin/sysctl -n hw.model)"
  print -- "CPUModel: $(fact_or_unavailable /usr/sbin/sysctl -n machdep.cpu.brand_string)"
  print -- "CollectionStartUTC: ${start_time}"
} > "${system_info}"

{
  print -- "# Sidecar Reference Human Observations"
  print -- ""
  print -- "Complete this file after the session and before sharing anything."
  print -- "Do not enter serial numbers, hardware UUIDs, Apple ID/account data,"
  print -- "personal device names, SSIDs, IP addresses, or MAC addresses."
  print -- ""
  print -- "## Reference classification"
  print -- ""
  print -- "- Primary non-T2 Intel / Secondary Intel-T2 / Secondary Apple silicon / Other:"
  print -- ""
  print -- "## Mac"
  print -- ""
  print -- "- Exact model identifier:"
  print -- "- CPU:"
  print -- "- GPU:"
  print -- "- Apple T2 Security Chip: absent/present/not applicable"
  print -- "- OCLP used: yes/no"
  print -- "- Exact OCLP version, if applicable:"
  print -- "- Root-patch status, or not applicable:"
  print -- "- Would this Mac otherwise be unsupported by this macOS build: yes/no/not applicable"
  print -- ""
  print -- "## iPad"
  print -- ""
  print -- "- Exact iPad model:"
  print -- "- Exact iPadOS version:"
  print -- "- Exact iPadOS build:"
  print -- ""
  print -- "## Session"
  print -- ""
  print -- "- Transport: AWDL/wireless or USB"
  print -- "- Mode: mirrored or extended"
  print -- "- Visible successful duration:"
  print -- "- Visible output confirmed: yes/no"
  print -- "- Pointer behavior:"
  print -- "- Touch behavior:"
  print -- "- Apple Pencil behavior, if tested:"
  print -- "- Image stability:"
  print -- "- Retries:"
  print -- "- Disconnect behavior:"
  print -- "- Teardown: normal/abnormal"
  print -- "- Other non-sensitive observations:"
  print -- ""
  print -- "## Privacy review"
  print -- ""
  print -- "- [ ] I manually reviewed every generated file."
  print -- "- [ ] I removed or withheld all identifying and network information."
  print -- "- [ ] I am not publicly uploading a raw sysdiagnose, full logarchive,"
  print -- "      or unreviewed collector directory."
} > "${observations}"

{
  print -- "PRIVACY REVIEW REQUIRED"
  print -- ""
  print -- "Automated filtering is not sufficient. Manually inspect every file"
  print -- "before public sharing. Unified logs can contain unexpected private"
  print -- "information even when a focused predicate is used."
  print -- ""
  print -- "Do not share serial numbers, hardware UUIDs, Apple ID/account data,"
  print -- "user names, full home paths, personal device names, SSIDs, IP or MAC"
  print -- "addresses, other network identifiers, or unrelated application data."
  print -- ""
  print -- "Do not publicly upload a complete sysdiagnose, full logarchive, raw"
  print -- "iPad sysdiagnose, or complete unreviewed collector output directory."
  print -- "This collector does not upload or compress any file."
} > "${privacy_warning}"

print -- ""
print -- "Start exactly one Sidecar session now."
print -- "Confirm visible output, keep it active for at least 30 seconds, change"
print -- "visible content, then disconnect normally."
print -n -- "After normal disconnection, press Return to finish collection: "
if ! read -r; then
  readonly eof_time=$(/bin/date -u '+%Y-%m-%d %H:%M:%S+0000')
  {
    print -- "COLLECTION INCOMPLETE"
    print -- ""
    print -- "Input ended before normal Sidecar disconnection was confirmed."
    print -- "Preserve this marker and do not classify the output as a valid reference."
  } > "${incomplete_marker}"
  [[ -f "${focused_log}" ]] || : > "${focused_log}"
  write_manifest_and_checksums "incomplete" "${eof_time}"
  trap - INT TERM HUP
  print_privacy_failure_notice
  exit 1
fi

readonly end_time=$(/bin/date -u '+%Y-%m-%d %H:%M:%S+0000')

readonly log_predicate='
(
  process == "SidecarDisplayAgent" OR
  process == "SidecarRelay" OR
  process == "avconferenced" OR
  process == "VTEncoderXPCService" OR
  process == "VCPRealtimeEncoder"
)
AND
(
  subsystem CONTAINS[c] "sidecar" OR
  eventMessage CONTAINS[c] "Sidecar" OR
  eventMessage CONTAINS[c] "ScreenSecondary" OR
  eventMessage CONTAINS[c] "iPadCompanion" OR
  eventMessage CONTAINS[c] "VCVideoStreamConfig" OR
  eventMessage CONTAINS[c] "vcMediaStreamRxPayloadType" OR
  eventMessage CONTAINS[c] "vcMediaStreamTxPayloadType" OR
  eventMessage CONTAINS[c] "vcMediaStreamTXCodecType" OR
  eventMessage CONTAINS[c] "vcMediaStreamRXCodecType" OR
  eventMessage CONTAINS[c] "vcMediaStreamVideoStreamMode" OR
  eventMessage CONTAINS[c] "BridgeEncode" OR
  eventMessage CONTAINS[c] "VideoProcessing" OR
  eventMessage CONTAINS[c] "bridge co-processor" OR
  eventMessage CONTAINS[c] "bridgeOS" OR
  eventMessage CONTAINS[c] "remote_device_copy_unique_of_type" OR
  eventMessage CONTAINS[c] "VCPCompressionSessionCreate" OR
  eventMessage CONTAINS[c] "VTCompressionSessionCreateWithOptions" OR
  eventMessage CONTAINS[c] "VideoTransmitter_CreateHandle" OR
  eventMessage CONTAINS[c] "EncCreateHandle" OR
  eventMessage CONTAINS[c] "VTEncoderXPCService" OR
  eventMessage CONTAINS[c] "VCPRealtimeEncoder" OR
  eventMessage CONTAINS[c] "AppleGVA" OR
  eventMessage CONTAINS[c] "request_hw" OR
  eventMessage CONTAINS[c] "usage 42" OR
  eventMessage CONTAINS[c] "payload" OR
  eventMessage CONTAINS[c] "codec type" OR
  eventMessage CONTAINS[c] "pixel format" OR
  eventMessage CONTAINS[c] "dimensions" OR
  eventMessage CONTAINS[c] "tile" OR
  eventMessage CONTAINS[c] "target" OR
  eventMessage CONTAINS[c] "H.264" OR
  eventMessage CONTAINS[c] "HEVC" OR
  eventMessage CONTAINS[c] "keyframe" OR
  eventMessage CONTAINS[c] "key frame" OR
  eventMessage CONTAINS[c] "packetiz" OR
  eventMessage CONTAINS[c] "frame" OR
  eventMessage CONTAINS[c] "packet" OR
  eventMessage CONTAINS[c] "bytes" OR
  eventMessage CONTAINS[c] "RTP" OR
  eventMessage CONTAINS[c] "RTCP" OR
  eventMessage CONTAINS[c] "FIR" OR
  eventMessage CONTAINS[c] "timeout" OR
  eventMessage CONTAINS[c] "retry" OR
  eventMessage CONTAINS[c] "disconnect" OR
  eventMessage CONTAINS[c] "teardown" OR
  eventMessage CONTAINS[c] "SidecarErrorDomain" OR
  eventMessage CONTAINS[c] "VCPEnc" OR
  eventMessage CONTAINS[c] "-18" OR
  eventMessage CONTAINS[c] "-401" OR
  eventMessage CONTAINS[c] "-12902"
)
'

if /usr/bin/log show \
  --style compact \
  --timezone UTC \
  --info \
  --debug \
  --start "${start_time}" \
  --end "${end_time}" \
  --predicate "${log_predicate}" \
  2> "${log_error_detail}" |
  redact_stream > "${focused_log}"; then
  /bin/rm -f "${log_error_detail}"
else
  {
    print -- "LOG QUERY FAILED"
    print -- ""
    print -- "The bounded focused unified-log query failed."
    print -- "Partial SIDECAR-REFERENCE.log output, if any, has been preserved."
    print -- "This output is not a complete reference capture."
    print -- ""
    print -- "Redacted command diagnostic:"
    redact_stream < "${log_error_detail}"
  } > "${error_marker}"
  /bin/rm -f "${log_error_detail}"
  write_manifest_and_checksums "log-query-failed" "${end_time}"
  print_privacy_failure_notice
  exit 1
fi

write_manifest_and_checksums "complete" "${end_time}"
trap - INT TERM HUP

print -- ""
print -- "Collection complete: ${output_dir}"
print -- "Complete HUMAN-OBSERVATIONS.md and manually inspect every file."
print -- "Do not upload this directory without completing the privacy review."
