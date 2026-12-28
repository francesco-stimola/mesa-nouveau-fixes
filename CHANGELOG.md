# Changelog

## Unreleased

- **0036, opening the VA driver again on the same DRM file.** Mesa left its
  device object behind in the kernel when a program closed the driver, so
  opening it again could fail, and Chrome decoded on the CPU. parisnas-hub
  reported it
  ([issue #13](https://github.com/francesco-stimola/mesa-nouveau-fixes/issues/13)),
  and the fix is Arkadi Shishlov's (Mesa
  [!47781](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/47781),
  TESTING, check 25). It is in every series.

## 2.3.0 - 2026-12-28

- **0035, H.264 with several slices on VP2.** nouveau always told VP2's
  bitstream engine that a picture has one slice, so only the first was
  decoded and the rest of the picture stayed green. parisnas-hub reported
  it from a GeForce 8400M GT
  ([issue #13](https://github.com/francesco-stimola/mesa-nouveau-fixes/issues/13)),
  and MrNoname3 found the cause in a trace of NVIDIA's driver, wrote the
  fix and tested it on a GeForce 9800 GT: streams with 3 to 8 slices per
  picture, field pictures included, now match software decoding (TESTING,
  check 24). It is in every series.
- **0020 dropped.** It made the VA frontend recreate the H.264 decoder
  only when a stream needs more references. With 0006 recreating the
  decoder is safe, and no real stream was found that needs the change, so
  Mesa's maintainers would rather leave it out
  ([!47149](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/47149)), and it leaves the series too. Its
  number isn't reused; its README section and TESTING check 22 stay,
  struck through, as a record of the measurements.
- **Tested-by on 0019 from r600.** Patrick Lerda, who works on Mesa's
  r600 driver, tested 0019 there: the overall result of its MPEG-2 decoder
  doesn't change (Mesa
  [!47148](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/47148)),
  as the README and the patch's message now say.
- **Tested-by.** 0005 and 0006 carry Arthur Koba's `Tested-by`: on a
  GeForce GT 630 (GF108) with Mesa 26.0.8, three security camera clips
  match software decoding frame for frame, and FFmpeg no longer hangs the
  GPU when it closes its decoder. The README says so under 0006.
- **Mesa 26.3** is what Debian testing and unstable and Fedora 44 and 45
  ship now: `patches/mesa-26.2.8` applies to it without fuzz.
  `build-fedora-package.sh` failed on Fedora's new spec file, which is
  split into several files, and works again.
- **README** asks the people these patches helped to star the repository,
  and says how the project started.

## 2.2.0 - 2026-12-07

- **0034, VP2 offers only decoding.** nouveau told the VA frontend that
  VP2 supports MPEG-2 and H.264 whatever the entrypoint, so `vainfo`
  listed `VAEntrypointEncSlice` next to every decoding profile, although
  VP2 has no encoder. Łukasz Wojniłowicz found it on a G96 and tested the
  fix there (TESTING, check 23); the README shows the `vainfo` before and
  after.
- **Mesa merge requests.** 0019 and 0020 change code that every Mesa
  driver runs, so they left !45340 for merge requests of their own,
  [!47148](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/47148) and [!47149](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/47149), as Dave Airlie suggested;
  0034 joined !45340.
- **0002 and 0029 as in !46660 v10.** 0002 no longer changes the VA
  frontend: nouveau's progressive buffers are enough, and Mesa will remove
  the frontend's code for interlaced surfaces separately. 0029 makes its
  change in the case without deinterlacing, as asked in Mesa's review. On
  the GT 240M both give the same results as 2.1.0.
- **Tested-by.** 0002, 0019, 0022 to 0028 and 0030 to 0034 carry Łukasz
  Wojniłowicz's `Tested-by`: on a G96, check 21 gives the same results as
  MrNoname3's 9800 GT, check 8 finds no frame that differs in two minutes
  of 1080p H.264, and check 23 lists no encoder. From Mesa 25.3 on, which has no VDPAU, 0019's message no longer
  mentions it.
- **Ubuntu 26.04** moved to Mesa 26.2.4: the PPA builds it with
  `patches/mesa-26.2`. No distribution here ships Mesa 26.0 any more, so
  `patches/mesa-26.0` is gone.
- **`patches/mesa-26.2.8`**, for Debian testing and unstable and Fedora 44
  and 45: the patches of `mesa-26.2` without the eight that Mesa 26.2.8
  already has. Debian testing moved to Mesa 26.2.8 (26.2.8-2) in early
  December.
- **TESTING, check 21** works with FFmpeg 7.1 and later, where `ffprobe`
  prints the size of `t.mpg` twice, and leaves out the last frame of
  `t.mpg`, which FFmpeg's VA-API decoding gets wrong on any driver. Found
  by Łukasz Wojniłowicz.
- **Known limit.** On Kepler, H.264 streams with MBAFF frames are wrong
  with or without the patches (issue #10, Youssef Mahmoud's GK104): an
  older problem of nouveau, now listed under 0010 in the README.
- **GPU clocks.** The README adds a G96 to the reasons not to change the
  level while the desktop runs: H.264 decoding was slow and hung after a
  change at run time, and is smooth with the level set at boot.
- **`scripts/build-va-driver.sh`** with an empty patch folder builds Mesa
  as it is, without the `-nvfix` suffix, to compare a driver without the
  patches against one with them.

## 2.1.0 - 2026-11-29

- **0030 to 0033, MPEG-2 on VP2, by MrNoname3.** Four fixes for the VP2
  decoder of GeForce 8, 9 and GT200 GPUs, where P and B frames differed
  from software decoding by 25 to 255 levels and field pictures came out
  as garbage: non-intra blocks dequantised with the intra formula, field
  pictures without their motion vectors or field information, dual prime
  vectors, and skipped and vectorless macroblocks. With them the I frames
  of every MPEG-2 conformance stream VP2 decodes but two stay within 1
  level of software decoding, and the P and B frames within 5. 0030 to
  0032 also change Mesa's MPEG-2 bitstream parser, which in Mesa 25.2 feeds
  Mesa's shader MPEG-2 decoder as well, for older radeon GPUs and nouveau's
  NV30 family; that is not tested. MrNoname3 wrote and tested them on a
  GeForce 9800 GT: thanks! They are also in
  [!45340](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/45340).
- **0021: the field after a second field starts a new frame**, as
  MrNoname3 suggested, even when the next frame reuses the same surface at
  once; before, it could be taken for a second field. The MPEG-2
  conformance streams give the same results as before on the GT 240M.
- **Debian testing** moved to Mesa 26.2.7 and now takes
  `patches/mesa-26.2`, as unstable does; `patches/mesa-26.1` stays for
  Debian 13 with backports.

## 2.0.0 - 2026-11-29

- **0002 is now the driver series of Mesa's review.** nouveau's decoders
  get progressive buffers, which the VA frontend can export, instead of
  the progressive copy that 0002 made in the frontend up to 1.10.0. On VP3
  to VP5 the video post-processor writes the whole frame, on VP2 a shader
  on the 3D engine weaves the fields after each picture, and on GF100 and
  later video buffers can be created with modifiers, for GStreamer's VA
  plugin. It is
  four commits of
  [!46660](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/46660),
  which also carries 0027, 0029 and a cleanup that touches other drivers,
  left out here; on Mesa 25.2 the weave shader uses `nir_txf_deref()`. The old 0002 stays on the
  `legacy` branch, with the rest of 1.10.0.
- **0022 to 0028, H.264 on VP2, by MrNoname3.** Six fixes for the VP2
  decoder of GeForce 8, 9 and GT200 GPUs: GPU errors at decoder creation,
  decoders destroyed while the engines still work, motion vectors and
  reference places that gave wrong frames (temporal direct B pictures
  included), an mbring clear that ended in a GPU hang with a 720p video,
  and an uncleared vpring that sometimes mixed up the fields. With 0028
  the two video engines work on consecutive frames at once, and 1080p
  H.264 decodes at 46 to 48 frames a second instead of 26 to 27. MrNoname3
  wrote and tested them on a GeForce 9800 GT: thanks! 0027 is also in
  !46660.
- **0029, conversions with progressive buffers.** With the new 0002, VA
  video processing converted NV12 frames to I420 through shaders that read
  the source as two fields, so every converted line blended two lines of
  the frame and the luma fell to 36 dB PSNR. 0029 reads progressive
  sources as they are, and the converted frames match software decoding
  again (TESTING, check 10). It changes compositor code that Mesa drivers
  without compute video processing share, and is also in !46660.
- **Tested-by.** The patches carry the `Tested-by` lines of the same
  commits in Mesa, for Youssef Mahmoud and MrNoname3, and the README has a
  section that thanks them.
- **VC-1 at high quantizers matches after all.** `sb-spl-q60.avi`, which
  the README listed as off by one in a near-black sample, matches software
  decoding on every frame once the reference is decoded with `-flags
  +bitexact`: the difference came from FFmpeg's approximate x86 code, not
  from the GPU. TESTING's VC-1 checks now use that flag; SMM0005 still
  differs, as with NVIDIA's driver.

## 1.10.0 - 2026-11-28

- **0019, MPEG-2 quantiser matrices.** Since 2019 Mesa's VA frontend has
  handed the drivers the MPEG-2 quantiser matrices transposed, so every
  intra frame differed from software decoding by more than the standard
  allows: by up to 30 levels in the conformance streams and in a DVD, and
  by far more with a strongly asymmetric matrix. 0019 puts them back in
  the right order. On the GT 240M every MPEG-2 conformance stream (ISO/IEC
  13818-4) now stays within the IDCT tolerance. radeon and radeonsi read
  the same matrices and should be fixed too, but that is not tested.
- **0021, MPEG-2 field pictures with the bottom field first.** nouveau
  worked out which field of a frame came second from a flag that is
  always 0 in field pictures, so streams whose frames start with the
  bottom field decoded with large errors. 0021 works it out from the order
  in which the fields arrive.
- **0020, H.264 decoder recreated less often. It goes with 0006.** The VA
  frontend destroyed and recreated the decoder whenever a new SPS changed
  the number of reference frames, also when it went down, for example
  where two streams are joined. 0020 recreates it only when more
  references are needed. On nouveau tearing down a busy decoder is only
  safe with 0006, which stays the real fix; 0020 removes one more chance
  to hit it.
- **VDPAU.** The README now advises VA-API over VDPAU, which only the
  `mesa-25.2` series still has: through VDPAU, MPEG-2 hung the GPU of the
  GT 240M on the first frame.
- MrNoname3 tested the VP2 part of the series that replaces 0002 in Mesa's
  review on a GeForce 9800 GT: thanks!

## 1.9.0 - 2026-11-27

- **0015 now decodes interlaced VC-1 on the GPU.** NVIDIA's driver loads a
  different VP microcode for each picture type, as traces of it recorded
  by MrNoname3 showed, while nouveau always loaded the one for progressive
  pictures. 0015 now loads all three and picks one for each picture:
  FFmpeg's interlaced streams SA10143 and ilaced_twomv match software
  decoding on the GT 240M. MrNoname3 tested it on a GeForce 210 and on a
  Fermi GeForce GT 520M, with the same results: thanks! Interlaced
  pictures are still refused, and decoded on the CPU, where this is
  untested (VP3, and VP5: GF117, GF119 and Kepler), when
  `vuc-vc1-1` or `vuc-vc1-2` is missing, and through VDPAU in the
  `mesa-25.2` series.
- **0018, VC-1 with a height that is not a multiple of 16.** The decoder
  got the height rounded up to the next macroblock, so the bottom rows
  went wrong and the error spread upwards, in 1080-line videos too. 0018
  passes the picture height, as NVIDIA's driver does.
- **0017, H.264 High 10 on the CPU.** nouveau listed `VAProfileH264High10`
  although its decoders only handle 8-bit video, so FFmpeg sent 10-bit
  files to the GPU and every frame came out wrong. 0017 stops at High, and
  FFmpeg decodes those files in software.
- **0014 drops an assert** that made debug builds of Mesa abort on the
  first VC-1 Simple picture.
- **`patches/mesa-25.3`, for Fedora 43.** Fedora 43 ships Mesa 25.3, not
  26.0: `patches/mesa-26.0` used to apply to it, but the new 0015 and 0017
  change code that differs between the two. The new folder has the same
  patches, with 0015 and 0017 written for Mesa 25.3.
- **CONTRIBUTING.md** explains how to send fixes as pull requests, and a
  pull request template asks for what it needs.

## 1.8.0 - 2026-11-25

- **0016, exported buffers report their size.** nouveau gave every
  exported buffer a size of 0, so GStreamer's VA plugin warned about a
  driver bug for every plane of every frame, as reported in
  [issue #5](https://github.com/francesco-stimola/mesa-nouveau-fixes/issues/5).
  0016 reports the real size. It is in review in
  [!45340](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/45340).

## 1.7.0 - 2026-11-25

- **0014, VC-1 Simple and Main.** On VP3 to VP5 these pictures reach the
  decoder without the start code it expects, so they decode into garbage
  and can hang the video engine. 0014 adds it: on the GT 240M, FFmpeg's
  VC-1 Main conformance stream SMM0015 now matches software decoding
  frame for frame. It is in review in
  [!45340](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/45340).
- **0015, interlaced VC-1 on the CPU: a workaround, not a fix.** nouveau
  has no known way to tell VP3 to VP5 that a VC-1 picture is a field, so
  field-interlaced streams decode wrong from the second field on, and one
  interlaced stream hung the video engine. 0015 refuses interlaced VC-1
  pictures, so players decode them on the CPU instead: mpv falls back
  after three failed frames. Decoding them in hardware needs a field
  parameter that NVIDIA does not document and that we could not find by
  testing. Also in review in !45340.
- **0003 and 0004 merged in Mesa.** Dave Airlie merged
  [!46224](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/46224)
  on 13 November, so `patches/mesa-main` leaves them out too.
- **0009 and 0010 merged in Mesa.** Dave Airlie asked for them in a merge
  request of their own,
  [!46327](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/46327),
  and merged it on 16 November, so `patches/mesa-main` leaves them out
  too.
- **0007 merged in Mesa.** At Dave Airlie's request it went into a merge
  request of its own,
  [!46487](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/46487),
  for the reviewers of Mesa's common video code, merged on 23 November, so
  `patches/mesa-main` leaves it out too; the other four still apply to
  Mesa main. As asked in the review, its message now names 0f533b387ca,
  the commit that gave the compute path its separate U and V shaders.
- **0002 in its own merge request.** Also at Dave's request, it is now in
  [!46660](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/46660),
  so [!45340](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/45340)
  keeps the nouveau fixes, 0005, 0006 and 0011.
- **0002 replaced in Mesa's review.** In !46660 the VA frontend should no
  longer handle interlaced surfaces, so the merge request now has a series
  that gives nouveau's VP2 to VP5 decoders progressive buffers and drops
  interlaced surfaces from the frontend. On the GT 240M it gives the same
  frames and the same Firefox CPU use as 0002, and makes
  `deinterlace_vaapi` work, which on Mesa main gives garbled frames on
  nouveau. VP2 is untested there. The patches here keep 0002 until the
  series is merged.
- **PPP's frame mode.** On VP3 to VP5 the series no longer weaves fields:
  the video post-processor writes progressive buffers directly once bit 4
  of its method 0x700, which selects field output, is cleared. Only VP2
  still weaves, now with a NIR shader in nv50's 3D blitter, as asked in
  the review.
- **Docs.** The examples in SETUP.md and TESTING.md use Ubuntu's current
  Mesa, 25.2.8-0ubuntu0.24.04.5, which the PPA rebuilt with the patches on
  18 November.
- **README.** 0012 sits under 0001 and 0013 as their nv30 counterpart, and
  the patch table shows merged patches in bold.

## 1.6.0 - 2026-11-13

- **Releases first.** SETUP.md now checks out the latest release after
  cloning, and the PPA takes its patches from the latest release tag
  instead of `main`, which may hold patches still in review in Mesa. The
  PPA workflow also stops when Launchpad does not answer, instead of
  building a `+nvfix1`, and times out stalled uploads.
- **0001, 0012 and 0013, as merged in Mesa.** Dave Airlie asked for 0008
  and 0001 in a merge request of their own,
  [!46135](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/46135),
  approved it on 11 November and merged it on 12 November. The patches here
  now match it: 0001 has the reviewed code and message, and **0013**
  (nv50,nvc0: clear through a driver surface on the stack) goes with it, a
  cleanup Dave suggested that fills the driver surface on the stack
  instead of allocating one at every clear; **0012** (nv30: don't read
  pipe_surface templates as nv30_surface in clears) fixes the same texture
  clears for GeForce FX, 6 and 7, and was only built. On the GT 240M with
  Mesa 25.2.8, checks 2, 11 and 15 gave the same results as before.
- **0003 and 0004 in their own merge request.** They are in
  [!46224](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/46224),
  also at Dave's request, and their messages follow the review: 0003 is now
  "nouveau/winsys: pass the drm fd when deleting subchannel objects", and
  0004 has a Fixes tag. The code is the same.
- **Mesa main.** `patches/mesa-main` leaves out 0001, 0008, 0012 and 0013,
  which are in Mesa main now; the other nine still apply to it. CI applies
  them one at a time, since `git apply` does not chain patches that change
  the same lines.
- **GPUs.** The texture clear fixes reach every GPU nouveau runs OpenGL on,
  not only those it decodes video on: 0012 the NV30 and NV40 families
  (GeForce FX to 7), 0001 and 0013 everything from G80 on, Maxwell and
  later included. The README's GPU tables, its introduction, SETUP.md and
  TESTING.md now say so; such GPUs only need the patched Mesa, not the VA
  driver.
- **Kepler kernel fixes.** The README no longer says whether Risto
  Pajula's kernel fixes are merged: it points to the nouveau list, where
  that can be followed, and to the separate commit that fixes the first
  one in Linux 7.4-rc2.
- **Issues.** Problem reports use a form that asks for the GPU, kernel,
  Mesa and kernel log; questions can still go in a blank issue. The README
  lists what to check before opening one, and where problems outside these
  patches go: the nouveau kernel driver and Mesa have their own trackers.
- **Tests.** [`tests/cleartex.c`](https://github.com/francesco-stimola/mesa-nouveau-fixes/blob/main/tests/cleartex.c)
  and [`tests/clear-test.html`](https://github.com/francesco-stimola/mesa-nouveau-fixes/blob/main/tests/clear-test.html),
  Kush Chandak's reproducers for the `glClearTexImage` bug that 0001 fixes,
  in OpenGL and in WebGL;
  [check 15](https://github.com/francesco-stimola/mesa-nouveau-fixes/blob/main/docs/TESTING.md#15-glclearteximage-clears-textures-0001)
  says how to run them, also on Ubuntu's own Mesa with the PPA installed,
  and what they gave on a GT 710 and on the GT 240M. On the GT 240M, stock
  Mesa 25.2.8 leaves nearly every texel uncleared and the kernel logs
  `DATA_ERROR`; with the patches every texel is right and all 1980 WebGL
  checks pass. The README's results have a row for it.
- **Brave without options.** Brave 1.98 decodes in hardware with nouveau on
  its own: on the GT 240M it picked `VaapiVideoDecoder` and Wayland with no
  options, with the same CPU use as with them. SETUP.md now says how to
  check, and keeps the options for browsers that still need them.
- **0011 on a GT 710.** Kush Chandak confirmed 0011 on a GT 710 (GK208B),
  where Brave's import failed in `eglCreateImage` and the picture was
  garbled; the README and check 14 say so.
- **KDE Plasma.** SETUP.md explains why Chromium-based browsers stop after
  three frames under KDE Plasma on nouveau, a Chromium bug with explicit
  sync, and links Kush Chandak's workaround and the
  [Chromium report](https://issues.chromium.org/issues/582204270).

## 1.5.0 - 2026-11-02

- **Debian and Fedora.** Two new folders of patches:
  [`patches/mesa-26.1`](https://github.com/francesco-stimola/mesa-nouveau-fixes/tree/main/patches/mesa-26.1)
  for Debian 13 with backports and Debian testing, and
  [`patches/mesa-26.2`](https://github.com/francesco-stimola/mesa-nouveau-fixes/tree/main/patches/mesa-26.2)
  for Debian unstable and Fedora 44 and 45; `patches/mesa-26.0` also fits
  Fedora 43. They make the same changes as the other folders; in 26.2, 0002
  refreshes the exported copy after `vaPutImage` once video processing has
  finished, as 26.2 waits for it there. On the GT 240M, the VA drivers built
  from both folders decode, convert, upload and export frames exactly as the
  25.2 one does, with no kernel errors.
  [`scripts/build-debian-package.sh`](https://github.com/francesco-stimola/mesa-nouveau-fixes/blob/main/scripts/build-debian-package.sh)
  and [`scripts/build-fedora-package.sh`](https://github.com/francesco-stimola/mesa-nouveau-fixes/blob/main/scripts/build-fedora-package.sh)
  rebuild the distribution's own Mesa packages with the patches, on Fedora
  with the H.264 decoder that Fedora leaves out.
  [`docs/SETUP.md`](https://github.com/francesco-stimola/mesa-nouveau-fixes/blob/main/docs/SETUP.md#1-mesa-with-the-patches)
  says which folder fits which distribution and how to build; the README's
  Install section lists the ways in short.
- **CI.** Every folder is checked against the Mesa source of the
  distributions it is for, their own patches included: the patches must
  apply without fuzz, as `dpkg-source` and `rpmbuild` require, and the VA
  driver must build. A Packages workflow, run by hand, follows the Debian
  and Fedora steps to the end and installs the packages.
- **Upstream.** 0011 joined the other patches in Mesa
  [!45340](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/45340),
  with Youssef Mahmoud's Tested-by: all eleven are in review.

## 1.4.0 - 2026-11-02

- **0011** nvc0: accept tiled modifiers for planar YUV formats. On GF100
  and later GPUs, Brave and other Chromium-based browsers, and Electron apps
  such as Discord, decode in hardware: before, their GPU process could not
  import the decoded frames (`gbm_bo_import` failed), kept restarting, and
  playback fell back to software decoding. Youssef Mahmoud reported it and
  tested the fix on a GK104
  ([check 14](https://github.com/francesco-stimola/mesa-nouveau-fixes/blob/main/docs/TESTING.md#14-brave-imports-decoded-frames-0011));
  the README shows it before and after with Brave's logs from that GPU.
- **README.** Each fix now has one place: a short description with its
  before/after GIF, grouped by what users see. The results are one table,
  the patch table shows which ones are in review upstream, and the GPU
  table has a row per patch, so new patches add rows instead of columns.
  Two badges show the versions the PPA has now for Ubuntu 24.04 and 26.04;
  they refresh at most once an hour, so a slow answer from Launchpad no
  longer turns them into a grey error badge as often.
- **0001 and WebGL.** Since Mesa 25.2, `glClearTexImage` reaches the clear
  hooks that 0001 fixes with a template on the stack, so 0001 also fixes
  OpenGL texture clears: on Kepler, WebGL in Chromium-based browsers crashed
  the GPU process. Kush Chandak found this and tested it on a GeForce GT
  710, where Kush also confirmed hardware decoding with all ten patches. The
  message of 0001 now says so, with `Fixes: 718e277ab56e`; the README marks
  0001 for G80 too and notes the two kernel fixes Kepler needs, with the
  kernel versions that need them (6.2 and 6.6). SETUP.md says which desktop
  the Brave options were tested on: Brave showed no frames under KDE Plasma
  on Kepler. On a GK104, Youssef Mahmoud also decodes H.264 in hardware with
  the patches and the kernel fixes, in Firefox and mpv, and with 0011 in
  Brave and Discord too.
- **Upstream.** 0007, 0009 and 0010 joined the other patches in Mesa
  [!45340](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/45340):
  all ten are in review. The series builds on Mesa main without warnings.
- **Brave.** [`docs/SETUP.md`](https://github.com/francesco-stimola/mesa-nouveau-fixes/blob/main/docs/SETUP.md#brave-and-other-chromium-browsers)
  shows the options that make Brave decode in hardware, tested with Brave
  1.97, and how to keep them in its launchers. Other Chromium-based browsers
  take the same options.
- **H.264 conformance.** The last stream that differed from software
  decoding, `slice2_field_aurora4`, was a bug of FFmpeg before 8.0, which
  decodes it wrongly ([ticket 11360](https://trac.ffmpeg.org/ticket/11360)).
  The GPU's frames match FFmpeg's reference checksums, with and without the
  patches. With all the patches no conformance stream differs now; stock
  Mesa gets 48 of them wrong. The known issue in the README is gone, and
  [check 8](https://github.com/francesco-stimola/mesa-nouveau-fixes/blob/main/docs/TESTING.md#8-h264-frames-match-software-decoding-0005-0027)
  shows how to compare that stream with the reference.
- **PPA.** [ppa:francesco-stimola/mesa-nouveau-fixes](https://launchpad.net/~francesco-stimola/+archive/ubuntu/mesa-nouveau-fixes)
  has all eleven patches for Ubuntu 24.04 and 26.04: `sudo apt upgrade`
  installs them.

## 1.3.0 - 2026-10-18

- **0007** vl/compositor: render the V plane with its own gfx shaders. VA
  video processing to I420 or YV12 no longer turns pictures green and
  magenta on drivers that use Mesa's shader path for it, nouveau included:
  the V plane got U. Converted frames now match software decoding on every
  plane ([check 10](https://github.com/francesco-stimola/mesa-nouveau-fixes/blob/main/docs/TESTING.md#10-conversion-to-three-plane-formats-keeps-the-colours-0007)).
  The known issue in the README is gone.
- **0008** nv50: size surface views by blocks when the block size differs.
  Since 0001, clears of YUYV and UYVY surfaces covered twice the buffer's
  width and wrote past its end: `RT_FAULT` traps in the kernel log whenever
  a program created such surfaces, 6 lines each time mpv started with
  `--hwdec=vaapi`. Stock Mesa does not show them, because its clears never
  reach these surfaces. Now there are none.
- **0009** nouveau: pass chroma_format_idc to the vp3 H.264 decoder.
  Monochrome H.264 decodes on VP3 to VP5; before, none of its frames came
  out.
- **0010** nouveau: tell the vp3 H.264 decoder whether a picture is MBAFF.
  Interlaced H.264 that mixes field pictures with MBAFF frames, as TV
  broadcasts do, no longer decodes into blocks and garbage on VP3 to VP5.
- **H.264 conformance.** With all the patches, 1 of the 163 streams VP4
  decodes still differs from software decoding, by 50 frames, against 49
  streams and 2834 frames with stock Mesa; the README explains the one
  left. [`tests/h264-conformance.sh`](https://github.com/francesco-stimola/mesa-nouveau-fixes/blob/main/tests/h264-conformance.sh)
  now compares whole coded pictures (`-apply_cropping 0`): ffmpeg cannot
  crop the top or left of frames it downloads from the GPU, so
  `CVFC1_Sony_C`, which crops, counted as wrong for every driver.
- **Before and after.** The README shows every fix in a GIF, with a driver
  that has all the patches but that one and with one that has all of them
  ([how they are made](https://github.com/francesco-stimola/mesa-nouveau-fixes/tree/main/assets/src/before-after)).
- **PPA.** [ppa:francesco-stimola/mesa-nouveau-fixes](https://launchpad.net/~francesco-stimola/+archive/ubuntu/mesa-nouveau-fixes)
  has all ten patches for Ubuntu 24.04 and 26.04: `sudo apt upgrade`
  installs them.

## 1.2.0 - 2026-10-18

- **0005** nouveau: keep H.264 references in the same VP slot. Moving
  areas of H.264 videos no longer break into blocks on GPUs with VP3 to VP5
  decoders: B frames with temporal direct prediction now match software
  decoding frame for frame.
- **Which GPUs need which patches.** A table in the README maps GPU
  families and models to their video engine and to the patches that apply.
  [`tests/h264-conformance.sh`](https://github.com/francesco-stimola/mesa-nouveau-fixes/blob/main/tests/h264-conformance.sh)
  compares every frame of FFmpeg's H.264 conformance streams with software
  decoding.
- **0006** nouveau: wait for the video engines before destroying a vp3
  decoder. Stopping a video while the GPU still decodes it no longer leaves
  the decoder hung for the next one. This was also behind the GPU freezes
  the README listed as "two programs decoding at once": with 0006, two
  programs decode at the same time without problems, and that known issue
  is gone.
- **PPA.** [ppa:francesco-stimola/mesa-nouveau-fixes](https://launchpad.net/~francesco-stimola/+archive/ubuntu/mesa-nouveau-fixes)
  has the Mesa of Ubuntu 24.04 and 26.04 with the patches, for amd64 and
  i386. A daily workflow rebuilds it when Ubuntu updates Mesa
  ([`ppa/series`](https://github.com/francesco-stimola/mesa-nouveau-fixes/blob/main/ppa/series),
  [`scripts/ppa-upload.sh`](https://github.com/francesco-stimola/mesa-nouveau-fixes/blob/main/scripts/ppa-upload.sh)).
- **Mesa 26.0.** [`patches/mesa-26.0`](https://github.com/francesco-stimola/mesa-nouveau-fixes/tree/main/patches/mesa-26.0)
  has the patches for Mesa 26.0, as shipped by Ubuntu 26.04. 0002 calls
  26.0's video processing interface; the others are unchanged. They
  are build-tested only: the results in the README were measured with Mesa
  25.2. The checks now build the VA driver from each PPA series' Mesa.
- **Setup guide.** [`docs/SETUP.md`](https://github.com/francesco-stimola/mesa-nouveau-fixes/blob/main/docs/SETUP.md)
  covers everything besides Mesa: `scripts/install-firmware.sh` extracts the
  video firmware from NVIDIA's driver, `scripts/setup-firefox.sh` enables
  hardware decoding in Firefox for every profile, and the GPU clocks are set
  at boot.
- **GPU clocks.** Changing the performance level while the desktop runs hung
  or broke a GeForce GT 240M in tests: the README now says to set it at boot
  only.

## 1.1.0 - 2026-10-17

- **0004** nv50: only push constant buffer updates through a current binding.
  GTK 4 menus and popovers draw correctly with the default ngl renderer on
  GeForce 8 to 300 GPUs, without `GSK_RENDERER=gl`.
- [`tests/ubo-two-contexts.c`](tests/ubo-two-contexts.c) reproduces the bug
  0004 fixes without GTK.
- The README shows the GTK fix in a before/after GIF.

The attached VA driver includes 0004, but its effect is in the OpenGL driver,
which needs a full Mesa build.

## 1.0.0 - 2026-10-17

First release. The patches exist for Mesa 25.2, as shipped by Ubuntu 24.04,
and for Mesa main.

- **0001** nv50,nvc0: don't read pipe_surface templates as nv50_surface in
  clears. Video players no longer raise `SURF_HEIGHT_OVERRUN` traps when they
  allocate their surfaces.
- **0002** frontends/va: export interlaced surfaces through a progressive copy.
  `vaExportSurfaceHandle` works on nouveau, so Firefox decodes in hardware and
  `mpv --hwdec=vaapi` no longer needs a conversion.
- **0003** winsys/nouveau: pass the DRM fd when deleting subchannel objects.
  A process can destroy a video decoder and create a new one, so Firefox keeps
  hardware decoding when a clip loops.

Attached files:

- the nouveau VA driver, built from Ubuntu 24.04's Mesa 25.2 with the patches,
  to test with `LIBVA_DRIVERS_PATH` (Wayland and DRM displays only);
- the patches.
