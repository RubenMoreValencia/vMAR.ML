# Security policy — vMAR.ML

## Scope

`vMAR.ML` is research software: an experimental native C23 library, FFI
and source-first Python consumer. Its FFI handle registry is currently
single-threaded. Do not load untrusted native binaries or supply
unvalidated pointers from third-party foreign-function consumers.

## Reporting a vulnerability

If the GitHub repository has **private vulnerability reporting** enabled,
use that feature. Otherwise, contact the maintainer privately through a
verified channel listed on the repository owner's public profile. Do not
publish exploit details or credentials in a public issue.

No security response service-level agreement, commercial support,
embargo timeline or stable ABI guarantee is implied by this research
release. Document a reproducible minimal case and affected versions where
safe to do so.

## Distribution safety

- Verify the project source and native library for your specific OS/CPU.
- Build from inspected source; do not download shared libraries from
  arbitrary search directories.
- Protect experimental datasets and local evidence paths before sharing.
- Report memory-safety problems with available sanitizer results and
  exact build flags, without including confidential data.
