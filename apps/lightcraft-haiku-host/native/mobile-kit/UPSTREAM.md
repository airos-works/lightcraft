# air/OS Mobile Kit

`MobileKit.h` is an unmodified copy of [Mobile Kit version 5](https://github.com/airos-works/haiku/blob/0459e1915a34b0e9870cb8d9a36d58445337d528/headers/os/MobileKit.h)
from the air/OS Haiku fork. Pinning the header keeps the native controls
consistent across SDKs, including those that predate Mobile Kit.

Mobile Kit adapts outlines from [Material Design Icons 7.4.47](https://github.com/Templarian/MaterialDesign-SVG/tree/v7.4.47)
by Pictogrammers and contributors to Haiku BShape paths. The
outlines are licensed under Apache 2.0. The rest of the header is
distributed under the MIT license.

Keep the upstream use of a Haiku TLS slot in `Detail::ThreadSkin()`.
Static thread-local storage can produce relocations that Haiku's loader
cannot resolve in a Rust executable. Check x86_64 builds with
`readelf -rW BIN | grep TPOFF64` and `objdump -d BIN | grep '%fs:'`.
