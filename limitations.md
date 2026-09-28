# Limitations

`esp-pqc` is a preview project. This page collects what the component does not
do yet, and the costs that come with the things it does do, so you can judge
whether it fits your product before you build on it.

For the numbers behind these points, each example README reports time, cycles,
heap and stack from a real run on hardware.

## The algorithms run in software

Current Espressif silicon has no accelerator for post-quantum lattice
mathematics. ML-KEM and ML-DSA execute on the CPU, spending cycles and RAM that
a hardware-accelerated RSA or ECDSA operation would not.

Side-channel resistance therefore depends entirely on the upstream liboqs and
mbedTLS implementations, and on how your application calls them. Neither
library is hardened against an attacker with physical access to the device. If
your threat model includes fault injection or power and electromagnetic
analysis, do a risk assessment before shipping.

The classical half of the hybrid is unaffected: SHA-256 still runs on the SoC
SHA engine, and Secure Boot V2 signature verification still uses the RSA or
ECDSA accelerator.

## APIs and Kconfig names change between releases

Internal APIs and `CONFIG_*` symbol names are still moving. A build that works
against `main` today can fail to configure against `main` next month.

Pin your project to a release tag if you need reproducible builds, and read the
release notes before moving to a newer one. Track `main` only if you want the
newest work and can absorb the churn.

## Bootloader verification is experimental

[`pqc_boot_verify`](examples/pqc_boot_verify/) shows how a post-quantum
signature check is hooked into the second stage bootloader. It is a
proof of concept for measuring cost, not a production trust model.

In particular:

* **No eFuse-backed key storage.** The trusted ML-DSA public key is compiled
  into the bootloader image. It is not held in eFuse the way a Secure Boot V2
  key digest is.
* **No hardware key revocation.** There is no post-quantum equivalent of the
  Secure Boot V2 key revocation scheme, so a compromised post-quantum key
  cannot be retired in silicon.
* **The ROM is unchanged.** The mask ROM still verifies the bootloader with
  classical cryptography, fixed at manufacture. The post-quantum check begins
  one step later, at the bootloader, so the root of trust itself stays
  classical.
* **Fewer targets.** The example supports ESP32-C3, ESP32-C5 and ESP32-C6,
  while the component itself builds for a wider set of chips.

## It costs flash, RAM and boot time

Post-quantum verification in the bootloader is not free. The example README
covers this in detail; the shape of it is:

* An extra signature block is appended to the application image, on top of the
  Secure Boot V2 signature sector.
* Verification adds boot latency on every reset, because ML-DSA runs in
  software while the classical check does not.
* The bootloader has to find working memory somewhere. The default TLSF heap
  strategy lowers the application's static link budget by about 22 KB; the
  stack strategy costs about 110 KB. `PQC_MLD_REDUCE_RAM` trades speed for RAM
  and is enabled by default.

These are compile-time link budgets, not runtime loss. An application that
allocates dynamically is unaffected. One whose static `.bss` and `.data` exceed
the reduced ceiling will fail to link.

## Post-quantum messages are larger

Post-quantum keys, ciphertexts and signatures are much larger than their
classical counterparts, and TLS handshakes grow accordingly. A hybrid key share
is over a kilobyte where X25519 alone is 32 bytes, and an ML-DSA-65 certificate
chain runs to several kilobytes.

This matters on metered or constrained links such as cellular IoT, low-rate
Wi-Fi and mesh networks, and on devices that open TLS connections often. The
Hybrid KEM profile in [`esp_hybrid_tls`](examples/esp_hybrid_tls/) exists for
this case: it protects session secrecy against recorded traffic without paying
for post-quantum certificates.

## Private keys are yours to protect

Post-quantum private keys are signing credentials and deserve the same handling
as any other. Generate and store them in a hardware security module or an
encrypted vault, and keep them off developer machines and build logs.

The keys and certificates under `examples/` are for testing only. Never reuse a
demonstration key in a product, and never publish a private key.

## Classical requirements still apply

Hybrid means both halves have to be right. The Secure Boot V2 side keeps all of
its existing constraints, including target-specific ones such as using RSA-3072
as the classical partner on the ESP32-C5, pending hardware updates.

Post-quantum cryptography is added alongside your existing security design. It
does not replace flash encryption, secure storage, a correct key lifecycle, or
the rest of it.

## Where to read more

| Document | What it covers |
|---|---|
| [README](README.md) | Component layout, adding the dependency, supported targets. |
| [liboqs README](components/liboqs/README.md) | Algorithm catalogue, every `CONFIG_LIBOQS_*` option, heap and stack behaviour. |
| [`esp_hybrid_tls`](examples/esp_hybrid_tls/) | The three TLS profiles, handshake sizes, server setup. |
| [`pqc_boot_verify`](examples/pqc_boot_verify/) | Key generation, signing, memory strategies, measured costs. |

If something here is out of date or you hit a limitation that is not listed,
please open an issue.
