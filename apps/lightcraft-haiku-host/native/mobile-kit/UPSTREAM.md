# air/OS Mobile Kit

`MobileKit.h` is Mobile Kit version 3 from the air/OS Haiku fork, under the
MIT license (see the header). A pinned copy lets the host build with Haiku
SDKs that predate Mobile Kit; the kit is header-only.

[Upstream header at fd6760e](https://github.com/airos-works/haiku/blob/fd6760ec84510e306821b638fffeb90de5fc1ca6/headers/os/MobileKit.h):
the window skin is kept in a Haiku TLS slot (`tls_allocate`), not a
`thread_local`. runtime_loader has no static TLS block, and in a Rust PIE a
`thread_local` became a `TPOFF64` relocation (the app fails to load) or an
`%fs:-4` local-exec access (memory below the TLS slot array is overwritten).
Check a build with `readelf -rW BIN | grep TPOFF64` and
`objdump -d BIN | grep '%fs:'`.
