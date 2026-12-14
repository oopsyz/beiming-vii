# Bei Ming VII / The Northern Deep

[中文说明](README.zh-CN.md)

An original 60-second adaptation of the opening of Zhuangzi's *Free and Easy Wandering*. The side-to-front reveal and overhead pass share a 24 fps scene clock. A whale, Kun and Peng are articulated 3D meshes. All motion, lighting, surface intersections and camera projections are computed at render time.

This project responds to questions about how GPT-6.3 Astra can help create a film. It demonstrates a code-driven production workflow in which an AI collaborator develops the scene, animation, rendering and sound as reproducible source code. ImageGen contributed design and texture material, while C++, CUDA and NVIDIA OptiX render the moving three-dimensional scene. The included Python code synthesizes the soundtrack, and FFmpeg encodes the film. The result illustrates one way to make a video with an AI collaborator and a programmable renderer. It does not establish how GPT-6.3 Astra generates video internally.

## Run from a clean extraction on Windows

Keep the source and boards folders beside each other. Start PowerShell in their parent folder. Choose a working directory with space for the film, intermediates and dependencies. About 5 GB free is convenient.

The production system used Windows x64, GeForce RTX 4060 8 GB, NVIDIA driver 610.88, Visual Studio 2019 Build Tools 16.11 with x64 C++ tools, CUDA Toolkit 11.8.89, OptiX 8.1.0 headers, Python 3.13.4, NumPy 2.2.6, SciPy 1.15.3, Git and FFmpeg 8.0.1 with FFprobe, h264_nvenc, AAC and FLAC. Set CUDA_PATH and put nvcc, git, python, ffmpeg and ffprobe on PATH. Install the CUDA toolkit from https://developer.nvidia.com/cuda-11-8-0-download-archive and the NVIDIA graphics driver separately. The build calls vcvars64.bat at the default Build Tools path. Edit that path for another supported MSVC installation.

On the first build, build.cmd retrieves https://github.com/NVIDIA/optix-dev.git at tag v8.1.0. To build offline, place the headers from that tag under work/optix/include with optix.h directly inside include. The driver supplies the OptiX runtime. No API keys, earlier movies or image generation calls are needed.

    python -m pip install -r source/requirements.txt
    .\source\build.cmd
    python -B source/score.py
    .\source\rig_check.cmd
    python -B source/verify.py
    python -B source/render.py test
    python -B source/render.py preview
    python -B source/render.py final
    python -B source/check_film.py Beiming-VII-4K.mp4
    python -B source/quality.py Beiming-VII-4K.mp4
    ffmpeg -v error -y -i work/mix.wav -c:a flac -sample_fmt s32 Beiming-VII-Soundtrack.flac

The test creates work/sample.mp4 with frames 876 through 947 and the matching three seconds of stereo audio. Preview creates work/reel.mp4 at 1152 by 648. Final creates Beiming-VII-4K.mp4 and Beiming-VII-HD.mp4 in the extraction directory. The join also writes Beiming-VII-Flight-4K.mp4 and Beiming-VII-Flight-HD.mp4 with the 12 s pass and Beiming-VII-Shadow-4K.mp4 with the last 7 s. For a fast look at just the revised action run python -B source/render.py pass after compiling and synthesizing sound. This writes work/pass.mp4. The FLAC is the full sound mix. Optional detail.cmd makes a seven-second native-pixel crop of the UHD film. FFmpeg writes fresh outputs at the given paths.

## Rebuilding a section

The final master uses five independently restartable ranges. Frame starts are inclusive and stops exclusive.

| Mode | Frames | Time in seconds |
| --- | --- | --- |
| part0 | 0 to 480 | 0 to 20 |
| part1 | 480 to 744 | 20 to 31 |
| part2 | 744 to 1032 | 31 to 43 |
| part3 | 1032 to 1272 | 43 to 53 |
| part4 | 1272 to 1440 | 53 to 60 |

For example, run the following after changing flight motion. Build without fast when changing a PNG. Rebuild every affected range before joining. The join needs all five complete part files and the stereo mix.

    .\source\build.cmd fast
    python -B source/render.py part2
    python -B source/render.py part3
    python -B source/render.py part4
    python -B source/render.py join

Each part starts from the fixed scene clock. The surface solver replays its 48 Hz history from its rest state. verify.py tests that an isolated restart near the waterline reproduces the same three RGBA frames as a longer run. It also checks every projected opening pose for the reveal, depth and lift order. quality.py checks all frame deltas at a reduced raster and compares both decoded sound channels to the mix in eleven time windows. check_film.py checks stream timing and decodes the entire file.

## Motion checks

rig_check.cmd builds a CPU test against the production headers. It follows each group of feather triangles over the 288 frames of the pass, checks that the outer vanes immerse and recover on both sides, and projects the whale into the final camera at five positions. Heights are relative to mean water, before individual wave crests. The test also projects the outermost vanes on the launch camera and reports the clearance under a fixed breast station at the moment of impact. Projected bounds include submerged geometry.

The original 26.6 m whale stays at the same scale for the last shot. The distance from camera to the swimming plane is 103 m. A glancing key, diffuse underwater return and occlusion at the fins reveal its volume. The moving silhouette beyond the surface is refracted through the wave field. The direct illumination on the animal is also tested against the passing wings.

## Production notes

