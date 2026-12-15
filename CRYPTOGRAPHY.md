# How Ro-ASD MediaWriter verifies images

Every Ro-ASD release comes with a `SHA256SUMS` file and its signature, `SHA256SUMS.asc`.

1. **Signature.** The app checks `SHA256SUMS.asc` with `gpgv` against the Ro-ASD metadata public key built into the app (`src/app/data/keys/ro-asd-metadata.gpg`). On Linux it uses `/usr/bin/gpgv`; on Windows it uses the `gpgv.exe` shipped next to the app (or an installed GnuPG).
2. **Download.** While the ISO downloads, the app computes its SHA-256 and compares it to the signed `SHA256SUMS`. A mismatch stops the process.
3. **Write.** After writing, the app reads the drive back and compares the written bytes to the same SHA-256.

Local disk images that you pick yourself are not signed by Ro-ASD; the app writes them as they are.
