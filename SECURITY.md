# Security

## What to expect

Dexmite does not verify bytecode, and the Windows program has no sandbox. **A malicious APK can take over the Windows account that opens it.** Only open apps you trust. This is a known limit, so please do not report it as a vulnerability.

In the browser, an app runs inside WebAssembly and can only draw pixels, read the clock and write log text.

## What to report

- A way for an app to escape the WebAssembly build or run script on the website
- A problem in the release files or the build pipeline

Report it privately through [a security advisory](https://github.com/nodezio-hq/dexmite/security/advisories/new). Please do not open a public issue. Only the latest release gets fixes.
