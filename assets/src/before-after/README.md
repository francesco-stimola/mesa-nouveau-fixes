# Before/after GIFs

How the GIFs in the README's [Fixes](../../../README.md#fixes) section were
made, on a GeForce GT 240M with Ubuntu's Mesa 25.2.8. "Without"
is a VA driver built with [`scripts/build-va-driver.sh`](../../../scripts/build-va-driver.sh)
from every patch but that one; "with" is built from all of them. For 0019
and 0020, "without" is the v1.9.0 package (0001–0018), and for 0021 the
same patches plus 0019: the patches it also lacks touch other code.

## Video panels

[`grab.sh`](grab.sh) decodes a whole clip through VA-API with the given
driver and saves some of its frames as PNG; [`video-gif.py`](video-gif.py)
crops both sequences and puts them side by side. [`hotspot.py`](hotspot.py)
finds the area where two sequences differ the most, which is how the crop of
`h264-blocks.gif` was chosen.

`bbb-yt.mp4` is 0:50–1:15 of Big Buck Bunny as YouTube serves it in H.264
720p60. The `.264` streams come from FFmpeg's H.264 conformance suite, which
[`tests/h264-conformance.sh`](../../../tests/h264-conformance.sh) downloads.
`$WITHOUT` is the driver without the patch, `$WITH` the one with all of them.

```sh
# 0005
sh grab.sh $WITHOUT bbb-yt.mp4 1380 1499 4 before
sh grab.sh $WITH bbb-yt.mp4 1380 1499 4 after
python3 video-gif.py before after h264-blocks.gif 0005 112 272 640 360 1.0 66

# 0007: frames converted to I420 by VA video processing
VPP=scale_vaapi=format=yuv420p,hwdownload,format=yuv420p
sh grab.sh $WITHOUT bbb-yt.mp4 600 719 6 before $VPP
sh grab.sh $WITH bbb-yt.mp4 600 719 6 after $VPP
python3 video-gif.py before after vpp-colours.gif 0007 0 0 1280 720 0.5 100

# 0029: the same conversion, on the clip of TESTING.md check 10; a third
# panel shows how far the two sequences differ, 8 times over, and the
# crop is the one hotspot.py picks (hotspot.py before after 480 270)
sh grab.sh $WITHOUT bbb-1080p30-5M.mp4 120 239 6 before $VPP
sh grab.sh $WITH bbb-1080p30-5M.mp4 120 239 6 after $VPP
python3 video-gif.py --diff 8 \
        --note "Difference ×8 between the two: without 0029 every converted line blends two lines of the frame.
Luma PSNR against software decoding: 35.8 dB without 0029; with it the conversion is identical on all three planes." \
        before after vpp-detail.gif 0029 672 496 480 270 1.0 100

# 0009, with software decoding as a reference
sh grab.sh sw FRext_HPCVMOLQ_BRCM_B.264 0 99 10 sw
sh grab.sh $WITHOUT FRext_HPCVMOLQ_BRCM_B.264 0 99 10 before
sh grab.sh $WITH FRext_HPCVMOLQ_BRCM_B.264 0 99 10 after
python3 video-gif.py --ref sw \
        --note "Without 0009 the GPU decodes nothing of this video and outputs an old picture left in video memory instead." \
        before after h264-monochrome.gif 0009 0 0 352 288 1.25 250

# 0010
sh grab.sh $WITHOUT FRext_HPCAMAPALQ_BRCM_B.264 196 235 2 before
sh grab.sh $WITH FRext_HPCAMAPALQ_BRCM_B.264 196 235 2 after
python3 video-gif.py before after h264-interlaced.gif 0010 0 0 352 288 1.25 100

# 0014: without it the video engine hangs on frame 16, so both drivers
# decode only the first 15 frames (the driver without 0014 has 0006)
FRAMES=15 sh grab.sh $WITHOUT SMM0015.rcv 0 14 1 before
FRAMES=15 sh grab.sh $WITH SMM0015.rcv 0 14 1 after
python3 video-gif.py before after vc1-main.gif 0014 0 0 720 576 0.6 200

# 0015: frames saved by mpv; the count in the note compares each frame's
# framemd5 checksum with FFmpeg's software decoding
for s in before:$WITHOUT after:$WITH; do
  LIBVA_DRIVERS_PATH=${s#*:} mpv --no-config --hwdec=vaapi-copy --vo=image \
    --vo-image-format=png --vo-image-outdir=${s%%:*} --frames=20 --no-audio SA10143.vc1
done
python3 video-gif.py --note "Without 0015 the GPU decodes the second field of each frame wrongly.
Without 0015, 30 of 30 frames differ from software decoding; with 0015, none." \
        before after vc1-interlaced.gif 0015 0 0 720 480 0.6 200

# 0018: the error is too small to see at first, so a third panel shows how
# far the two sequences differ, 32 times over; with 0018 every frame matches
# software decoding. The count in the note compares each frame's framemd5
# checksum with FFmpeg's software decoding.
sh grab.sh $WITHOUT vc1-wmapro.ism 0 119 2 before
sh grab.sh $WITH vc1-wmapro.ism 0 119 2 after
python3 video-gif.py --diff 32 \
        --note "Difference from software decoding ×32: without 0018 it starts at the bottom edge and creeps up.
Without 0018, 118 of 120 frames differ from software decoding; with 0018, none." \
        before after vc1-height.gif 0018 0 0 240 104 1.5 100

# 0019: a third panel shows how far the two sequences differ, 16 times
# over; the numbers in the note come from the comparison of TESTING.md
# check 21 on the whole stream
sh grab.sh $WITHOUT Tek-5-long.m2v 0 57 3 before
sh grab.sh $WITH Tek-5-long.m2v 0 57 3 after
python3 video-gif.py --diff 16 \
        --note "Difference ×16 between the two: without 0019 the GPU gets the quantiser matrices transposed.
In I frames, without 0019 up to 30 levels from software decoding; with 0019 at most 1 (MPEG-2 allows 2)." \
        before after mpeg2-matrix.gif 0019 272 240 352 240 1.0 100

# 0021: only the frames coded as field pictures come out wrong
sh grab.sh $WITHOUT sony-ct1.m2v 0 58 2 before
sh grab.sh $WITH sony-ct1.m2v 0 58 2 after
python3 video-gif.py \
        --note "Without 0021 the GPU mixes up which field comes first when a frame starts with the bottom one.
Largest difference from software decoding: 218 levels without 0021, 3 with it." \
        before after mpeg2-fields.gif 0021 0 0 352 224 1.25 133
```

