# Testing

The checks behind the results in the [README](../README.md). They need a GPU
with nouveau video decoding, the firmware installed, and a VA driver built
with [`scripts/build-va-driver.sh`](../scripts/build-va-driver.sh). In the
commands below, `$NVFIX` is the directory that holds the patched
`nouveau_drv_video.so`. Checks 7 and 15 test the OpenGL driver instead,
with a whole Mesa build, and check 15 runs on any GPU nouveau runs OpenGL
on.

Run every check twice: once without `LIBVA_DRIVERS_PATH` (stock Mesa) and once
with `LIBVA_DRIVERS_PATH=$NVFIX`.

## Before you start

- **Clocks.** Set the highest performance level, see
  [GPU clocks](../README.md#gpu-clocks). At the boot level the decoder can be
  slower than the CPU and every comparison is skewed.
- **Let stock Mesa finish every decode.** Without 0006, a program that quits
  while the decoder still works, such as `ffmpeg -frames:v`, leaves it hung,
  and the next program that decodes freezes the GPU. Test stock Mesa with
  whole clips, and reboot after a `failed to idle channel` in the kernel log.
- **Test videos within the decoder's limits.** VP4 is designed for H.264 High
  up to 1080p30. Encode test clips that match what websites serve, for example
  from Big Buck Bunny:

  ```sh
  ffmpeg -i input.mp4 -an -c:v libx264 -profile:v high -level 4.1 \
         -pix_fmt yuv420p -b:v 5M -maxrate 8M -bufsize 10M -g 60 -refs 4 \
         bbb-1080p30-5M.mp4
  ffmpeg -i input-60fps.mp4 -an -vf scale=1280:720 -c:v libx264 \
         -profile:v high -level 4.0 -pix_fmt yuv420p -b:v 4M -maxrate 6M \
         -bufsize 8M -g 120 -refs 4 bbb-720p60-4M.mp4
  ```

## 1. The driver loads

```sh
LIBVA_DRIVERS_PATH=$NVFIX LIBVA_DRIVER_NAME=nouveau vainfo
```

The driver version ends in `-nvfix`, and the H.264, MPEG-2 and VC-1 profiles
are listed. Without them, the firmware is missing.

## 2. No GPU traps at video start (0001)

In one terminal:

```sh
journalctl -kf | grep --line-buffered SURF_HEIGHT_OVERRUN
```

In another:

```sh
mpv --no-config --hwdec=vaapi-copy --vo=null --ao=null --length=3 bbb-1080p30-5M.mp4
```

Stock Mesa prints `TRAP_PROP ... SURF_HEIGHT_OVERRUN` lines; the patched
driver prints none.

## 3. Surfaces can be exported (0002)

```sh
mpv --no-config --hwdec=vaapi -v bbb-1080p30-5M.mp4 2>&1 | grep -E 'autoconvert|Using hardware'
```

Stock Mesa cannot export the decoded NV12 surfaces, so mpv inserts a
conversion: `[autoconvert] Converting vaapi[nv12] -> vaapi[yuv420p]`. With the
patched driver only `Using hardware decoding (vaapi)` remains.

## 4. Exported frames match software decoding (0002)

Save this as `shot.lua`. It takes a screenshot of the window, as the GPU
rendered it, then quits:

```lua
mp.register_event("playback-restart", function()
  mp.add_timeout(1.5, function()
    mp.commandv("screenshot-to-file", os.getenv("SHOT"), "window")
    mp.command("quit")
  end)
end)
```

Capture the same frame decoded in software and through the exported surface:

```sh
SHOT=sw.png mpv --no-config --hwdec=no --pause --start=5.5 --geometry=960x540 --script=shot.lua bbb-1080p30-5M.mp4
SHOT=hw.png LIBVA_DRIVERS_PATH=$NVFIX mpv --no-config --hwdec=vaapi --pause --start=5.5 --geometry=960x540 --script=shot.lua bbb-1080p30-5M.mp4
```

Compare the two images, for example with ImageMagick:
`compare -metric MAE sw.png hw.png null:`. The patched driver differs by
rounding only (on average 0.05 on a 0–255 scale in our runs). With stock Mesa,
the conversion mpv falls back to writes U into the V plane, and the colours
are visibly wrong; 0007 fixes that conversion, see check 10.

## 5. Firefox decodes in hardware (0002, 0003)

Use a separate profile with these prefs in its `user.js`:

```js
user_pref("media.hardware-video-decoding.force-enabled", true);
user_pref("media.autoplay.default", 0);
```

Play a looping clip from a local page, for example
`<video src="bbb-1080p30-5M.mp4" autoplay loop muted>`, and log the decoder:

```sh
MOZ_LOG="timestamp,FFmpegVideo:4,MediaFormatReader:4" MOZ_LOG_FILE=/tmp/fflog \
  firefox --no-remote --profile ./test-profile file://$PWD/play.html
```

To load the patched driver from `$NVFIX`, add `LIBVA_DRIVERS_PATH=$NVFIX` and
`MOZ_DISABLE_RDD_SANDBOX=1`: the RDD sandbox only lets the decoder read
system directories.

What to look for in `/tmp/fflog*`:

| Line | Stock Mesa | Patched |
|---|---|---|
| `VA-API FFmpeg init successful` | yes | yes |
| `vaExportSurfaceHandle failed` | yes, at the first frame | no |
| `VA-API frame pts=...` | none | one per decoded frame |
| `Video decode error, disable HW acceleration` | — | not even after loops |
| `slow decode: failed to decode in time` | many | a few at start-up |

To compare CPU use, sum the CPU time of every process whose executable is in
the Firefox directory over the same 20 seconds of playback, for both drivers.

## 6. Decoders can be re-created (0003)

Loop a short clip for at least 30 seconds (check 5). Each loop destroys the
decoder and creates a new one. Stock Mesa never gets this far in Firefox, so
build a driver with 0001 and 0002 only: there the second decoder fails,
`vaRenderPicture` returns `VA_STATUS_ERROR_ALLOCATION_FAILED` (visible with
`LIBVA_TRACE=/tmp/vatrace/t`), and Firefox turns hardware decoding off. With
all three patches every loop keeps `VA-API frame` lines coming.

## 7. Uniform buffer updates reach their buffer (0004)

0004 is in the OpenGL driver, so this check needs a Mesa build with EGL and
OpenGL ES, not the VA driver. To try it on one program without replacing the
system Mesa, build with a version suffix and load the two libraries through
`LD_LIBRARY_PATH`:

```sh
cd mesa-25.2.8        # with the patches applied
echo 25.2.8-nvfix > VERSION
meson setup build -Dbuildtype=release -Dplatforms=wayland \
      -Dgallium-drivers=nouveau -Dvulkan-drivers=[] -Dglvnd=enabled \
      -Degl=enabled -Dgles2=enabled -Dglx=disabled -Dgallium-va=disabled \
      -Dllvm=disabled
ninja -C build
mkdir -p $HOME/nvfix-gl
cp build/src/egl/libEGL_mesa.so.0 build/src/gallium/targets/dri/libgallium-*.so $HOME/nvfix-gl/
```

Build and run the reproducer:

```sh
cc -O2 tests/ubo-two-contexts.c -o ubo-two-contexts -ldl
./ubo-two-contexts 20 20 8 2 1
./ubo-two-contexts 20 20 8 1 1
LD_LIBRARY_PATH=$HOME/nvfix-gl ./ubo-two-contexts 20 20 8 2 1
LD_LIBRARY_PATH=$HOME/nvfix-gl ./ubo-two-contexts 20 20 8 1 1
```

The first line printed names the driver: the patched one reports
`Mesa 25.2.8-nvfix`. Stock Mesa gets every readback wrong: with two contexts
each one shows the other's colour or black, and with one context it shows an
older colour. The patched driver gets them all right.

With GTK 4, open a menu in any application with the default renderer, for
example the main menu in Files. Files keeps running in the background, so
quit it first; otherwise the new window opens in the old process, with the
old driver:

```sh
nautilus -q
LD_LIBRARY_PATH=$HOME/nvfix-gl GSK_RENDERER=ngl nautilus
```

Stock Mesa draws the menu and the window behind it shrunken or stretched; the
patched driver draws them like `GSK_RENDERER=gl` does.

## 8. H.264 frames match software decoding (0005, 0027)

H.264 decoding is exact: every correct decoder outputs the same pixels, so
compare the MD5 of every frame decoded on the GPU with software decoding. The
bug is in B slices with temporal direct prediction, which x264 uses only when
asked, so encode a clip that uses it:

```sh
ffmpeg -i input.mp4 -an -vf scale=1280:720 -c:v libx264 -preset fast \
       -profile:v high -direct-pred temporal -bf 3 -b:v 3M bbb-temporal.mp4
ffmpeg -v error -i bbb-temporal.mp4 -pix_fmt nv12 -f framemd5 sw.md5
LIBVA_DRIVERS_PATH=$NVFIX ffmpeg -v error -hwaccel vaapi -hwaccel_output_format vaapi \
       -i bbb-temporal.mp4 -vf hwdownload,format=nv12 -f framemd5 hw.md5
diff <(grep -v '^#' sw.md5 | cut -d, -f6) <(grep -v '^#' hw.md5 | cut -d, -f6) | grep -c '^>'
```

The last command prints how many frames differ. From a 10-second 1080p clip
of Big Buck Bunny, the driver without 0005 gets 296 of 300 frames wrong; with
0005 it gets none.

VP2 GPUs have the same bug in their own decoder, which 0027 fixes. On a
GeForce 9800 GT MrNoname3 got 1699 of 1800 and 870 of 900 frames wrong in
two clips encoded with `-direct-pred temporal` without 0027, and none with
it; 0022 to 0026 are needed for clean runs there.

[`tests/h264-conformance.sh`](../tests/h264-conformance.sh) runs the same
comparison on FFmpeg's copy of the H.264 conformance streams, about 160 of
them, for any number of VA drivers at once:

```sh
tests/h264-conformance.sh ~/h264-conformance system $NVFIX
```

Each row shows a stream, whether it uses field coding and temporal direct
prediction, and how many frames each driver gets wrong; `-` means the GPU
did not decode the stream. In our run, stock Mesa got 2784 frames wrong in
48 of the 163 streams VP4 decodes, and the patched driver none.

FFmpeg before 8.0, the one in Ubuntu 24.04 included, decodes
`slice2_field_aurora4` wrongly ([ticket 11360](https://trac.ffmpeg.org/ticket/11360)),
so with it that stream shows 50 wrong frames for every driver. Compare it
with FFmpeg's reference checksums instead:

```sh
curl -s https://raw.githubusercontent.com/FFmpeg/FFmpeg/master/tests/ref/fate/h264-conformance-slice2_field_aurora4 |
       grep -v '^#' | cut -d, -f6 > fate.crc
LIBVA_DRIVERS_PATH=$NVFIX ffmpeg -v error -hwaccel vaapi -hwaccel_output_format vaapi \
       -i ~/h264-conformance/slice2_field_aurora4.264 -vf hwdownload,format=nv12,format=yuv420p \
       -f framecrc - | grep -v '^#' | cut -d, -f6 > gpu.crc
diff fate.crc gpu.crc && echo all frames match
```

Stock Mesa and the patched driver both match on all 50 frames.

## 9. A decoder stopped early leaves the GPU usable (0006)

Without downloading frames, ffmpeg quits while the GPU still decodes the last
ones, so the decoder is destroyed with work in flight:

```sh
LIBVA_DRIVERS_PATH=$NVFIX ffmpeg -hwaccel vaapi -hwaccel_output_format vaapi \
       -i bbb-1080p30-5M.mp4 -frames:v 20 -f null -
journalctl -k -n 20 | grep 'failed to idle'
```

Stock Mesa leaves `failed to idle channel` in the kernel log on the first
try, and the next program that decodes freezes the GPU: reboot before
decoding again. The patched driver leaves nothing, run after run, and two
programs can decode at the same time.

<a id="10-conversion-to-three-plane-formats-keeps-the-colours-0007"></a>

## 10. Conversion to three-plane formats keeps the colours (0007, 0029)

VA video processing converts surfaces to I420 or YV12 for players that ask
for them. Compare each plane of the converted frames with software decoding:

```sh
LIBVA_DRIVERS_PATH=$NVFIX ffmpeg -v info -hwaccel vaapi -hwaccel_output_format vaapi \
       -i bbb-1080p30-5M.mp4 -i bbb-1080p30-5M.mp4 -filter_complex \
       "[0:v]scale_vaapi=format=yuv420p,hwdownload,format=yuv420p[a];[1:v]format=yuv420p[b];[a][b]psnr" \
       -frames:v 120 -f null - 2>&1 | grep PSNR
```

Stock Mesa writes U into the V plane: `v:` is around 7 dB and the colours turn
green and magenta. With 0007, `y:`, `u:` and `v:` are all `inf`, identical to
software decoding. 0029 keeps them there now that 0002 gives nouveau's
decoders progressive buffers: without it the shaders read each frame as two
fields, every converted line blends two lines of the frame, and `y:` drops
to about 36 dB. Without 0006, let stock Mesa decode the whole clip instead
of using `-frames:v`.

The same applies to RGB frames converted to YUV:

```sh
LIBVA_DRIVERS_PATH=$NVFIX ffmpeg -v info -init_hw_device vaapi=va:/dev/dri/renderD128 \
       -filter_hw_device va -f lavfi -i testsrc2=size=1280x720:rate=30 -filter_complex \
       "[0:v]split[a][b];[a]format=bgra,hwupload,scale_vaapi=format=yuv420p,hwdownload,format=yuv420p[a2];[b]format=yuv420p[b2];[a2][b2]psnr" \
       -frames:v 60 -f null - 2>&1 | grep PSNR
```

The GPU converts colours a little differently from ffmpeg, so no plane is
exact. Stock Mesa gives `v:` around 7 dB; with 0007 `v:` is level with `u:`
(24 dB in our runs).

## 11. YUYV and UYVY surfaces leave no GPU traps (0008)

In one terminal:

```sh
journalctl -kf | grep --line-buffered -E 'RT_FAULT|trapped write'
```

In another, upload a few YUYV frames and read them back, without decoding
anything:

```sh
LIBVA_DRIVERS_PATH=$NVFIX ffmpeg -v error -init_hw_device vaapi=va:/dev/dri/renderD128 \
       -filter_hw_device va -f lavfi -i testsrc2=size=1280x720:rate=30 \
       -vf format=yuyv422,hwupload,hwdownload,format=yuyv422 -frames:v 5 -f framemd5 -
```

Stock Mesa logs nothing here, because its clears never cover these
surfaces (the bug 0001 fixes). A driver built with 0001 but without 0008
logs `TRAP_PROP ... RT_FAULT` and `trapped write ... PAGE_NOT_PRESENT` for
every surface; `format=uyvy422` does the same. mpv creates such surfaces
when it starts with `--hwdec=vaapi`, to learn which formats it can upload:
6 lines with that driver. The fully patched driver logs none, and the MD5s
match those of the same command without `hwupload,hwdownload,`.

## 12. Monochrome H.264 decodes (0009)

Run [`tests/h264-conformance.sh`](../tests/h264-conformance.sh) as in
check 8 and look at the two monochrome streams, `FRext_HPCAMOLQ_BRCM_B` and
`FRext_HPCVMOLQ_BRCM_B`. Stock Mesa gets all 100 frames of each wrong:
the pictures do not show the stream at all. The patched driver gets none
wrong.

## 13. Interlaced H.264 with MBAFF decodes (0010)

In the same output, nine streams enable MBAFF and also code field pictures:
`CAPAMA3_Sand_F`, `CVMAPAQP3_Sony_E`, `MR9_BT_B`, `cama1_vtc_c`,
`cama2_vtc_b`, `cama3_vtc_b`, `FRext_FRExt2_Panasonic`,
`FRext_FRExt4_Panasonic` and `FRext_HPCAMAPALQ_BRCM_B`. Stock Mesa gets 375
of their frames wrong, the patched driver none.

## 14. Brave imports decoded frames (0011)

GF100 and later GPUs only. Brave imports frames through GBM and EGL, not the
VA driver, so this check needs the whole patched Mesa, such as the PPA's,
instead of `$NVFIX`. Start Brave from a terminal, with the options in
[SETUP.md](SETUP.md#brave-and-other-chromium-browsers) if your version needs
them, and play an H.264 video. Without 0011 its log repeats `nullptr returned from gbm_bo_import`
and `Restarting GPU process due to unrecoverable error`, and playback falls
back to software decoding; on a GT 710 the log repeats
`eglCreateImage failed with 0x3009` instead, and the picture is garbled.
With 0011 there are no such lines, and `brave://media-internals` shows
`VaapiVideoDecoder` for the whole video.

## 15. glClearTexImage clears textures (0001)

0001 also fixes `glClearTexImage` in the OpenGL driver: since Mesa 25.2 it
reaches the same clear hooks with a template on the stack, on every GPU from
G80 on. 0012 makes the same fix in nv30, the driver of the NV30 and NV40
families (GeForce FX to 7), and was only built. Kush Chandak wrote
two reproducers. [`tests/cleartex.c`](../tests/cleartex.c) clears a depth
texture and a colour texture, reads them back and counts the texels that are
wrong; the exit status is 1 if any are. With the Mesa build of check 7:

```sh
cc -O0 tests/cleartex.c -o cleartex -ldl
./cleartex
LD_LIBRARY_PATH=$HOME/nvfix-gl ./cleartex
```

[`tests/clear-test.html`](../tests/clear-test.html) does the same through
WebGL: 1980 checks on colour and depth textures of several formats, sizes
and layouts. Open it in a Chromium-based browser, whose ANGLE clears new
textures with `glClearTexImage`, with the whole patched Mesa as in check 14;
the result appears on the page at the end. With stock Mesa, both can make
the kernel log GPU errors.

With the PPA installed, `cleartex` can also run on Ubuntu's own Mesa without
removing the PPA: download the two packages in the version the PPA's is
built from (`apt-cache policy mesa-libgallium` lists it, without `+nvfix`),
extract them and point the EGL loader at them:

```sh
v=25.2.8-0ubuntu0.24.04.5
apt-get download mesa-libgallium=$v libegl-mesa0=$v
for d in *.deb; do dpkg-deb -x $d stock; done
L=$PWD/stock/usr/lib/x86_64-linux-gnu
echo "{\"file_format_version\":\"1.0.0\",\"ICD\":{\"library_path\":\"$L/libEGL_mesa.so.0\"}}" > stock.json
__EGL_VENDOR_LIBRARY_FILENAMES=$PWD/stock.json LD_LIBRARY_PATH=$L ./cleartex
```

The first line printed then names the version without `+nvfix`. Results on
the GT 710 (Kepler) are Kush's, with Mesa 26.0.8; those on the GT 240M ours,
with Mesa 25.2.8:

| | `cleartex`: depth texels wrong | `cleartex`: colour texels wrong | `clear-test.html` |
|---|---|---|---|
| GT 710, stock Mesa | 4094 of 4096 | 4096 of 4096 | context lost after 9 checks; the kernel logs `DATA_ERROR` and `ZETA_STORAGE_TYPE_MISMATCH` |
| GT 710, with the patches | 0 | 0 | 1980 of 1980 pass, no kernel messages |
| GT 240M, stock Mesa | 4083 of 4096 | 4096 of 4096 | not run; `cleartex` makes the kernel log `DATA_ERROR` (`INVALID_VALUE` on method `0fe4`) and a `DMA_PUSHER` error |
| GT 240M, with the patches | 0 | 0 | 1980 of 1980 pass, no kernel messages |

The GT 240M row was measured again on 11 November 2026 with 0001 as
reviewed in Mesa and 0013, with the same results.

## 16. VC-1 Simple and Main decode (0014)

VP3 to VP5 only. VC-1 decoding is exact too, so compare with software
decoding as in check 8, on `SMM0015.rcv`, a VC-1 Main stream from
[FFmpeg's test suite](https://fate-suite.ffmpeg.org/vc1/):

```sh
curl -O https://fate-suite.ffmpeg.org/vc1/SMM0015.rcv
ffmpeg -v error -flags +bitexact -i SMM0015.rcv -pix_fmt nv12 -f framemd5 sw.md5
LIBVA_DRIVERS_PATH=$NVFIX ffmpeg -v error -hwaccel vaapi -hwaccel_output_format vaapi \
       -i SMM0015.rcv -vf hwdownload,format=nv12 -f framemd5 hw.md5
diff <(grep -v '^#' sw.md5 | cut -d, -f6) <(grep -v '^#' hw.md5 | cut -d, -f6) | grep -c '^>'
```

`-flags +bitexact` keeps FFmpeg's VC-1 decoder off the approximate x86
functions it may otherwise pick. Without it the reference itself can be
off: on the GT 240M's Core 2 with FFmpeg 6.1.1, `sb-spl-q60.avi` seemed to
differ in 26 of 60 frames, and with it all 60 match.

With 0014 no frame of the 25 differs. Without it every frame is garbage
and the video engine hangs on frame 16, so test a driver without 0014 only
with 0006 and `-frames:v 15`. VC-1 Simple compares the same way, for
example with
[`sb-spl-q80.avi`](https://samples.ffmpeg.org/V-codecs/WMV9/sb_wmv9_samples/sb-spl-q80.avi):
with 0014 no frame differs.

## 17. Interlaced VC-1 decodes on the GPU (0015)

VP4 of GT21x and Fermi (GF100 to GF116) only: on VP3 and on VP5 (GF117,
GF119 and Kepler) interlaced pictures are still refused. `SA10143.vc1`, from the same test suite, codes every field as a
picture of its own; `ilaced_twomv.vc1` mixes fields with interlaced frames.
Compare both with software decoding as in check 16:

```sh
curl -O https://fate-suite.ffmpeg.org/vc1/SA10143.vc1
curl -O https://fate-suite.ffmpeg.org/vc1/ilaced_twomv.vc1
```

With 0015 no frame differs: 30 of 30 for `SA10143.vc1`, and 13 of 13 for
`ilaced_twomv.vc1`, which is 1080 lines high and so needs 0018 too.
Without 0015 every frame of `SA10143.vc1` is wrong from its second field
on, and `ilaced_twomv.vc1` can hang the video engine: do not try it.

Where interlaced pictures are refused, mpv falls back to software decoding:

```sh
LIBVA_DRIVERS_PATH=$NVFIX mpv -v --hwdec=vaapi-copy --vo=null --frames=20 SA10143.vc1 2>&1 |
       grep -E 'hardware decoding|software decoding'
```

There, after `Trying hardware decoding via vc1-vaapi-copy.`, mpv prints
`Error while decoding frame (hardware decoding)!` three times, then
`Using software decoding.`, and the kernel log has no GPU errors. On a
GT21x it prints `Using hardware decoding (vaapi-copy).` and no errors.

## 18. Exported buffers report their size (0016)

Every GPU nouveau decodes video on. [`tests/va-export-size.c`](../tests/va-export-size.c)
exports one NV12 surface and prints, for each buffer object, the size the
driver reports and the size of the buffer itself. It needs `libva-dev`:

```sh
cc -o va-export-size tests/va-export-size.c -lva -lva-drm
LIBVA_DRIVERS_PATH=$NVFIX ./va-export-size 1920 1080
```

With 0016 both sizes match on every line and it exits with 0. Without it
the reported size is 0, the line ends in `<-- differs` and it exits with 2.

## 19. H.264 High 10 goes to the CPU (0017)

Every GPU nouveau decodes H.264 on. `vainfo` must not list
`VAProfileH264High10`, and FFmpeg must decode a 10-bit stream in software.
`PPH10I1_Panasonic_A.264` is one of the High 10 streams of FFmpeg's H.264
conformance suite:

```sh
LIBVA_DRIVERS_PATH=$NVFIX vainfo | grep H264
curl -O https://fate-suite.ffmpeg.org/h264-conformance/FRext/PPH10I1_Panasonic_A.264
ffmpeg -v error -i PPH10I1_Panasonic_A.264 -pix_fmt yuv420p10le -f framemd5 sw.md5
LIBVA_DRIVERS_PATH=$NVFIX ffmpeg -v warning -hwaccel vaapi -i PPH10I1_Panasonic_A.264 \
       -pix_fmt yuv420p10le -f framemd5 hw.md5
diff <(grep -v '^#' sw.md5 | cut -d, -f6) <(grep -v '^#' hw.md5 | cut -d, -f6) | grep -c '^>'
```

With 0017 the list stops at `VAProfileH264High`, the second `ffmpeg`
prints `Failed setup for format vaapi: hwaccel initialisation returned
error.` and no frame of the 10 differs. Without it `vainfo` lists High 10,
FFmpeg decodes the stream on the GPU and every frame is wrong. 8-bit H.264
must still decode on the GPU, as in check 8.

## 20. VC-1 with a height that is not a multiple of 16 decodes (0018)

VP3 to VP5 only. `vc1-wmapro.ism`, from FFmpeg's
[`isom` samples](https://fate-suite.ffmpeg.org/isom/), is 240×104. Compare
it with software decoding as in check 16, with `-an` in both commands for
its audio track:

```sh
curl -O https://fate-suite.ffmpeg.org/isom/vc1-wmapro.ism
```

With 0018 no frame of the 120 differs. Without it 118 do, from the bottom
edge up: VP took the height rounded up to 112 lines.

<a id="21-mpeg-2-decodes-within-the-idct-tolerance-0019-0021"></a>

## 21. MPEG-2 decodes within the IDCT tolerance (0019, 0021, 0030–0033)

VP2 to VP5. MPEG-2 decoders do not have to match bit for bit: ISO/IEC
13818-4 only asks that, from the same reference frames, no sample differs
by more than 2 from the reference decoder, so P and B frames drift by a
few levels. `tcela-6-slices` is one of the MPEG-2 conformance streams,
`t.mpg` one of FFmpeg's samples, with field pictures and the bottom field
first. This prints the largest difference from software decoding, in the
Y plane, over all frames but the last:

```sh
curl -o tcela-6.m2v https://samples.ffmpeg.org/MPEG-VOB/mpeg2dec-streams/tcela/tcela-6-slices/stream
curl -O https://fate-suite.ffmpeg.org/mpeg2/t.mpg
for f in tcela-6.m2v t.mpg; do
  s=$(ffprobe -v error -select_streams v:0 -show_entries stream=width,height -of csv=s=x:p=0 $f | head -n 1 | cut -d x -f 1,2)
  ffmpeg -v error -flags +bitexact -idct simple -i $f -an -pix_fmt nv12 -f rawvideo -y sw.nv12
  LIBVA_DRIVERS_PATH=$NVFIX ffmpeg -v error -hwaccel vaapi -hwaccel_output_format vaapi -i $f -an \
         -vf hwdownload,format=nv12 -f rawvideo -y hw.nv12
  ffmpeg -v error -f rawvideo -pix_fmt nv12 -s $s -i hw.nv12 -f rawvideo -pix_fmt nv12 -s $s -i sw.nv12 \
         -lavfi "[0]format=yuv420p[a];[1]format=yuv420p[b];[a][b]blend=all_mode=difference,signalstats,metadata=print:file=-" \
         -f null - | grep -o 'YMAX=[0-9]*' | cut -d = -f 2 | sed '$d' | sort -n | tail -1
done
```

The last frame of `t.mpg` comes in two packets, one field each, and
FFmpeg's VA-API decoding fails on its second field (`hardware accelerator
failed to decode first field`), whatever the driver; that is why the
comparison leaves the last frame out.

With 0019 and 0021 both stay at a few levels: 2 for `tcela-6`, 7 for
`t.mpg` on a GeForce GT 240M. Without 0019 `tcela-6` reaches 23, in its
intra frame too; without 0021 `t.mpg` goes over 200.

VP2 GPUs need 0030 to 0033 as well. On a GeForce 9800 GT MrNoname3 got 3
for `tcela-6` with them, and 5 for `t.mpg`; without them `tcela-6`
reached 28 and `t.mpg` 255. Łukasz Wojniłowicz got 3 and 5 on a G96.

## 22. ~~H.264 keeps one decoder when the reference count changes (0020)~~

0020 was dropped in December 2026 ([Mesa !47149](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/47149)), so with the
current patches the decoder is recreated at each change, which 0006 makes
safe. The check stays as a record of the measurements.

Two short 1080p segments, one with 6 reference frames and one with 1,
joined ten times. Each segment has its own SPS, so the reference count
changes 19 times in one stream:

```sh
ffmpeg -v error -f lavfi -i testsrc2=size=1920x1080:rate=30 -t 0.5 -c:v libx264 \
       -x264-params ref=6:bframes=3 -pix_fmt yuv420p -f h264 seg6.h264
ffmpeg -v error -f lavfi -i testsrc2=size=1920x1080:rate=30 -t 0.5 -c:v libx264 \
       -x264-params ref=1:bframes=0 -pix_fmt yuv420p -f h264 seg1.h264
for i in 1 2 3 4 5 6 7 8 9 10; do cat seg6.h264 seg1.h264; done > switch.h264
ffmpeg -v error -i switch.h264 -pix_fmt yuv420p -f framemd5 sw.md5
LIBVA_DRIVERS_PATH=$NVFIX ffmpeg -v error -hwaccel vaapi -i switch.h264 -pix_fmt yuv420p -f framemd5 hw.md5
diff <(grep -v '^#' sw.md5 | cut -d, -f6) <(grep -v '^#' hw.md5 | cut -d, -f6) | grep -c '^>'
```

No frame of the 300 differs, with or without 0020. Without it the VA
frontend destroys and recreates the decoder at each of the 19 changes
(about 17 ms each on a GeForce GT 240M, which `ffmpeg -benchmark` shows);
with it the decoder is created once. On stock Mesa, without 0006, each
recreation tears down a decoder that may still be working: run this check
there only if you can reboot.

## 23. VP2 lists no encoder (0034)

VP2 only: it decodes MPEG-2 and H.264 but has no encoder.

```sh
LIBVA_DRIVERS_PATH=$NVFIX vainfo | grep -E 'MPEG2|H264'
```

With 0034 every line ends in `VAEntrypointVLD`. Without it each profile
is listed a second time with `VAEntrypointEncSlice`, and programs that
pick that entry fail when they create the encoder.

## 24. H.264 with several slices decodes on VP2 (0035)

VP2 only: VP3 to VP5 already got the number of slices. Encode the same clip
with one and with four slices per picture and compare with software
decoding, as in check 8:

```sh
for s in 1 4; do
  ffmpeg -v error -y -f lavfi -i testsrc2=size=1280x720:rate=30 -frames:v 60 -pix_fmt yuv420p \
         -c:v libx264 -preset veryfast -profile:v baseline -x264-params slices=$s s$s.h264
  ffmpeg -v error -y -i s$s.h264 -pix_fmt nv12 -f framemd5 sw$s.md5
  LIBVA_DRIVERS_PATH=$NVFIX ffmpeg -v error -y -hwaccel vaapi -hwaccel_output_format vaapi \
         -i s$s.h264 -vf hwdownload,format=nv12 -f framemd5 hw$s.md5
  echo "$s slices: $(diff <(grep -v '^#' sw$s.md5 | cut -d, -f6) <(grep -v '^#' hw$s.md5 | cut -d, -f6) | grep -c '^<') frames differ"
done
```

With 0035 both lines say 0. Without it every frame of the second clip
differs, and most of the picture is green. The script is parisnas-hub's,
from [issue #13](https://github.com/francesco-stimola/mesa-nouveau-fixes/issues/13).

In the conformance streams of check 8, `CVNLFI1_Sony_C` and
`CVNLFI2_Sony_H` are field pictures with seven slices each: 17 frames of 17
differ without 0035, none with it.

## 25. The VA driver opens again on the same file (0036)

Every GPU nouveau decodes video on. [`tests/va-reopen.c`](../tests/va-reopen.c)
opens the VA driver, creates and destroys an H.264 decoder and closes the
driver, 50 times on the same DRM file. It needs `libva-dev`:

```sh
cc -o va-reopen tests/va-reopen.c -lva -lva-drm
LIBVA_DRIVERS_PATH=$NVFIX LIBVA_DRIVER_NAME=nouveau ./va-reopen
```

With 0036 it opens 50 times out of 50 and exits with 0. Without it
`vaInitialize()` can fail with "resource allocation failed" from the second
time on. The kernel log has no GPU errors either way.
