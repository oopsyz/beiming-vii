# 北冥 · 第七版

[English](README.md)

本片改编自《庄子·逍遥游》开篇，时长 60 秒。镜头从侧面转至正面，跟随鲲化为鹏，再看鹏掠过头顶。鲸、鲲与鹏均为可动的三维网格。运动、光照、表面交互和镜头投影均在渲染时计算。

这个项目回应了人们对于 GPT-6.3 Astra 如何参与视频创作的疑问，展示一种由代码驱动的电影制作流程。AI 协作者编写可复现的场景、动画、渲染和声音代码，ImageGen 提供角色设计与纹理素材，C++、CUDA 和 NVIDIA OptiX 渲染运动中的三维场景，Python 合成配乐，FFmpeg 编码成片。这个作品展示了 AI 协作者与可编程渲染器共同制作影片的一种方式，不能据此推断 GPT-6.3 Astra 内部的视频生成机制。

## 在 Windows 上构建

将 `source` 和 `boards` 文件夹并列放置，在其父目录启动 PowerShell。建议预留约 5 GB 空间，用于影片、中间文件和依赖。

制作环境使用 Windows x64、GeForce RTX 4060 8 GB、NVIDIA 驱动 610.88、Visual Studio 2019 Build Tools 16.11（含 x64 C++ 工具）、CUDA Toolkit 11.8.89、OptiX 8.1.0 头文件、Python 3.13.4、NumPy 2.2.6、SciPy 1.15.3、Git 以及 FFmpeg 8.0.1。FFmpeg 需要包含 FFprobe、h264_nvenc、AAC 和 FLAC。