`SMM0015.rcv` (VC-1 Main) and `SA10143.vc1` (VC-1 Advanced, field
interlaced) come from [FFmpeg's test suite](https://fate-suite.ffmpeg.org/vc1/),
`vc1-wmapro.ism` (VC-1 Advanced, 240×104, with B frames) from its
[`isom` samples](https://fate-suite.ffmpeg.org/isom/).
`Tek-5-long.m2v` (frame pictures) and `sony-ct1.m2v` (field pictures with
the bottom field first) are MPEG-2 conformance streams (ISO/IEC 13818-4),
from the copy at
[samples.ffmpeg.org](https://samples.ffmpeg.org/MPEG-VOB/mpeg2dec-streams/):
`tek/Tek-5-long/stream` and `sony/sony-ct1/stream`.

## Terminal panels

[`term-gif.py`](term-gif.py) draws two terminal transcripts side by side:

```sh
python3 term-gif.py term/0001-before.txt term/0001-after.txt video-start-traps.gif 0001
```

The transcripts in [`term`](term) are the output of the commands at their
top, run with each driver and shortened by hand: long lines are cut to fit,
and repeated Firefox log lines are counted instead of listed. The left side
of 0006 is the kernel log from 17 October 2026, when the bug was found, not a
new run: every run of that bug hangs the GPU until a reboot.

0011 changes nothing on the GT 240M. Its transcripts are Youssef Mahmoud's
Brave logs on a Kepler GK104, attached to
[issue #2](https://github.com/francesco-stimola/mesa-nouveau-fixes/issues/2)
and used with his permission: Mesa main with the other ten patches, then
with all eleven. The last lines on the right come from his screenshot of
`brave://media-internals`.

```sh
python3 term-gif.py term/0011-before.txt term/0011-after.txt brave-import.gif 0011
```

0016's transcripts are the output of
[`tests/va-export-size.c`](../../../tests/va-export-size.c) on the GT 240M,
with every patch but 0016 and with all sixteen. The warning on the left is
the one GStreamer's VA plugin prints for each plane when the size is 0, as
reported in [issue #5](https://github.com/francesco-stimola/mesa-nouveau-fixes/issues/5).

```sh
python3 term-gif.py term/0016-before.txt term/0016-after.txt export-size.gif 0016
```

0017 compares each frame with FFmpeg's software decoding through
`framemd5`, with every patch but 0017 and with all of them.
`PPH10I1_Panasonic_A.264` comes from FFmpeg's H.264 conformance suite
(`FRext`).

```sh
python3 term-gif.py term/0017-before.txt term/0017-after.txt h264-high10.gif 0017
```

0020's transcripts count the GPU channels Mesa opens, one for each
decoder, and time the decode. `refs-switch.h264` is made like
`switch.h264` in [TESTING.md](../../../docs/TESTING.md) check 22; the
fixed counts in the comments come from two streams that repeat the
6-reference or the 1-reference part 20 times.

```sh
python3 term-gif.py term/0020-before.txt term/0020-after.txt h264-joined.gif 0020
```

0034's transcripts are Łukasz Wojniłowicz's `vainfo` on a G96, posted in
[Mesa !45340](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/45340)
and used with his permission: on the left the `mesa-26.2.8` series of 5
December 2026, without 0034; on the right Fedora's Mesa 26.2.8 and RPM
Fusion's mesa-freeworld, rebuilt with the patches of 6 December. Fedora's
package builds the patent-free codecs, MPEG-2 among them, and
mesa-freeworld only the ones its spec lists, H.264 but not MPEG-2, so each
lists part of them.

```sh
python3 term-gif.py term/0034-before.txt term/0034-after.txt vp2-entrypoints.gif 0034
```
