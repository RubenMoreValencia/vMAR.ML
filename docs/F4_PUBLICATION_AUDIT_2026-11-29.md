# vMAR.ML — pre-publication audit after F4.1 and F4.2 source preparation

**Date:** 29 November 2026. **Updated decision:** MIT-licensed SOURCE FOLDER
PREPARED for owner-reviewed GitHub upload; public package releases on
PyPI/CRAN remain NOT READY.
**Research software:** Rubén Alexander More Valencia, DSNeuralRNAS.
This is a technical status report, not authorization to create, push or
publish repositories, releases, packages or binaries.

## 1. Public repository verification

- Previously supplied account: `https://github.com/RubenMoreValencia`.
- A direct GitHub API metadata lookup of
  `RubenMoreValencia/vMAR.ML` returned **404 NOT_FOUND** on 29 November 2026.
  A repository search did not find that public name. This does **not** prove
  the repository is absent: it may be private, renamed or inaccessible.
- No upstream git remote, release tag, public package URL or exact public
  repository name was verified. No public write or tag was attempted.
- Before public release, Rubén must confirm the exact repository URL,
  account ownership, visibility and whether to publish a source snapshot
  or use a pre-existing version-controlled repository.

## 2. What is actually validated

| Scope | Status | Evidence/limitation |
| --- | --- | --- |
| F3 M01–M05 observational/evaluative C23 | CLOSED on researcher-provided evidence | M05 historical R–C23 7 cases, no intervention |
| F4.1 fixed-width C FFI | MACOS FUNCTIONAL AND INSTALL GATES PASS | AppleClang CTest 7/7, Make 6/6, dylib and exports, CMake stage static/shared/header/targets, R M05 exit 0 |
| F4.1 integrity record | REPORTED | `evidencia/F4_1/10-sha256.txt` eight files; digest values themselves not received |
| F4.2 Python source consumer | LINUX AND MAC FUNCTIONAL PASS | Python 3.12/Linux and Python 3.13.0/macOS; seven `unittest`, seven `pytest`, two examples, CTest 7/7, Make 6/6, M05 independent R exit 0 |
| F4.2 integrity record | PENDING ON MAC | `evidencia/F4_2/12-sha256.txt` not generated yet; helper included to produce 18 entries |
| F4.2 Python developer wheel (wrapper only) | LOCAL BUILD/INSTALL PASS | `py3-none-any` built and tested in Linux; still requires an externally supplied native library |
| F4.2 Python distributable with embedded native library | NOT BUILT | no platform-tagged native wheels |
| F4.3 separate R `.Call` consumer | NOT IMPLEMENTED | independent R historical oracle is not an R binding |
| CI workflow | PREPARED, NOT EXECUTED REMOTELY | `.github/workflows/ci.yml` includes Linux/macOS and Python 3.10/3.13; first GitHub run pending |
| Clean-machine replay | SOURCE ZIP TESTED LOCALLY | clean C23/Python source-archive reconstruction on Linux; public repository clone pending |

Passing the F4.1 ABI/FFI smoke **does not mean a stable ABI**. The native
registry is single-threaded and the cross-platform compatibility matrix,
including CPython and native CPU variants, remains open. The Python layer
serializes its own calls; C/R clients do not share that lock.

## 3. Resolved and remaining decisions before uploading source

1. **License RESOLVED:** Rubén explicitly selected **MIT** for this authored
   software. `LICENSE` and `python/LICENSE` reproduce the standard text;
   `pyproject.toml` and `CITATION.cff` declare MIT. MIT does **not** imply
   relicensing external historical R files, independent books or datasets.
   Confirm rights to any subsequently added third-party contributions.
2. **Repository identity:** confirm `owner/repository`, public/private
   visibility, attribution and whether F3/F4 snapshots are allowed to be
   distributed. Direct 404 is not permission to create anything.