设置 `CUDA_PATH`，并将 `nvcc`、`git`、`python`、`ffmpeg` 和 `ffprobe` 加入 PATH。请单独安装 [CUDA Toolkit 11.8](https://developer.nvidia.com/cuda-11-8-0-download-archive) 和 NVIDIA 显卡驱动。构建脚本使用 Build Tools 默认路径下的 `vcvars64.bat`。如果 MSVC 安装在其他位置，请修改脚本中的路径。

首次构建时，`build.cmd` 从 [NVIDIA optix-dev](https://github.com/NVIDIA/optix-dev) 获取 `v8.1.0` 标签的头文件。离线构建时，可将该版本头文件放入 `work/optix/include`，确保 `optix.h` 直接位于该目录下。OptiX 运行时由显卡驱动提供。构建无需 API 密钥、先前版本影片或图像生成调用。

```powershell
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
```

`test` 生成 `work/sample.mp4`，包含第 876 至 947 帧和对应的三秒立体声音轨。`preview` 生成 1152 × 648 的 `work/reel.mp4`。`final` 在项目根目录生成 4K 和 HD 完整影片，同时生成 12 秒的化鹏片段与最后 7 秒的鲸影片段。编译并合成声音后，也可运行 `python -B source/render.py pass`，快速生成 `work/pass.mp4`。FLAC 文件包含完整混音。可选的 `detail.cmd` 会从 UHD 影片中裁出七秒原始像素画面。

## 重建片段

最终母版分为五段，可以独立重新渲染。起始帧包含在内，结束帧不包含在内。

| 模式 | 帧范围 | 时间 |
| --- | --- | --- |
| part0 | 0–479 | 0–20 秒 |
| part1 | 480–743 | 20–31 秒 |
| part2 | 744–1031 | 31–43 秒 |
| part3 | 1032–1271 | 43–53 秒 |
| part4 | 1272–1439 | 53–60 秒 |

例如，修改飞行动作后可以运行以下命令。修改 PNG 后，构建时不要使用 `fast`。合成前需要重新渲染所有受影响的片段，并准备好五段完整视频和立体声混音。

```powershell
.\source\build.cmd fast
python -B source/render.py part2
python -B source/render.py part3
python -B source/render.py part4
python -B source/render.py join
```

每段都使用固定的场景时钟。水面求解器以 48 Hz 从静止状态重放历史。`verify.py` 检查水线附近独立重启的三帧 RGBA 画面是否与连续渲染一致，并检查开场中形体显现、深度和上升顺序。`quality.py` 以缩小画面检查逐帧变化，并在十一个时间窗口将解码后的左右声道与混音比较。`check_film.py` 检查流的时间信息并解码完整文件。

## 动作检查

`rig_check.cmd` 使用制作代码中的头文件构建 CPU 测试。它跟踪化鹏镜头 288 帧内各组羽毛三角面，检查两侧外缘羽片是否入水并重新离水，还在五个位置检查结尾鲸鱼在镜头中的投影。高度以平均海平面为基准，未计入单个浪峰。测试也会检查起飞镜头中最外侧羽片的投影，以及拍水时胸部固定位置距水面的高度。投影范围包含水下几何体。

结尾镜头中的鲸仍保持 26.6 米的原有尺度，镜头到其游动平面的距离为 103 米。侧向主光、水下漫反射和鳍部遮挡共同表现体积。水面上方移动的轮廓经波面折射，掠过的双翼也会影响动物接收的直接光照。

## 制作说明

- `camera.h` 和 `air.h` 以五米为一个物理距离单位。开场鲸长 26.6 米，基准深度保持不变。完整形体在 20.25 秒首次上升之前显现。镜头跟随上升穿过水面，绕至正面，在鹏迎面加速时贴近海面。镜头仰拍越过垂直方向时保持画面右向稳定。第七版保留第六版 31–41 秒以外的画面，重新渲染迎面段并重新混音。完整构建会从源码重建五段影片。43 秒和 53 秒处有剪辑切点。飞行动作使用的时间比影片时间晚七秒，较早阶段的映射由 `shotClock` 定义。
- `animals.h` 提取轮廓并构建两条弯曲脊柱。`blue.h` 驱动喉部、双鳍、眼睑和尾鳍。`kun.h` 与 `wing.h` 驱动头骨、尾部、胸鳍及初级和次级飞羽。飞羽使用各自的羽轴和羽片坐标，轮廓羽毛锚定在不断变化的身体截面上。十二根尾羽在中央重叠，并配有两排交错的尾部覆羽。化形是艺术化构造，运动由三维场景生成。
- 镜头采用移动参考系。`launch.h` 以 48 Hz 对每侧翅膀的 83 个位置采样，寻找翼弦上首先接触水面的位置。接触前沿在 `wake.h` 中激发波谷与波峰。脱离的水滴保留释放位置，并具有阻力和有限寿命。羽毛抬起时，短水痕从先前姿态的位置拖曳而下。两处较宽的湍流水雾使用按时间控制的体积效果。水花与接触采用近似计算，随机种子为 60811、8294 和 7338，并非完整海洋流体求解。
- 虹膜使用插值后的面部坐标、转动的视线和角膜反射。上喙单独弯曲，使钩形稍后形成。上颌前端向下收尖，其截面独立于下颌末端的缺口。颈部伸展时头部略微转动，视线越过镜头。第二次拍水蓄力时镜头拉宽，在胸部抬升后仰拍。
- `tide.h` 控制上升、蓄力停顿和离水的时间。`mantle.h` 分别构建喉部、胸骨和翅膀羽毛。`fall.h` 跟踪从先前翅膀位置脱落的水痕。`sea-air.cuh` 处理水痕的不透明度和翻滚水雾。新增随机种子包括水痕 19470、喉羽 781、覆羽 1392 和 2781、近处海鸥 220。
- `wake.h` 在 448 × 448 网格上积分受力、阻尼高度场。约 35 秒时，预备拍击推动双翼下方的水面。独立计时的泡沫前沿使用估算的接触范围。`spray.h` 与 `air.h` 生成抛射水花和拖曳水流，`after.cuh` 计算最后的水下视角。高度场与体积水雾是破浪的近似表现，水体清澈度和相对移动时间也经过风格化处理。
- `film.cpp` 构建 OptiX 加速结构，并将 RGBA 数据流交给 FFmpeg。`karst.h` 构建静态山谷。`light.cu`、`skin.cuh` 和 `valley.cuh` 中的 CUDA 代码计算可见性、材质、表面折射和体积散射。固定随机种子包括体积噪声 310、鱼群 896、水花 5613、脱落水滴 478、鸟群 773、配乐 82437。
- 母版为 3840 × 2160，UHD 画幅内的电影画面宽高比为 2.38∶1。浮点场景光照在每帧 44% 的曝光区间内积累三个时间和子像素样本。掠顶镜头最后两秒（第 984–1031 帧）每帧使用 12 个快门样本，曝光区间逐渐缩至 25.6%，以处理快速运动的尾羽。`approach` 模式需要先前完整构建保存的 `work/tips.mp4`，重建第 744–983 帧后与其合并。默认 `final` 模式会重建两部分。第 228、670、867、1139、1363 帧的线性 RGB 快照写入 `work/linear-*.pfm`。输出为 8 位 SDR BT.709、H.264 4:2:0，使用 NVENC p6 VBR CQ 14。HD 由母版经 Lanczos 缩放得到，立体声为 48 kHz、320 kb/s AAC。不同平台的编码器和浮点计算可能导致文件哈希不同。
- 原生渲染器依次接收宽度、起始帧、结束帧、步长、空间采样数和时间采样数。例如，在 `work` 中运行 `film.exe 1280 845 917 1 1 2` 会向标准输出写入二进制 RGBA。在 Windows 上建议使用 `render.py` 安全地将数据传给 FFmpeg。环境变量 `BEIMING_STUDY=1` 选择开场固定无纹理鲸鱼视图，`BEIMING_STUDY=2` 选择固定飞行动作视图。正常编码时脚本会清除该变量。

## 视觉素材与声音

源码中包含的八张 PNG 是本片制作过程中基于 ImageGen 生成的视觉素材。绿色背景的侧面图提供轮廓和反照率数据，眼睛使用局部贴图，`env.png` 提供远处天空和山体倒影。近景地形、运动物体、海面、空中水体和阴影由渲染器生成。

`boards` 目录保存水下概念图及其原始提示词。`prompts.txt` 中 `whale.png`、`eye.png` 和 `kun.png` 的原始位置对应本项目的 `source` 文件夹。`06-port.png` 是已采用的镜头参考。`07-flight.txt` 中的参考图依次为 `06-port.png`、`ref-side.jpg` 和 `ref-peng.jpg`。`07-flight.png` 是设计稿。渲染器不会读取 `boards` 中的图片。

`score.py` 以 48 kHz 合成完整配乐。固定随机序列生成弓弦泛音、金属敲击、低沉的动物鸣声、滤波压力噪声、空气、水声瞬态以及立体声空间响应。声音位置、滤波、早期反射和遮挡变化均按镜头时间设计。配乐为具有空间线索的立体声作品，无需外部采样库。时间参考见 [CUES.md](source/CUES.md)。
