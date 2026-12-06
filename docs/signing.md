# Code signing with SignPath Foundation

SignPath Foundation signs open-source Windows releases for free. The certificate is issued to SignPath Foundation, and Windows shows it as the publisher. Signed builds stop the SmartScreen "unknown publisher" warning (once the certificate has built up reputation) and make Defender false positives much rarer.

## Requirements (already met in this repository)

* OSI-approved license: GPL-3.0 (`LICENSE`).
* The software is built on CI from the public repository: `.github/workflows/release.yml` (GitHub Actions). SignPath signs only artifacts that come from such a build.
* A code signing policy on the project page: README › "Code signing policy" (team roles, privacy policy).
* Only the project's own binaries are signed: `MatryoshkaV2.exe` and the installer. Qt, MediaInfo and libmpv are not signed with this certificate.

## Steps

1. **Make the repository public** on GitHub (Settings › General › Danger Zone › Change visibility). SignPath reviews only public projects.
2. **Apply** at <https://signpath.org/apply> with:
   * Project name and URL: MatryoshkaV2, `https://github.com/crucifythemadness/MatryoshkaV2`
   * License: GPL-3.0
   * Build system: GitHub Actions, workflow `.github/workflows/release.yml`
   * The link to the README section "Code signing policy".

   The review can take a few days to a few weeks.
3. **After approval**, SignPath sets up the project in its web app. There, connect the GitHub repository (trusted build system "GitHub.com") and check that:
   * the project has two **artifact configurations** with the slugs `exe` (a ZIP containing `MatryoshkaV2.exe`: sign the PE file) and `installer` (a ZIP containing `MatryoshkaV2-*-setup.exe`). GitHub Actions artifacts always arrive as ZIP files.
   * a **signing policy** (e.g. `release-signing`) requires manual approval.
4. **In GitHub** (repository Settings › Secrets and variables › Actions):
   * Secret `SIGNPATH_API_TOKEN`: the API token of a SignPath CI user with submitter rights.
   * Variable `SIGNPATH_ORGANIZATION_ID`: the organization ID from SignPath.
   * Variable `SIGNPATH_PROJECT_SLUG`: e.g. `MatryoshkaV2`.
   * Variable `SIGNPATH_POLICY_SLUG`: e.g. `release-signing`.

   Once `SIGNPATH_ORGANIZATION_ID` is set, the workflow signs automatically. Without it, it builds unsigned packages.
5. **Release a signed version:** bump the version in `CMakeLists.txt`, commit, and push a tag (`git tag v1.0.1`, `git push origin v1.0.1`). The workflow builds, then waits for each signing request; approve both in the SignPath web app (exe first, then the installer). Download the artifact `MatryoshkaV2-windows` from the workflow run and attach the files to the GitHub release.
6. Remove the "not code-signed yet" notes from the README and the user guide (chapter 1).

## Notes

* The app's version must change for every signed release; SignPath keeps a record of every signed file.
* Locally built packages (`scripts\deploy-windows.ps1`) stay unsigned; only CI builds can be signed.