3. **Citation and scientific scope:** review `CITATION.cff` draft, final
   descriptive abstract, software author, links/DOIs if real and verified,
   and the distinct observational semantics of M05.
4. **Version and stability:** CMake 0.1.0, FFI ABI1.0 development and Python
   `0.1.0.dev1` must not be presented as one stable, universally portable
   release. Record compatibility policy and changelog, then tag only after
   approved full acceptance.
5. **Evidence:** retain exact code revision, platform/compiler, CTest and
   Make logs, Python environment, independent R outputs and full SHA values.
6. **Documentation/governance:** both READMEs, MIT, draft citation, changelog,
   contribution/security policies, GitHub upload guide, evidence helper and
   a CI workflow are now present. A verified vulnerability contact,
   dependency attributions, workflow run and full release reference remain
   subject to maintainer review.

The researcher has approved source-folder preparation with MIT and will
upload it personally. **GitHub source hosting and publishing binary packages
are different milestones**; the latter requires stronger platform and
installation evidence than the current developer source snapshot.

## 4. Separate gates for GitHub, Python and R

| Target | Necessary extra checks | Release status |
| --- | --- | --- |
| GitHub source repository | owner-confirmed destination, MIT, citation/provenance; inspect source tree; first CI workflow run | READY FOR OWNER REVIEW/UPLOAD |
| Python developer install | matching native dylib/so, ABI handshake, pytest, examples, R oracle | PASS on Mac Python 3.13.0; other versions not yet certified |
| PyPI / platform wheels | named-distribution availability, license, bundled compatible native binaries with correct platform tags, clean installation tests and publishing credentials policy | NOT READY |
| CRAN/R package | F4.3 `.Call`, externalptr lifecycle, routine registration, roxygen2, `testthat`, `R CMD check` | NOT READY |
| Remote HTTP API | different product/service, auth, transport, deployment and security contracts | OUT OF SCOPE |

PyPI's recommended secure publisher flow is OIDC/trusted publishing, but
it is only relevant after an authorized repository and tested wheel pipeline
exist. There is no need to collect or store a token in the source tree.

## 5. Recommended staged publication sequence

1. Complete the missing F4.2 SHA record with `scripts/generate_sha_f4_2.sh`;
   preserve already confirmed Mac/Python and historical R test outputs.
2. Confirm GitHub repository URL and visibility. MIT has been approved.
3. Audit `README.md`, `README.es.md`, `CHANGELOG.md`, `CITATION.cff`,
   `docs/PUBLICATION_READINESS.md` and example outputs; supply any missing
   researcher-approved metadata.
4. Perform a fresh repository clone/build and verify archive SHA, header
   ABI and native loader on at least the tested platforms.
5. The researcher may upload the reviewed MIT source folder himself.
   No assistant-side GitHub mutation, tag or release has occurred.
6. Only after packaging native `.dylib`/`.so` into platform-matched wheels
   and clean-install tests consider PyPI; R package release stays F4.3+.

## 6. Official sources used to verify release assumptions

- GitHub, license selection:
  https://docs.github.com/en/repositories/managing-your-repositorys-settings-and-features/customizing-your-repository/licensing-a-repository
- GitHub, release management:
  https://docs.github.com/en/repositories/releasing-projects-on-github/managing-releases-in-a-repository
- PyPA `pyproject.toml` and binary distributions:
  https://packaging.python.org/en/latest/specifications/pyproject-toml/
  https://packaging.python.org/en/latest/specifications/binary-distribution-format/
- PyPI publishing and trusted publishers:
  https://docs.pypi.org/publishing/publishing-to-pypi/
- Python `ctypes`:
  https://docs.python.org/3/library/ctypes.html

**Remaining owner review before upload:** verify the actual repository,
visibility, attribution and any externally contributed code. The license is
**MIT**, as explicitly authorized by Rubén. Public PyPI/CRAN distribution
requires separate later approval and validation.
