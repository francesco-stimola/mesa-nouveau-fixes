<div align="center">

  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="assets/logo-dark.png">
    <source media="(prefers-color-scheme: light)" srcset="assets/logo-light.png">
    <img alt="mesa-nouveau-fixes" src="assets/logo-light.png" width="62%">
  </picture>

### Hardware video decoding in Firefox and Brave on older NVIDIA GPUs

**Mesa fixes for nouveau, GeForce 8 to 700 series: VA-API that browsers can use, H.264 and most VC-1 pictures that match software decoding, MPEG-2 within the standard's tolerance, no GPU errors on video playback, and GTK 4 menus that draw correctly. On every GPU nouveau runs OpenGL on, from the GeForce FX on: texture clears that work.**

[![Checks](https://github.com/francesco-stimola/mesa-nouveau-fixes/actions/workflows/checks.yml/badge.svg)](https://github.com/francesco-stimola/mesa-nouveau-fixes/actions/workflows/checks.yml)
[![Latest release](https://img.shields.io/github/v/release/francesco-stimola/mesa-nouveau-fixes?sort=semver&label=release)](https://github.com/francesco-stimola/mesa-nouveau-fixes/releases/latest)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)
[![Mesa](https://img.shields.io/badge/Mesa-25.2%20%7C%2025.3%20%7C%2026.1%20%7C%2026.2%20%7C%20main-green.svg)](#patches)
<br>
[![PPA for Ubuntu 24.04](https://img.shields.io/badge/dynamic/json?url=https%3A%2F%2Fapi.launchpad.net%2Fdevel%2F~francesco-stimola%2F%2Barchive%2Fubuntu%2Fmesa-nouveau-fixes%3Fws.op%3DgetPublishedSources%26source_name%3Dmesa%26exact_match%3Dtrue%26status%3DPublished%26distro_series%3Dhttps%3A%2F%2Fapi.launchpad.net%2Fdevel%2Fubuntu%2Fnoble&query=%24.entries%5B0%5D.source_package_version&label=PPA%2024.04&color=E95420&cacheSeconds=3600)](https://launchpad.net/~francesco-stimola/+archive/ubuntu/mesa-nouveau-fixes)
[![PPA for Ubuntu 26.04](https://img.shields.io/badge/dynamic/json?url=https%3A%2F%2Fapi.launchpad.net%2Fdevel%2F~francesco-stimola%2F%2Barchive%2Fubuntu%2Fmesa-nouveau-fixes%3Fws.op%3DgetPublishedSources%26source_name%3Dmesa%26exact_match%3Dtrue%26status%3DPublished%26distro_series%3Dhttps%3A%2F%2Fapi.launchpad.net%2Fdevel%2Fubuntu%2Fresolute&query=%24.entries%5B0%5D.source_package_version&label=PPA%2026.04&color=E95420&cacheSeconds=3600)](https://launchpad.net/~francesco-stimola/+archive/ubuntu/mesa-nouveau-fixes)

[Fixes](#fixes) · [Results](#results) · [Patches](#patches) · [GPUs](#which-gpus-need-which-patches) · [Install](#install) · [Setup](#setup)

</div>

---

nouveau can decode H.264, MPEG-2 and VC-1 in hardware on GeForce 8 (G84 and
later) to GeForce 700 (Kepler) GPUs. `mpv --hwdec=vaapi-copy` works, but
browsers never use it, every video start fills the kernel log with GPU
errors, and some H.264, MPEG-2 and VC-1 videos come out wrong. These patches fix
that, a GTK 4 bug on GeForce 8 to 300 GPUs, and `glClearTexImage`, which
since Mesa 25.2 clears textures wrongly on every GPU nouveau runs OpenGL on,
from the GeForce FX on. Interlaced VC-1 now decodes on the GPU on GT21x
and Fermi (GF100–GF116) GPUs; on other GPUs it plays on the CPU until
someone tests it there
([0015](#0015--interlaced-vc-1-comes-out-wrong)).

## Fixes

Each fix on a GeForce GT 240M (GT216, VP4). Unless the text says otherwise,
the left side is a driver with every patch but that one, the right side one
with all of them. Video panels are frames the GPU decoded; terminal panels
show the commands' output, shortened
([how they are made](assets/src/before-after)).

### Video in the browser

#### 0002 · Firefox decodes on the CPU

Firefox and Chromium only take decoded frames through
`vaExportSurfaceHandle`. nouveau decoded into interlaced buffers, with the
two fields in separate layers; no DRM PRIME layout describes that, so Mesa
refused to export them. Firefox falls back to software decoding, which an
older CPU cannot sustain at 1080p, and `mpv --hwdec=vaapi` needs a
conversion.

0002 gives nouveau's decoders progressive buffers, which the VA frontend
exports as it does for the other Mesa drivers. On VP3 to VP5
the video post-processor (PPP) writes the whole frame straight into them:
bit 4 of its method 0x700 selects field output, and 0002 clears it for
progressive buffers. On VP2 each buffer keeps an interlaced one for the
decoder, which a shader on the 3D engine weaves into it after each
picture; on a GeForce 9800 GT that costs no measurable time. On GF100 and
later GPUs video buffers can also be created with modifiers, which
GStreamer's VA plugin asks for once surfaces can be exported. 0002 is three
commits of
[!46660](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/46660)
in Mesa's review, which also carries 0022 to 0029. **MrNoname3** tested
VP2 on a GeForce 9800 GT, and VP3 to VP5 on a GeForce 210 and a GeForce
GT 520M; Łukasz Wojniłowicz tested VP2 on a G96, and Youssef Mahmoud
the modifiers on a GK104. Up to 1.10.0, 0002 made a progressive copy of
each surface in the VA frontend instead; on the GT 240M both give the same
frames and the same Firefox CPU use. The old 0002 stays on the
[`legacy`](https://github.com/francesco-stimola/mesa-nouveau-fixes/tree/legacy)
branch, with the rest of 1.10.0.

<p align="center">
  <img src="assets/firefox-export.gif" width="100%"
       alt="Firefox decoder log. Without 0002: vaExportSurfaceHandle fails and Firefox decodes 472 frames on the CPU in 20 seconds, some of them late. With 0002: 479 frames decoded on the GPU, none on the CPU.">
</p>

<a id="0022-0028--h264-on-vp2"></a>

#### 0022–0028 · H.264 on VP2 goes wrong, hangs the GPU or plays too slowly, by **MrNoname3**

**These seven patches are MrNoname3's work.** **MrNoname3** found the bugs in
the VP2 decoder (`nv84_*`, GeForce 8 and 9 and GT200 GPUs), fixed them and
tested the fixes on a GeForce 9800 GT (G92), with these patches on Mesa
25.2, 26.0 and main:

- 0022: the rings were cleared through a surface on the stack with fields
  left unset, which gave `DATA_ERROR INVALID_BITFIELD` at decoder
  creation;
- 0023: a decoder was destroyed without waiting for the video engines, as
  0006 fixes for VP3 to VP5; the BSP engine could hang;
- 0024: a picture could get the motion-vector slot of a reference still in
  use: 27 to 53 frames wrong in three clips;
- 0025: the mbring clear wrote 4760 rows whatever the buffer's size, so a
  720p video with 3 references ended in an `RT_FAULT` and a PGRAPH hang;
- 0026: parts of the vpring were left uncleared, and about 1 decoder start
  in 40 mixed up the fields;
- 0027: references changed places in the reference tables at every
  picture, so B pictures with temporal direct prediction came out wrong,
  1699 of 1800 frames in one clip: the bug 0005 fixes on VP3 to VP5;
- 0028: the CPU waited for each frame to go through PBSP and then PVP2
  before it queued the next, so the two engines never worked at once and
  1080p30 could not keep up. Frames now cycle through three slots, each
  with its own buffers and semaphore: PBSP parses a frame while PVP2
  reconstructs the one before, and the 3D engine waits on the slot's
  semaphore before it weaves the fields.

With all seven, nine H.264 clips at 720p and 1080p, two with temporal
direct prediction and some with up to 16 references, match software
decoding frame for frame, with no GPU errors. **MrNoname3**'s 1080p decoding
speeds on the 9800 GT, with the frames kept in VA surfaces:

| Clip | Without 0028 | With 0028 |
|---|---|---|
| h264-1080 (30 fps) | 26.5 fps | **47.4 fps** |
| h264-1080-25 | 27.3 fps | **48.4 fps** |
| bbb-1080-ref4 | 26.1 fps | **46.2 fps** |

On a G96, Łukasz Wojniłowicz decoded two minutes of Big Buck Bunny at 1080p
with all seven and 0002, and no frame differs from software decoding.

All seven are in review in
[!46660](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/46660),
with **MrNoname3** as their author.

There are no before/after GIFs for 0022 to 0028: **MrNoname3** kindly
contributed them after trying this repository on a GeForce 9800 GT (G92,
VP2), and there is no VP2 card here to record them.

#### 0035 · H.264 with several slices turns green on VP2, by **MrNoname3**

An encoder can split each H.264 picture into slices. VP2's bitstream engine
takes the number of slices next to the size of the bitstream, and nouveau
always gave it 1: it decoded the first slice and left the rest of the
picture green. Stock Mesa has the bug too. parisnas-hub saw it in Amazon
Luna, in Firefox and Chrome on a GeForce 8400M GT (G86), and reported it
with a script that reproduces it
([issue #13](https://github.com/francesco-stimola/mesa-nouveau-fixes/issues/13)).
**MrNoname3** found the slice count in a trace of NVIDIA's 340 driver, and
0035 passes it. On the 9800 GT, frames that differ from software decoding
([check 24](docs/TESTING.md#24-h264-with-several-slices-decodes-on-vp2-0035)):

| Clip | Without 0035 | With 0035 |
|---|---|---|
| Baseline 720p and High 1080p, 1 slice | 0 of 60 | 0 of 60 |
| Baseline 480p and 720p, 4 slices | 60 of 60 | **none** |
| Main 720p with B frames, 3 slices | 60 of 60 | **none** |
| High 1080p with B frames, 8 slices | 60 of 60 | **none** |
| High 1080p MBAFF, 4 slices | 60 of 60 | **none** |
| Field pictures with 7 slices each, CVNLFI1_Sony_C and CVNLFI2_Sony_H | 17 of 17 | **none** |

parisnas-hub confirmed the fix on the 8400M GT, from the PPA: clips with 4
and 8 slices match software decoding, and Luna's picture is clean in Firefox
and Chrome.

VP3 to VP5 already got the slice count and are not affected.

#### 0003 · Hardware decoding stops when a clip loops

Firefox creates a new decoder when a clip loops or the user seeks. Deleting
the old decoder's engine objects passes the channel id where the DRM fd
belongs, so the objects leak, and the next decoder in the same process fails
with `-EEXIST`: Firefox turns hardware decoding off for that video. Every
nouveau GPU is affected since Mesa 24.1.

<p align="center">
  <img src="assets/firefox-loop.gif" width="100%"
       alt="Firefox decoder log of a 10-second clip playing in a loop. Without 0003: 300 frames on the GPU, then the new decoder fails and 569 frames are decoded on the CPU. With 0003: 1040 frames on the GPU in 38 seconds.">
</p>

#### 0036 · Chrome can't start hardware decoding, by **Arkadi Shishlov**

Closing the VA driver leaves its device object behind in the kernel, which
names it after its address in the process. When the driver is opened again on
the same DRM file and gets the same address, the kernel refuses it with
`-EEXIST` and `vaInitialize()` fails with "resource allocation failed":
Chrome on parisnas-hub's GeForce 8400M GT then decodes on the CPU
([issue #13](https://github.com/francesco-stimola/mesa-nouveau-fixes/issues/13)).
0036 deletes the object. Arkadi found it with a game that recreates its GBM
device when the resolution changes, on a GeForce FX 5200. Every nouveau GPU
is affected ([check 25](docs/TESTING.md#25-the-va-driver-opens-again-on-the-same-file-0036)).

#### 0011 · Brave decodes on the CPU on Kepler

Chromium-based browsers such as Brave, and Electron apps such as Discord,
import each decoded frame as one NV12 buffer through GBM. nvc0, the driver
for GF100 and later GPUs, works out the tiling of such a buffer from the
block size of its format, which NV12 does not have, so it accepted only
linear NV12 buffers and rejected the tiled frames it exports itself. The GPU
process kept restarting and playback fell back to software decoding. 0011
takes the tiling from the format of the first plane. Firefox and mpv import
the two planes separately and were not affected, nor were GeForce 8 to 300
GPUs. Youssef Mahmoud reported this on a GK104 and tested the fix
([issue #2](https://github.com/francesco-stimola/mesa-nouveau-fixes/issues/2)).
Kush Chandak confirmed it on a GT 710 (GK208B), where the import failed in
`eglCreateImage` instead: 582 failures in 15 seconds and a garbled picture
before, none and a correct picture with 0011
([issue #1](https://github.com/francesco-stimola/mesa-nouveau-fixes/issues/1#issuecomment-6597693583)).
Below, Brave's logs on the GK104, with the other ten patches and with all
eleven.

<p align="center">
  <img src="assets/brave-import.gif" width="100%"
       alt="Brave's log on a Kepler GK104. Without 0011: gbm_bo_import returns nullptr, the frame buffer cannot be created and the GPU process restarts, 3 times in 4 seconds, then the video plays with software decoding. With 0011: no such errors, and brave://media-internals shows VaapiVideoDecoder as a hardware decoder.">
</p>

#### 0016 · GStreamer warns about a driver bug

When a player exports a decoded frame, the VA driver describes each buffer
it hands over, size included. nouveau always gave a size of 0, so
GStreamer's VA plugin, which passes frames to players such as Clapper this
way, warns `driver bug: fd size (…) is bigger than object descriptor size
(0)` for every plane of every frame, then reads the size from the buffer
itself. Playback works either way, but other programs may rely on the
size. 0016 reports the real one. Below,
[`tests/va-export-size.c`](tests/va-export-size.c), which exports one
surface and compares the two sizes.

<p align="center">
  <img src="assets/export-size.gif" width="100%"
       alt="A terminal running va-export-size 1920 1080. Without 0016 both objects report size 0 against 2097152 and 1114112 bytes, the warning GStreamer prints for it is shown below; with 0016 both report the same sizes as the buffers.">
</p>

#### 0034 · VP2 offers an encoder it doesn't have

VP2 only decodes, but nouveau told the VA frontend that it supports MPEG-2
and H.264 without looking at whether the question was about decoding or
encoding. So `vainfo` listed `VAEntrypointEncSlice` next to every VP2
decoding profile, and programs that look for a hardware encoder could pick
it and fail only when they create the encoder. 0034 checks the
entrypoint, as nouveau already does on VP3 to VP5. Łukasz Wojniłowicz
found the extra entries in the `vainfo` of a G96 and tested 0034 there
([check 23](docs/TESTING.md#23-vp2-lists-no-encoder-0034)). Below, that
`vainfo` before and after: on the left the patches of 5 December, without
0034; on the right Fedora's and RPM Fusion's Mesa 26.2.8 packages rebuilt
with all of them, which build different codecs.

<p align="center">
  <img src="assets/vp2-entrypoints.gif" width="100%"
       alt="vainfo on a G96. Without 0034: every MPEG-2 and H.264 profile is listed twice, with VAEntrypointVLD and with VAEntrypointEncSlice, although VP2 has no encoder. With 0034, in Fedora's package (MPEG-2) and RPM Fusion's (H.264): only VAEntrypointVLD and video processing.">
</p>

### GPU errors and freezes

<a id="0001--gpu-errors-at-every-video-start"></a>

#### 0001, 0013 · GPU errors at every video start

The VA frontend clears new surfaces with plain `pipe_surface` templates.
nv50 and nvc0 read driver fields past the end of the template, so the
render target ends up 1 line high: the kernel logs
`gr: TRAP_PROP ... SURF_HEIGHT_OVERRUN` each time a player allocates its
surfaces, and some fields are never cleared.

Since Mesa 25.2 the same mistake also breaks texture clears in OpenGL:
`glClearTexImage` reaches the same code with a template on the stack.
ANGLE clears every new WebGL texture that way, so on Kepler the GPU process
of Chromium-based browsers such as Brave crashes after a few minutes of
browsing, and clears that don't crash leave the texture unchanged.
Kush Chandak found this and tested the fix on a GeForce GT 710
([!45340](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/45340)),
with two reproducers that are now in `tests/`
([check 15](docs/TESTING.md#15-glclearteximage-clears-textures-0001)).
These clears go wrong on every GPU from G80 on, Maxwell and later
included, with or without video decoding. From Turing on (NV16x and
later), Mesa 25.2 and later run OpenGL through Zink on NVK, Mesa's Vulkan
driver, when the kernel is recent enough, and from Blackwell on always:
there 0001 and 0013 only matter with nouveau's own OpenGL driver, which
`NOUVEAU_USE_ZINK=0` selects up to Ada.

0013 goes with 0001: a cleanup Dave Airlie suggested in review, which
fills the driver surface on the stack instead of allocating one at every
clear. It changes nothing visible.

<p align="center">
  <img src="assets/video-start-traps.gif" width="100%"
       alt="Kernel log after mpv starts a video. Without 0001: SURF_HEIGHT_OVERRUN traps, 35 messages per video start. With 0001: no messages.">
</p>

##### 0012 · Texture clears on GeForce FX, 6 and 7

0012 is the same fix for nv30, the OpenGL driver of GeForce FX, 6 and 7
GPUs: since Mesa 25.2, `glClearTexImage` passes its clear hooks a template
on the stack, and they read the size, pitch and offset of the render
target past its end. As 0001 and 0013 do for nv50 and nvc0, 0012 fills a
driver surface on the stack from the template.

**Only built: no GeForce FX, 6 or 7 was at hand, so what the bug does on
them was not seen, and there is no picture of it.**

#### 0006 · Stopping a video can freeze the GPU

When a player closes its decoder while the GPU still works on the last
frames, the decoder deletes its engine objects too early. The kernel cannot
idle the decoder's channel (`failed to idle channel`), and the next video
that starts freezes the display until a reboot. The left side is the kernel
log from the day the bug was found: every run of it hangs the GPU.

<p align="center">
  <img src="assets/stopped-decoder.gif" width="100%"
       alt="Kernel log. Without 0006: failed to idle channel and warnings in g84_ectx_bind after players were closed while decoding, and the GPU stays hung. With 0006: two decodes stopped after 20 frames leave no messages.">
</p>

Arthur Koba saw the same hang on a GeForce GT 630 (GF108) each time FFmpeg
closed its decoder (`failed to idle channel`, then `SCHED_ERROR 0d`). With
0005 and 0006 the card decodes a security camera's H.264 for Frigate, and
every frame of the test clips matches software decoding.

#### ~~0020 · Joined H.264 streams tear down the decoder~~

**Dropped in December 2026**, from these patches and from Mesa
([!47149](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/47149)): with 0006 recreating the decoder is safe, and no real
stream was found that needs the change. The text and measurements below
stay as a record.

When a new SPS changes the number of reference frames, as where two H.264
streams are joined or an adaptive stream switches between two versions,
the VA frontend destroyed the decoder and created a new one, also when the
stream needed fewer references than before. With 0006 that is safe and
costs 16–17 ms at 1080p on the GT 240M each time; without 0006 each
teardown may hang the GPU, since the decoder may still be working. 0020
recreated the decoder only when more references were needed. 0006 stays
the real fix; 0020 removed one more way to hit the bug. It changed VA frontend
code that every Mesa driver runs, VP2 included, and was tested on VP4 only.
Below, 20 joined 1080p parts whose reference count changes 19 times; the
left side is release 1.9.0, which also lacks 0019 and 0021, both MPEG-2
only.

<p align="center">
  <img src="assets/h264-joined.gif" width="100%"
       alt="Two terminals decoding 20 joined 1080p H.264 parts whose reference count changes 19 times. Without 0020: 22 GPU channels against 3 with a fixed reference count, so a new decoder at each change, and 5.000 seconds, about 16 ms lost at each change. With 0020: 3 channels, the decoder is created once, and 4.696 seconds, no time lost.">
</p>

#### 0008 · GPU errors with YUYV and UYVY surfaces

The VA frontend clears YUYV and UYVY buffers through RGBA8 views, which hold
one block of two pixels per texel; nv50 and nvc0 size the view in pixels,
twice the buffer's width. Stock Mesa hides this, because its clears never
cover their surface (the bug 0001 fixes). With 0001 the clears write past
the end of the buffer, and the kernel logs `RT_FAULT` traps whenever a
program creates such surfaces, as mpv does when it starts.

<p align="center">
  <img src="assets/yuyv-traps.gif" width="100%"
       alt="Kernel log after uploading a YUYV frame through VA-API. Without 0008: RT_FAULT traps and a trapped write with PAGE_NOT_PRESENT. With 0008: no messages.">
</p>

### Pictures that differ from the video

#### 0005 · Blocks in moving areas of H.264 videos

On VP3 to VP5 decoders ([which GPUs](#which-gpus-need-which-patches)), B
frames that use temporal direct prediction, which YouTube's H.264 streams
use in places, are decoded wrong in every player, and the errors spread to
the frames that refer to them. The decoder names the pictures that stored
motion vectors point to by their position in the reference list, and
players reorder that list at every reference frame. Below, Big Buck Bunny as
YouTube serves it in H.264 720p60.

<p align="center">
  <img src="assets/h264-blocks.gif" width="100%"
       alt="Flowers in Big Buck Bunny as the camera moves. Without 0005 blocks appear in the moving areas and spread from frame to frame; with 0005 the picture is clean.">
</p>

#### 0010 · Interlaced H.264 breaks up

Streams that mix field pictures with MBAFF frames, as TV broadcasts do,
decode into blocks and garbage on VP3 to VP5: the decoder is told that every
picture of such a stream is MBAFF coded, field pictures included. VP2
decoders also take the flag from the stream's SPS, in their own code
(`nv84_video_bsp.c`, `nv84_video_vp.c`), which 0010 leaves as it is;
whether that goes wrong there is not tested. Below, an interlaced
conformance stream.

<p align="center">
  <img src="assets/h264-interlaced.gif" width="100%"
       alt="A crane against the sky. Without 0010 the picture is washed out and broken into blocks and stripes; with 0010 it is clean.">
</p>

On Kepler (VP5), H.264 streams with MBAFF frames still come out wrong,
with or without these patches: 33 conformance streams on Youssef Mahmoud's
GK104
([issue #10](https://github.com/francesco-stimola/mesa-nouveau-fixes/issues/10)),
all right on the GT 240M (VP4). It is an older problem of nouveau that no
patch here fixes.

#### 0009 · Monochrome H.264 is not decoded

The decoder is always told that the stream is 4:2:0. **With a monochrome
stream the GPU decodes nothing of the video**: what comes out is an old
picture left in video memory, the same every time, unrelated to the video.
VP2 decoders are always told 4:2:0 too, in their own code
(`nv84_video_bsp.c`), which 0009 leaves as it is. Below, a monochrome
conformance stream next to software decoding.

<p align="center">
  <img src="assets/h264-monochrome.gif" width="100%"
       alt="Three panels. Software decoding and With 0009 show the same monochrome video, a man in a hard hat talking. Without 0009 shows an unrelated colour picture of a building site, left in video memory.">
</p>

#### 0014 · VC-1 Simple and Main videos come out as garbage

On VP3 to VP5 decoders, VC-1 in Simple and Main profile, the codec of
Windows Media Video 9 files, decodes into garbage and can hang the video
engine. The decoder expects a start code in front of every picture, and
only Advanced profile streams carry one. 0014 was tested on the GT 240M
and by **MrNoname3** on a GeForce 210 and a Fermi GeForce GT 520M. Below,
the first 15 frames of FFmpeg's VC-1 Main conformance stream SMM0015:
without 0014 the video engine hangs on frame 16; with 0014 all 25 frames
match software decoding.

<p align="center">
  <img src="assets/vc1-main.gif" width="100%"
       alt="A man in a red football shirt with a ball. Without 0014 the picture is a mosaic of coloured blocks with nothing of the video in it; with 0014 it is clean.">
</p>

#### 0015 · Interlaced VC-1 comes out wrong

On VP3 to VP5 decoders, VC-1 streams that code each field as a picture of
its own decode wrong from the second field on, with no error, and a stream
that also has interlaced frames hung the video engine. NVIDIA's driver
loads a different microcode into the decoder for each type of VC-1
picture, progressive, field or interlaced frame, as traces of it that
**MrNoname3** recorded with valgrind-mmt showed; nouveau always loaded the one
for progressive pictures. 0015 loads all three and picks one for each
picture. On the GT 240M, FFmpeg's interlaced streams SA10143 and
ilaced_twomv now match software decoding, ilaced_twomv with 0018 too.
Below, SA10143 in mpv.

<p align="center">
  <img src="assets/vc1-interlaced.gif" width="100%"
       alt="A fairground ride against a blue sky, in mpv. Without 0015 blocks cover the sky and the picture breaks up; with 0015 the GPU decodes it clean, and no frame of the 30 differs from software decoding.">
</p>

So far this is tested on GT21x GPUs, and on Fermi by **MrNoname3** on a
GeForce GT 520M. On VP3 and VP5 (GF117, GF119 and Kepler), when
the firmware files `vuc-vc1-1` or `vuc-vc1-2` are missing, and through
VDPAU in the `mesa-25.2` series, 0015 refuses interlaced VC-1 pictures
instead, so players decode them on the CPU: mpv falls back after three
failed frames. A test on one of those GPUs
([check 17](docs/TESTING.md#17-interlaced-vc-1-decodes-on-the-gpu-0015)),
here or on the merge request, would let them decode it too.

#### 0018 · VC-1 goes wrong at the bottom edge

On VP3 to VP5 decoders, VC-1 videos whose height is not a multiple of 16,
1080-line ones included, go wrong at the bottom edge, and the error creeps
up through the following frames. The decoder was given the height rounded
up to the next 16 lines; NVIDIA's driver gives it the picture height, and
so does 0018, tested on the GT 240M and by **MrNoname3** on a GeForce 210
and a Fermi GeForce GT 520M. At first the error is too small to see, so a
third panel shows how far the two sides differ, 32 times over. Below,
FFmpeg's 240×104 sample `vc1-wmapro.ism`.

<p align="center">
  <img src="assets/vc1-height.gif" width="100%"
       alt="A small sunset scene in three panels. Without 0018 and with 0018 look alike at first; the difference panel fills up from the bottom edge, and late in the clip dark red blotches appear at the bottom of the left panel. Without 0018, 118 of 120 frames differ from software decoding; with 0018, none.">
</p>

#### 0017 · 10-bit H.264 comes out wrong

nouveau listed H.264 High 10 among its VA-API profiles, although its
decoders handle 8-bit video only. FFmpeg, and players built on it such as
mpv, then sent 10-bit H.264 files to the GPU, which decoded every frame
wrong, instead of decoding them on the CPU. 0017 stops at High profile, so
these files play on the CPU; 8-bit H.264 still decodes on the GPU. This
affects every GPU nouveau decodes H.264 on. Below, one of FFmpeg's High 10
conformance streams.

<p align="center">
  <img src="assets/h264-high10.gif" width="100%"
       alt="A terminal. Without 0017: vainfo lists VAProfileH264High10 and all 10 frames of a 10-bit stream differ from software decoding. With 0017: no High10 profile, FFmpeg's hardware setup fails, it decodes the stream in software and all 10 frames match.">
</p>

#### 0019 · MPEG-2 frames are off by more than the standard allows

MPEG-2 decoders need not match bit for bit: from the same reference frames,
ISO/IEC 13818-4 lets each sample differ by up to 2 from the reference
decoder. Since 2019, though, Mesa's VA frontend has handed the drivers the
MPEG-2 quantiser matrices transposed, rows for columns. On the GT 240M
intra frames differed from software decoding by up to 30 levels in the
conformance streams and in a DVD, and by far more with a strongly
asymmetric matrix; the default matrix is nearly symmetric, which kept the
error small enough to go unnoticed. 0019 puts the matrices back in order,
the order the VDPAU frontend already uses, and every MPEG-2 conformance
stream now stays within the tolerance. It changes VA frontend code that
every Mesa driver runs. On r600, Patrick Lerda found that it doesn't
change the overall result of the MPEG-2 decoder; radeonsi reads the same
matrices and is not tested. VP2 reads the matrices the same way: with
the whole series, the I frames of **MrNoname3**'s MPEG-2 runs on a
GeForce 9800 GT stay within 1 level. The error is too small to see,
so a third panel shows how far the two sides differ, 16 times over. Below,
the "flower garden" stream of the conformance suite (tek-5-long); the left
side is release 1.9.0, which also lacks 0021, which doesn't touch this
stream.

<p align="center">
  <img src="assets/mpeg2-matrix.gif" width="100%"
       alt="A flower bed behind a tree trunk in three panels. Without 0019 and with 0019 look alike; the difference panel, 16 times over, shows changes across all the fine detail. In intra frames, without 0019 up to 30 levels from software decoding; with 0019 at most 1, where MPEG-2 allows 2.">
</p>

#### 0021 · Bottom-field-first MPEG-2 comes out wrong

On VP3 to VP5 decoders, MPEG-2 streams that code each field as a picture
of its own, bottom field first, decoded wrong, by up to 240 levels: four
of the conformance streams and two of FFmpeg's samples. The decoder must
know which field of a frame comes second, and nouveau worked it out from a
flag that is always 0 in field pictures, so it took every bottom field for
the second one. 0021 takes a field for the second one when it follows the
other field of the same frame, and, as **MrNoname3** suggested, the field
after a second one starts a new frame even when it reuses the same surface
at once. Streams with the top field first decode as before. 0021 was
tested on VP4 only. Below, the conformance stream sony-ct1.

<p align="center">
  <img src="assets/mpeg2-fields.gif" width="100%"
       alt="Two dancers on a stage. Without 0021 the frames coded as fields break up into coloured blocks and stripes, so the picture comes and goes; with 0021 it is clean. Largest difference from software decoding: 218 levels without 0021, 3 with it.">
</p>

<a id="0030-0033--mpeg-2-on-vp2"></a>

#### 0030–0033 · MPEG-2 on VP2 comes out wrong, by **MrNoname3**

**These four patches are MrNoname3's work.** **MrNoname3** ran
[check 21](docs/TESTING.md#21-mpeg-2-decodes-within-the-idct-tolerance-0019-0021)
on a GeForce 9800 GT (G92) and found VP2 far outside the tolerance, with or
without the other patches here: in every conformance stream the P and B
frames differed from software decoding by 25 to 255 levels, and field
pictures came out as garbage. **MrNoname3** found four bugs, older than
this repository, and fixed them, comparing nouveau's macroblock entries
with those of NVIDIA's driver on the same streams where the code left the
hardware unclear:

- 0030: non-intra blocks were dequantised with the intra formula, without
  the `sign(QF)` term of ISO/IEC 13818-2 7.4.2.3, so every P and B picture
  drifted by half a quantiser step;
- 0031: in field pictures the bitstream parser never added the motion
  vectors to their predictors, so every vector was zero or stale, and VP2
  was never told it was decoding a field; the second field of a frame is
  worked out as 0021 does on VP3 to VP5;
- 0032: dual prime vectors were taken for frame vectors and the
  differential vector was dropped; the driver now derives the vectors for
  the other parity (7.6.3.6);
- 0033: a skipped macroblock took the entry of the one before it, instead
  of a zero vector in P pictures and the vectors before it with frame or
  same-parity field prediction in B pictures (7.6.6), and P macroblocks
  without vectors predicted from the wrong field in field pictures.

With all four, the I frames stay within 1 level of FFmpeg with
`-idct simple` and the P and B frames within 5, on every conformance stream
VP2 decodes but `att_mismatch`, at 30 as on the GT 240M, and
`teracom_vlc4`, which NVIDIA's driver gets wrong too on a GeForce 210;
nothing gives GPU errors. **MrNoname3**'s largest differences in Y on the
9800 GT, for `t.mpg` up to its last frame, where the file ends after a
first field:

| Stream | What it has | Without 0030–0033 | With them |
|---|---|---|---|
| tcela-6-slices (check 21) | frame pictures | P 25, B 28 | **P 2, B 3** |
| sony-ct1 to ct4 | field pictures | 213 to 228 | **2 to 3** |
| tcela-8-fp-dp | field pictures, dual prime | P 255 | **P 3** |
| Tek-5-long | skipped macroblocks in B pictures | P 245, B 240 | **P 4, B 3** |
| t.mpg (check 21) | field pictures, bottom field first | 255 | **5** |

Łukasz Wojniłowicz's check 21 on a G96 gives the same: 3 for
tcela-6-slices and 5 for t.mpg.

0030 to 0032 also change Mesa's MPEG-2 bitstream parser, which from Mesa
25.3 on only VP2 uses. In Mesa 25.2 it also feeds Mesa's shader MPEG-2
decoder, which older radeon GPUs and nouveau's NV30 family use; 0031 and
0032 change the vectors it gets for field pictures and dual prime, which is
not tested there.

All four are in review in
[!47831](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/47831),
with **MrNoname3** as their author. As for 0022 to 0028, there are no
before/after GIFs: there is no VP2 card here to record them.

#### 0007 · Converted pictures turn green and magenta

Players that cannot use the decoded surfaces directly ask VA-API to convert
frames to I420 or YV12. Mesa's shader path renders the V plane with the
shaders for both chroma planes, which write U into it. This affects every
GPU nouveau decodes video on, and other drivers without compute video
processing. With 0007 the converted frames match software decoding on all
three planes; before, the V plane was at 7 dB PSNR.

<p align="center">
  <img src="assets/vpp-colours.gif" width="100%"
       alt="Big Buck Bunny converted to I420. Without 0007 the sky is pink, the grass bright green and the rocks purple; with 0007 the colours are right.">
</p>

##### 0029 · Converted pictures lose detail

The same conversion reads its source through shaders made for two fields.
nouveau's decoders wrote fields until 0002 gave them progressive buffers;
since then every converted line blended two lines of the frame, and the
luma fell to 36 dB PSNR. 0029 reads progressive sources as they are, and
the converted frames match software decoding again
([check 10](docs/TESTING.md#10-conversion-to-three-plane-formats-keeps-the-colours-0007-0029)).
Every Mesa driver without compute video processing runs this code, but
only nouveau's buffers changed with 0002; 0029 was tested on VP4.
The loss is hard to see by eye, so a third panel shows the difference.

<p align="center">
  <img src="assets/vpp-detail.gif" width="100%"
       alt="Grass, roots and stones from Big Buck Bunny converted to I420, in three panels. Without 0029 and with 0029 look alike; the difference panel, 8 times over, outlines every edge. Luma PSNR against software decoding: 35.8 dB without 0029; with it the conversion is identical on all three planes.">
</p>

### Outside video

#### 0004 · Garbled GTK 4 menus

On GeForce 8 to 300 GPUs, with GTK's default renderer (ngl), an open menu
and the window behind it are drawn with each other's projection, so their
content appears shrunken or stretched; the usual workaround is
`GSK_RENDERER=gl`. Small uniform buffer updates go through a hardware
binding point that can still point at the buffer's old storage, after the
buffer was orphaned, or at another context's buffer. Below, a scripted GTK 4
session on stock Mesa and with the patches
([how it is made](assets/src/gtk-menus)): at every step the window and the
menu change together, which is when the bug strikes. In everyday use the
glitches come and go; the menus of Files (GTK 4.14) draw correctly with the
patches too.

<p align="center">
  <img src="assets/gtk-menus.gif" width="100%"
       alt="A GTK 4 window with its main menu open. With stock Mesa the menu is drawn tiny in a corner and parts of the window are stretched; with the patches both are drawn correctly.">
</p>

## Results

Measured on a GeForce GT 240M (GT216, VP4) with Mesa 25.2.8 as Ubuntu 24.04
ships it, Firefox 158, and the GPU at its highest performance level
([GPU clocks](#gpu-clocks)). Frames are compared with software decoding by
MD5 ([how](docs/TESTING.md#8-h264-frames-match-software-decoding-0005-0027)):
H.264 decoding is exact, so a correct decoder differs on no frame.

| | Mesa 25.2.8 | Mesa 25.2.8 + these patches |
|---|---|---|
| Firefox, H.264 1080p30 at 5 Mbit/s | software decoding, 87% of one core, 182 frames late in 35 s | **hardware, zero-copy, 22%, 4 frames late** |
| Firefox, the same clip in a loop | software decoding | **hardware decoding after every loop** |
| Big Buck Bunny from YouTube, H.264 720p60, 0:50–1:15 | 143 of 1501 frames differ | **none** |
| Sintel and Tears of Steel from YouTube, H.264 1080p, 25 s each | 13 of 1202 frames differ | **none** |
| FFmpeg's H.264 conformance streams that VP4 decodes | 2784 frames in 48 of 163 streams differ | **none** |
| FFmpeg's H.264 High 10 streams PPH10I1 to PPH10I7 | decoded on the GPU, every frame wrong | **decoded on the CPU, none differ** |
| FFmpeg's interlaced VC-1 streams SA10143 and ilaced_twomv | SA10143: 30 of 30 frames differ; ilaced_twomv can hang the video engine | **none** |
| 46 MPEG-2 conformance streams (ISO/IEC 13818-4) and samples, largest difference in intra frames | up to 30 levels, over 200 in field pictures with the bottom field first | **at most 2, as the standard allows** |
| Kernel errors during all of the above | `SURF_HEIGHT_OVERRUN` at every video start | **none** |
| Uniform buffer readbacks, [`tests/ubo-two-contexts.c`](tests/ubo-two-contexts.c): two contexts, one context orphaning its buffer | 40 of 40 and 20 of 20 wrong | **none wrong** |
| Texture clears with `glClearTexImage`, [`tests/cleartex.c`](tests/cleartex.c): depth and colour | 4083 and 4096 of 4096 texels wrong, `DATA_ERROR` in the kernel log | **none wrong, no kernel errors** |

The other 14 streams of the conformance suite use Extended profile features
or Baseline FMO and ASO, which ffmpeg does not decode through VA-API.
FFmpeg before 8.0, the one in Ubuntu 24.04 included, decodes one stream
wrongly, `slice2_field_aurora4` ([ticket 11360](https://trac.ffmpeg.org/ticket/11360)):
for it the table uses FFmpeg's reference checksums, which the GPU matches
with and without the patches. The High 10 and interlaced VC-1 rows were
measured with every patch but 0017 and 0015 on the left; ilaced_twomv hung
the video engine on 25 November, without 0015. The MPEG-2 row was measured
with every patch but 0019 and 0021 on the left, against FFmpeg with
`-idct simple` as in FATE
([how](docs/TESTING.md#21-mpeg-2-decodes-within-the-idct-tolerance-0019-0021)).

## Patches

Each patch exists for Mesa 25.2 ([`patches/mesa-25.2`](patches/mesa-25.2),
what Ubuntu 24.04 ships), Mesa 25.3 ([`patches/mesa-25.3`](patches/mesa-25.3),
Fedora 43), Mesa 26.1
([`patches/mesa-26.1`](patches/mesa-26.1), Debian 13 backports), Mesa 26.2
up to 26.2.7 ([`patches/mesa-26.2`](patches/mesa-26.2), Ubuntu 26.04),
Mesa 26.2.8 and 26.3 ([`patches/mesa-26.2.8`](patches/mesa-26.2.8), Debian
testing and unstable, Fedora 44 and 45) and Mesa main
([`patches/mesa-main`](patches/mesa-main), for upstream review). The last
two leave out the patches that Mesa already has: 26.2.8 has 0001, 0003,
0004, 0007 to 0010 and 0012, and main also 0013. They apply
with `git am` or `patch -p1`, without fuzz, to the Mesa source of these
distributions, their own patches included.

| Patch | Commit | In Mesa |
|---|---|---|
| [0001](#0001-0013--gpu-errors-at-every-video-start) | nv50,nvc0: don't read pipe_surface templates as nv50_surface in clears | **merged**, [!46135](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/46135) |
| [0002](#0002--firefox-decodes-on-the-cpu) | nouveau: give video decoders progressive buffers | in review, [!46660](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/46660) |
| [0003](#0003--hardware-decoding-stops-when-a-clip-loops) | nouveau/winsys: pass the drm fd when deleting subchannel objects | **merged**, [!46224](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/46224) |
| [0004](#0004--garbled-gtk-4-menus) | nv50: only push constant buffer updates through a current binding | **merged**, [!46224](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/46224) |
| [0005](#0005--blocks-in-moving-areas-of-h264-videos) | nouveau: keep H.264 references in the same VP slot | in review, [!47828](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/47828) |
| [0006](#0006--stopping-a-video-can-freeze-the-gpu) | nouveau: wait for the video engines before destroying a vp3 decoder | in review, [!47828](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/47828) |
| [0007](#0007--converted-pictures-turn-green-and-magenta) | vl/compositor: render the V plane with its own gfx shaders | **merged**, [!46487](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/46487) |
| [0008](#0008--gpu-errors-with-yuyv-and-uyvy-surfaces) | nv50: size surface views by blocks when the block size differs | **merged**, [!46135](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/46135) |
| [0009](#0009--monochrome-h264-is-not-decoded) | nouveau: pass chroma_format_idc to the vp3 H.264 decoder | **merged**, [!46327](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/46327) |
| [0010](#0010--interlaced-h264-breaks-up) | nouveau: tell the vp3 H.264 decoder whether a picture is MBAFF | **merged**, [!46327](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/46327) |
| [0011](#0011--brave-decodes-on-the-cpu-on-kepler) | nvc0: accept tiled modifiers for planar YUV formats | in review, [!47829](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/47829) |
| [0012](#0012--texture-clears-on-geforce-fx-6-and-7) | nv30: don't read pipe_surface templates as nv30_surface in clears | **merged**, [!46135](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/46135) |
| [0013](#0001-0013--gpu-errors-at-every-video-start) | nv50,nvc0: clear through a driver surface on the stack | **merged**, [!46135](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/46135) |
| [0014](#0014--vc-1-simple-and-main-videos-come-out-as-garbage) | nouveau: add a start code to vc1 simple and main pictures | in review, [!45340](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/45340) |
| [0015](#0015--interlaced-vc-1-comes-out-wrong) | nouveau: pick the vc1 microcode for each picture type | in review, [!45340](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/45340) |
| [0016](#0016--gstreamer-warns-about-a-driver-bug) | nouveau: report the size of exported buffers | in review, [!47829](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/47829) |
| [0017](#0017--10-bit-h264-comes-out-wrong) | nouveau: don't advertise H.264 High 10, 4:2:2 and 4:4:4 | in review, [!47829](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/47829) |
| [0018](#0018--vc-1-goes-wrong-at-the-bottom-edge) | nouveau: give the vc1 vp the picture height | in review, [!45340](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/45340) |
| [0019](#0019--mpeg-2-frames-are-off-by-more-than-the-standard-allows) | frontends/va: don't transpose mpeg2 quantiser matrices | in review, [!47148](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/47148) |
| [~~0020~~](#0020--joined-h264-streams-tear-down-the-decoder) | ~~frontends/va: recreate the h264 decoder only for more references~~ | dropped, not needed with [0006](#0006--stopping-a-video-can-freeze-the-gpu), [!47149](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/47149) |
| [0021](#0021--bottom-field-first-mpeg-2-comes-out-wrong) | nouveau: tell the vp3 mpeg2 decoder which field comes second | in review, [!47831](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/47831) |
| [0022](#0022-0028--h264-on-vp2) | nouveau: zero the vp2 decoder's ring surface before clearing it | in review, [!46660](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/46660) |
| [0023](#0022-0028--h264-on-vp2) | nouveau: wait for the video engines before destroying a vp2 decoder | in review, [!46660](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/46660) |
| [0024](#0022-0028--h264-on-vp2) | nouveau: give every vp2 picture a motion-vector slot no reference holds | in review, [!46660](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/46660) |
| [0025](#0022-0028--h264-on-vp2) | nouveau: clear only the mbring the vp2 decoder allocated | in review, [!46660](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/46660) |
| [0026](#0022-0028--h264-on-vp2) | nouveau: clear the whole vpring when a vp2 decoder is created | in review, [!46660](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/46660) |
| [0027](#0022-0028--h264-on-vp2) | nouveau: keep each vp2 H.264 reference in its place in the reference tables | in review, [!46660](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/46660) |
| [0028](#0022-0028--h264-on-vp2) | nouveau: let PBSP and PVP2 work on consecutive vp2 H.264 frames at once | in review, [!46660](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/46660) |
| [0029](#0029--converted-pictures-lose-detail) | vl/compositor: don't weave progressive buffers in YUV conversions | in review, [!46660](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/46660) |
| [0030](#0030-0033--mpeg-2-on-vp2) | nouveau: dequantise non-intra MPEG-2 blocks on vp2 as the spec says | in review, [!47831](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/47831) |
| [0031](#0030-0033--mpeg-2-on-vp2) | nouveau: decode MPEG-2 field pictures on vp2 | in review, [!47831](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/47831) |
| [0032](#0030-0033--mpeg-2-on-vp2) | nouveau: decode MPEG-2 dual prime prediction on vp2 | in review, [!47831](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/47831) |
| [0033](#0030-0033--mpeg-2-on-vp2) | nouveau: predict skipped and vectorless MPEG-2 macroblocks right on vp2 | in review, [!47831](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/47831) |
| [0034](#0034--vp2-offers-an-encoder-it-doesnt-have) | nouveau: advertise only decoding on vp2 | in review, [!47829](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/47829) |
| [0035](#0035--h264-with-several-slices-turns-green-on-vp2-by-mrnoname3) | nouveau: tell the vp2 bitstream engine how many slices a picture has | in review, [!47824](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/47824) |
| [0036](#0036--chrome-cant-start-hardware-decoding-by-arkadi-shishlov) | nouveau/drm: delete the device object in nouveau_device_del | in review, [!47781](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/47781) |

### Which GPUs need which patches

nouveau decodes video with a different engine on each GPU generation, and
the OpenGL fixes also reach the GPUs it decodes no video on. The nouveau
chipset (in brackets) is what `vainfo` prints after "for" and what
`glxinfo -B` prints as the renderer, for example `NVA5`. Some GeForce 600
and 700 models use Fermi or Maxwell chips: check the chipset.

| GPUs | Examples | Video engine | Codecs |
|---|---|---|---|
| NV30 and NV40 families (NV30–NV4E, NV63, NV67) | GeForce FX 5200–5950, GeForce 6 and 7 series, Go and integrated models included | none that VA-API can use | – |
| G80 (NV50) | GeForce 8800 GTX, 8800 GTS 320/640 | VP1, not supported by nouveau | – |
| G84–G96, GT200 (NV84–NVA0) | GeForce 8400 GS (first version), 8500 GT, 8600, 8800 GT, 9400 GT–9800 GTX, GTS 250, GTX 260–295, 8400M–9800M | VP2 | H.264, MPEG-2 |
| G98, MCP77–MCP7A (NV98, NVAA, NVAC) | GeForce 8400 GS (later versions), 9300 GS, 9200M GS, 9300M GS; integrated GeForce 8200, 8300, 9300, 9400 and ION | VP3 | H.264, MPEG-2, VC-1 |
| GT215–GT218, MCP89 (NVA3, NVA5, NVA8, NVAF) | GeForce 210, GT 220, GT 240, 310, 315, G 210M, GT 230M–GT 335M, 320M | VP4 | H.264, MPEG-2, VC-1 |
| GF100–GF116 (NVC0–NVCF) | GeForce 400 series, most of the 500 series | VP4 | H.264, MPEG-2, VC-1 |
| GF117, GF119, Kepler (NVD7, NVD9, NVE4–NV108) | GeForce GT 520, GT 610, Kepler models of the 600 and 700 series such as GT 710, GT 730, GTX 660, GTX 770 | VP5 | H.264, MPEG-2, VC-1 |
| Maxwell and later (NV117 on) | GeForce GTX 745, 750, 750 Ti and later | not supported by nouveau | – |

| Patch | NV30, NV40 families | G80 | G84–GT200 (VP2) | G98, MCP7x (VP3) | GT21x, MCP89 (VP4) | GF100–GF116 (VP4) | GF117, GF119, Kepler (VP5) | Maxwell and later |
|---|:-:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|
| 0001, 0013 | | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ |
| 0002 | | | ✓ | ✓ | ✓ | ✓ | ✓ | |
| 0003 | | | ✓ | ✓ | ✓ | ✓ | ✓ | |
| 0004 | | ✓ | ✓ | ✓ | ✓ | | | |
| 0005 | | | | ✓ | ✓ | ✓ | ✓ | |
| 0006 | | | | ✓ | ✓ | ✓ | ✓ | |
| 0007 | | | ✓ | ✓ | ✓ | ✓ | ✓ | |
| 0008 | | | ✓ | ✓ | ✓ | ✓ | ✓ | |
| 0009 | | | | ✓ | ✓ | ✓ | ✓ | |
| 0010 | | | | ✓ | ✓ | ✓ | ✓ | |
| 0011 | | | | | | ✓ | ✓ | |
| 0012 | ✓ | | | | | | | |
| 0014 | | | | ✓ | ✓ | ✓ | ✓ | |
| 0015 | | | | ✓ | ✓ | ✓ | ✓ | |
| 0016 | | | ✓ | ✓ | ✓ | ✓ | ✓ | |
| 0017 | | | ✓ | ✓ | ✓ | ✓ | ✓ | |
| 0018 | | | | ✓ | ✓ | ✓ | ✓ | |
| 0019 | | | ✓ | ✓ | ✓ | ✓ | ✓ | |
| ~~0020~~ | | | ~~✓~~ | ~~✓~~ | ~~✓~~ | ~~✓~~ | ~~✓~~ | |
| 0021 | | | | ✓ | ✓ | ✓ | ✓ | |
| 0022–0028 | | | ✓ | | | | | |
| 0029 | | | ✓ | ✓ | ✓ | ✓ | ✓ | |
| 0030–0033 | | | ✓ | | | | | |
| 0034 | | | ✓ | | | | | |
| 0035 | | | ✓ | | | | | |
| 0036 | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ |

On Kepler, Kush Chandak tested the first ten patches on a GeForce GT 710
(GK208B): H.264 and MPEG-2 decode at 1080p, H.264 identical to software
decoding, with no kernel errors. Kepler also needs two kernel fixes:
since Linux 6.2 the video engines fault on the first frame, and since
Linux 6.6 every frame also waits 30 seconds. Without them decoding fails
whatever Mesa does. Risto Pajula posted both to the nouveau list, where
you can follow whether they are merged:
[patches](https://lore.kernel.org/nouveau/20260913201225.5975-1-or.pajula@gmail.com/).
Linux 7.4-rc2 fixes the first one with a separate commit,
[0820004c342a](https://git.kernel.org/pub/scm/linux/kernel/git/torvalds/linux.git/commit/?id=0820004c342af7ca1b01d0b21e0d5d99ad5c10eb).
Youssef Mahmoud also decodes H.264 in hardware on a GK104 with the patches
and these kernel fixes, in Firefox, mpv and, with 0011, Brave and Discord.
So does sava1803, on a GTX 660 (GK106) in mpv, with the kernel fixes
applied by hand to Fedora's 7.3.8; without them the VA driver crashed on
the first frame
([issue #12](https://github.com/francesco-stimola/mesa-nouveau-fixes/issues/12)).

## Install

- **Ubuntu 24.04 and 26.04** and distributions based on them (Zorin OS 18,
  Linux Mint 22, ...): the
  [PPA](https://launchpad.net/~francesco-stimola/+archive/ubuntu/mesa-nouveau-fixes)
  has Ubuntu's own Mesa with these patches, for amd64 and i386; the badges at
  the top show its versions.
  ```sh
  sudo add-apt-repository ppa:francesco-stimola/mesa-nouveau-fixes
  sudo apt update
  sudo apt upgrade
  ```
- **Build it yourself**, on any distribution: a patched VA driver, to try for
  one program without touching the system Mesa; for Ubuntu 24.04 each
  release has one prebuilt ([how](docs/SETUP.md#try-it-without-installing)).
  It carries the video fixes only, not the OpenGL ones.
- **Debian** 13 with backports, testing and unstable: a script rebuilds
  Debian's own Mesa packages with the patches ([how](docs/SETUP.md#debian)).
- **Fedora** 43 to 45: a script rebuilds Fedora's own Mesa packages with the
  patches and with the H.264 decoder Fedora leaves out
  ([how](docs/SETUP.md#fedora)).

Then install the firmware, set up the browsers and fix the GPU clocks, as
[Setup](#setup) describes. GPUs that nouveau decodes no video on, such as
GeForce FX to 7, G80 and Maxwell and later, only need the patched Mesa.

## Setup

Besides the patched Mesa, a working system needs the firmware, a browser
that is allowed to use VA-API, and fixed GPU clocks.
[`docs/SETUP.md`](docs/SETUP.md) walks through all of them, with scripts:

- **Firmware.** nouveau needs the video firmware inside NVIDIA's 340.108
  driver, which only NVIDIA may distribute.
  [`scripts/install-firmware.sh`](scripts/install-firmware.sh) downloads the
  driver from nvidia.com, checks it and extracts the firmware with envytools.
- **Firefox.** Use Mozilla's `.deb`: the Snap and Flatpak builds bring their
  own Mesa. Firefox blocks VA-API on NVIDIA GPUs until
  `media.hardware-video-decoding.force-enabled` is true;
  [`scripts/setup-firefox.sh`](scripts/setup-firefox.sh) sets it for every
  profile.
- **Brave** blocks VA-API on NVIDIA GPUs too, and decodes in hardware with a
  few command-line options ([how](docs/SETUP.md#brave-and-other-chromium-browsers)).
  Other Chromium-based browsers take the same options; only Brave was
  tested.
- **GPU clocks**, below.

These decoders handle H.264, MPEG-2 and VC-1 only, and 8-bit video only:
10-bit H.264 plays on the CPU ([0017](#0017--10-bit-h264-comes-out-wrong)).
Interlaced VC-1 plays on the CPU except on GT21x and Fermi (GF100–GF116)
GPUs ([0015](#0015--interlaced-vc-1-comes-out-wrong)). One VC-1 Main
stream still differs from software decoding, bit for bit as with NVIDIA's
driver: in FFmpeg's SMM0005 some B frames differ near the right edge.
FFmpeg follows the VC-1 standard (SMPTE ST 421) there, so the difference
looks like the hardware's.
Two old WMV3 samples from before the standard lose their P frames, which
NVIDIA's driver doesn't decode right either.
MPEG-1 and MPEG-4 part 2 (DivX, Xvid) always play on the CPU: VA-API has
no MPEG-1 profile, and Mesa kept MPEG-4 part 2 off by default until it
removed it in Mesa 26.0. VP4
(GT21x) is designed for H.264 High up to 1080p30 (level 4.1); 1080p60 is
beyond it. Sites that serve VP9 or AV1 need an H.264-only setting, such as
the enhanced-h264ify extension for YouTube.

Use VA-API, not VDPAU. Mesa 25.2, the one of Ubuntu 24.04 and of the PPA
there, still has a VDPAU driver, which Mesa 25.3 removed: through it, MPEG-2
hung the GPU of the GT 240M on the first frame, with the patches, until a
reboot. Ubuntu's own Mesa was not tried.

### GPU clocks

nouveau never changes the GPU clocks on its own: the GPU stays at the
performance level the VBIOS picked at boot, often a middle one. At that level
the decoder may be slower than the CPU, and the patches look as if they did
nothing. Check the current level, marked with `*`, as root:

```sh
sudo cat /sys/kernel/debug/dri/*/pstate
```

Set the fastest level at every boot with the kernel parameter
`nouveau.config=NvClkMode=0xf`, using the highest level your GPU lists; see
[SETUP](docs/SETUP.md#4-gpu-clocks). Levels can be changed on most Kepler
GPUs and on Tesla from G94 on (NV94 to NVAF). On G80, G84, G86 and G92, such
as the GeForce 8400M, 8600 and 8800, the kernel ignores the parameter.

Do not change levels while the desktop runs. Writing a level to the `pstate`
file works most of the time, but on a GeForce GT 240M switching between levels
when the screen went off and on twice left the GPU broken: once it hung at
once, once it kept failing every frame of the desktop until it hung. On a
G96, H.264 decoding after a change at run time was slow and ended in a hang,
and it is smooth with the same level set at boot. Setting the level at boot
avoids all of this.

## Testing

[`docs/TESTING.md`](docs/TESTING.md) lists the checks used for the results
above: kernel traps, export with mpv, frame comparison with software decoding,
H.264 conformance, decoders stopped early, conversion to three-plane formats,
YUYV and UYVY surfaces, monochrome and interlaced H.264, H.264 High 10,
VC-1 Simple, Main and interlaced, Firefox logs, Brave's frame imports and
texture clears.

## Reporting problems

Before opening an issue:

- use the latest release of the patches (the PPA has it);
- check that the [table above](#which-gpus-need-which-patches) lists your
  GPU and, on Kepler, that your kernel has both video fixes listed under it;
- run the checks in [SETUP.md, section 5](docs/SETUP.md#5-check-that-it-works):
  if `vainfo` lists no profiles, the firmware is missing;
- try once with hardware decoding turned off: if the problem stays, it
  probably isn't in these patches.

For a problem with these patches,
[open an issue](https://github.com/francesco-stimola/mesa-nouveau-fixes/issues/new/choose)
with the form: it asks for the GPU, kernel, Mesa and kernel log, since the
patches were tested here only on a GeForce GT 240M and a report from
another GPU can only be looked into with them. For a question, a blank
issue is fine; the GPU, `uname -r` and the Mesa version from `glxinfo -B`
still help.

Other problems belong to their own projects: the kernel, including the
Kepler video fixes and development kernels such as linux-next, to
[nouveau](https://gitlab.freedesktop.org/drm/nouveau/-/issues); Mesa
problems that also happen without these patches to
[Mesa](https://gitlab.freedesktop.org/mesa/mesa/-/work_items).

## Contributing

Pull requests with fixes are welcome: [CONTRIBUTING.md](CONTRIBUTING.md)
says what they need.

## If this helped you

This project started from the frustration of watching videos on Linux
without hardware acceleration on an old laptop with a GeForce GT 240M. If
these patches got your card working again, or fixed a problem you had with
it, a ⭐ on this repository is a nice way to say thanks: it shows the work
helps people.

## Thanks

- **MrNoname3** wrote 0022 to 0028, 0030 to 0033 and 0035, suggested the rule
  0021 follows after a second field, recorded the traces of NVIDIA's
  driver that 0015 is based on, and tested 0002, 0005, 0006, 0011, 0014,
  0015 and 0018 on a GeForce 9800 GT, a GeForce 210 and a GeForce GT 520M.
- **Youssef Mahmoud** reported the Brave bug that 0011 fixes, shared the
  Brave logs shown above, and tested 0001 to 0003 and 0005 to 0011 on a
  GK104.
- **Łukasz Wojniłowicz** tested 0002, 0019, 0022 to 0028 and 0030 to
  0034 on a G96, found the bug in check 21 of TESTING and the encoder
  entries that 0034 removes, and shared the `vainfo` output shown above.
- **Arthur Koba** tested 0005 and 0006 on a GeForce GT 630 (GF108), with
  a security camera in Frigate.
- **Patrick Lerda** tested 0019 with r600's MPEG-2 decoder.
- **Arkadi Shishlov** wrote 0036.
- **parisnas-hub** reported the bug that 0035 fixes, with a script that
  reproduces it, and tested the fix, on a GeForce 8400M GT (G86).

## License

MIT, like the Mesa files the patches modify. See [LICENSE](LICENSE).