* In camera.h and air.h, physical distances are in units of five metres. The opening whale is 26.6 m long. Its reference depth stays fixed. The reveal runs ahead of the first lift at 20.25 s. The camera follows the ascent through the surface, arcs around to the front, then holds close to the sea as the animal accelerates toward it. The camera pitches up through vertical without flipping the screen right vector. This iteration preserves the picture outside 31 to 41 s from VI. The approach and stereo mix were rendered anew. The full build regenerates all five sections from source. There are editorial cuts at 43 and 53 s. The time passed to the flight rig is presentation time minus seven seconds. The earlier mapping is defined by shotClock.
* animals.h extracts contours and builds both curved spines. blue.h animates the throat, paired flippers, eyelids and flukes. kun.h and wing.h move the skull, tail, articulated pectorals, primary and secondary feathers. Flight feathers use a local shaft and web chart alongside the underlying skin coordinates. The armature spreads the original membrane and fans out its trailing edge. Contour feathers use the evolving body sections as anchors. The twelve rectrices overlap in the center and carry two staggered rows of tail coverts. The change of anatomy is an artistic construction. There is no 2D frame warp or still-to-video input.
* The shot uses a moving reference frame. In launch.h, 83 stations on each wing sample the first wet point along the chord at 48 Hz. The advancing wet front excites a trough and ridge in wake.h. Detached drops inherit emission position and have drag and a finite lifetime. Short streaks released from earlier poses trail the feathers as they lift. The two wider turbulent plumes are timed volumes. These are approximations of spray and contact, not a full ocean fluid solver. Seeds for ejected droplets and drainage are 60811, 8294 and 7338.
* The iris uses interpolated facial coordinates, a rotating gaze and corneal reflection. A separate flex in the upper bill delays its hook. The front of the upper mandible tapers below the mouth. Its cross-section is independent of the notch at the end of the lower jaw. A slight turn as the neck extends carries the gaze past the camera. The lens opens as the second stroke loads. It holds both wrists and the sea in view and tilts up after the keel rises.
* tide.h times the rise, loaded hold and lift. mantle.h models separate tracts of throat, sternal and wing feathers. fall.h follows streaks shed from earlier wing positions. sea-air.cuh integrates their opacity and the rolling spray volume. The new seeds include 19470 for falls, 781 for throat plumage, 1392 and 2781 for coverts and 220 for near gulls.
* wake.h integrates a forced, damped height field on a 448 by 448 grid. The preparatory stroke displaces the surface under both wings around 35 s. The independently timed foam front uses the estimated contact span. spray.h and air.h generate ballistic spray and trailing streams. after.cuh traces the final view through the sea. The height field and volumetric spray approximate breaking water. They do not solve the full flow around a deforming animal. Water clarity and relative travel times are stylized for the scale of the story.
* film.cpp builds OptiX acceleration structures and streams RGBA to FFmpeg. karst.h constructs the stationary mountain corridor. CUDA in light.cu, skin.cuh and valley.cuh evaluates visibility, material shading, surface refraction and volumetric scatter. The fixed seeds include 310 for volume noise, 896 for the shoals, 5613 for spray, 478 for shedding, 773 for the flock and 82437 for the soundtrack.
* The master renders 3840 by 2160 with a 2.38 to 1 aperture inside the UHD raster. It integrates three time and subpixel samples over 44 percent of each frame in floating-point scene light. In the last two seconds of the overhead pass (frames 984 to 1031), render.py replaces the last closed GOP with 12 shutter samples per frame. The exposure interval eases down to 25.6 percent for the fast tail feathers. The approach mode requires the saved work/tips.mp4 from a previous full build, regenerates frames 744 to 983, and joins them to the saved 48 frames. The default final mode renders both halves. Linear RGB snapshots are written to work/linear-*.pfm at frames 228, 670, 867, 1139 and 1363. The output transform maps the accumulated light to 8-bit SDR BT.709, H.264 4:2:0 using NVENC p6 VBR CQ 14. HD is a Lanczos reduction of the master. Stereo is AAC 320 kb/s at 48 kHz. Encoder and floating-point differences across platforms may change file hashes.
* The native renderer takes width, start, stop, step, spatial count and time count in that order. For example, film.exe 1280 845 917 1 1 2 from work writes binary RGBA to standard output. Use the render.py wrapper for safe piping to FFmpeg on Windows. Setting BEIMING_STUDY to 1 selects a fixed untextured whale view in the opening. Setting it to 2 selects a fixed flight rig view during the flight. The normal encoding wrapper clears that variable.

## Visual material and sound

The eight included PNGs are ImageGen-derived visual material from this production. Green profiles supply contour and albedo data, the eyes use local maps and env.png supplies the distant sky and reflected mountains. Near terrain, moving bodies, ocean, airborne water and shadows are generated in the renderer.

The boards directory preserves the underwater concepts and their original prompts. In prompts.txt the original location of whale.png, eye.png and kun.png corresponds to the bundled source folder. 06-port.png is the approved camera reference. The references in 07-flight.txt are 06-port.png, ref-side.jpg and ref-peng.jpg in that order. 07-flight.png is a design board. None of the boards is read by the renderer.

score.py synthesizes the entire soundtrack at 48 kHz. Its deterministic random stream generates bowed partials, struck metal, low animal calls, filtered pressure noise, air, water transients and stereo room responses. Sound positions, filtering, early reflections and occlusion changes are authored to the camera timing. The soundtrack is a stereo composition with spatial cues. There are no required sample libraries. See CUES.md for time references.
