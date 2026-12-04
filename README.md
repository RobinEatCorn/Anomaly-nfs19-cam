<div align="center">

# NFS 2015 Chase Cam

**用 NFS 2015 的 Action Camera 替换 NTE 的驾驶追车视角**

![platform](https://img.shields.io/badge/platform-Windows%20x64-0078D6) ![language](https://img.shields.io/badge/language-C%2B%2B-20-00599C) ![abi](https://img.shields.io/badge/Anomaly%20ABI-v1-2bb5a0) ![license](https://img.shields.io/badge/license-AGPL--3.0--only-blue)

</div>

独立的第三方 Anomaly 插件：用 NFS 2015 Action Camera 的弹簧、pivot 与漂移参数替换游戏驾驶追车视角，
并在漂移时提供 NFS 2015 风格的前轮视觉反打。本仓库既是源码仓库，也是 Anomaly 的第三方插件源
（根目录的 `pluginmaster.json`）。

2.1.0 起相机在**游戏线程的场景视图相位**推进：读取渲染器即将绘制的车辆
`ComponentToWorld`，只写 `FMinimalViewInfo` 和 `FSceneViewInitOptions::bInCameraCut`。
插件不再写渲染线程视图，也不再写 `CameraCache`；钩子或偏移不可用时回游戏原相机。

## 烧胎特写

烧胎特写默认关闭，把设置面板的 **烧胎特写** 组切到 **开启**（或 **自定义**）后可用。启用后，车辆静止、拉手刹并踩油门
（默认 **Shift + W**）时，相机从 chase 视角绕到后轮外侧，进入 NFS 2015 风格的后轮
close-up；松开按键或车辆开始移动后平滑回到 chase。
特写使用独立的水平 FOV、震动和侧别（自动/左后/右后/居中），进入/退出/起步回正时间可在设置里调整。
`BurnoutShot` 与当前场景相位发布的 pose 使用同一个混合视图。

## 停车环绕

停车环绕是设置面板新增的第 8 个组，内置默认是 **开启**：**默认** 模式就用下面这些内置数值
运行，**自定义** 用你自己的数值运行，只有 **关闭** 会停用它。车辆停稳、松开油门/刹车/转向/手刹约 **8 秒**后，相机用 **2 秒**从当前
追车视角进入环绕，以 **5.05 m** 半径、**1.0 m** 相机高度、**0.75 m** 注视点高度绕车
（两者之差 0.25 m，约 **2.8°** 仰角），垂直 FOV **28°**；默认 **60 秒/圈**。这套数字是从
NFS 2015 的停车环绕资产和运行时几何里读出来的（见 [REPORT-orbit-nfs2015-alignment.md](REPORT-orbit-nfs2015-alignment.md)），
不是照着这台车调出来的。任一驾驶输入或车辆重新移动会在 **1 秒**内平滑退出；重新激活
视角、离开载具或车辆消失会直接重置。

环绕在追车之后、烧胎特写之前应用。烧胎特写仍然是最外层镜头，触发时可以完全接管环绕。

三态语义与“坡度跟随”一致：**默认** = 开启，使用内置数值；**自定义** = 开启，使用自己的
数值并展开下面这些滑杆；**关闭** = 停用，不进入环绕：

| 滑杆 | 键 | 默认 | 范围 | 含义 |
|---|---|---:|---:|---|
| 进入延迟 | `orbitEntryDelay` | `8.0` | 0–60s | 停稳后进入环绕的等待时间 |
| 环绕周期 | `orbitPeriod` | `60.0` | 10–600s | 环绕一圈的时间 |
| 环绕半径 | `orbitRadius` | `5.05` | 2–12m | 环绕半径；到注视点的 3D 距离 |
| 相机高度 | `orbitHeight` | `1.0` | 0.3–3.0m | 相机相对车原点的高度（沿车身 up 轴） |
| 注视点高度 | `orbitLookAtHeight` | `0.75` | 0.3–3.0m | 相机看向的点相对车原点的高度 |
| 机位横向摆动 | `orbitWeave` | `1.0` | 0–3m | 机位沿环绕切向的摆动幅度 |
| 注视点低频摆动 | `orbitTargetSway` | `1.0` | 0–2 | 注视点沿 60 秒轨道的缓慢偏移；0 关闭 |
| 视野 | `orbitFov` | `28.0` | 20–70° | 垂直 FOV；16:9 下约 48° 水平 |
| 手持抖动/横滚强度 | `orbitShakeStrength` | `1.0` | 0–2 | 注视点抖动和地平线横滚的强度；0 关闭 |
| 手持抖动频率 | `orbitShakeFrequency` | `2.0` | 2–8 Hz | 两层噪声的频率 |
| 隐藏游戏 UI | `orbitHideUi` | 开 | 开/关 | 环绕进入/保持时隐藏游戏 HUD |

**相机高度和注视点高度是两个独立旋钮**，都沿车身 up 轴、从车原点算起：前者决定机位多高，
后者决定看向哪。两者之差就是俯仰角（默认 1.0 − 0.75 = 0.25 m，在 5.05 m 半径上约
2.8°）；无论怎么调，相机到注视点的 **3D 斜距始终保持 `orbitRadius`**，所以升高相机只会
缩短水平半径。两个高度差超过半径时，水平半径会被夹到 0（机位正上/正下方），属于边缘组合，
正常用法碰不到。

旧版默认的 4.0 m / 0.724 m / 0.671 m / 45° / 5 Hz 仍然可用：把这一组切到 **自定义**，按旧值填进去
即可回到原来的构图。2.0.6 写出的配置里，这几项如果还是当时的出厂值（没动过滑杆），加载时
会自动换成现在的默认值；你改过的数值、以及带 `orbitTargetSway` 的新文档不会被改写。

环绕模型本身全程使用绝对米，不读 `cameraDistanceM` / `cameraHeightM`，也不读旧的
`cameraScale`。但“机位几何”的两个滑杆是在**最终位姿**上做按轴缩放，所以把它们调离默认值时，
环绕的半径/高度会按同一比例一起缩放；这与旧版 `cameraScale` 的作用方式相同，默认值下
两项因子恰为 1.0，不影响环绕。

环绕的“不完美”由三层叠出来，各自独立可调：

1. **机位横向摆动**（`orbitWeave`）：相机沿环绕切线方向左右平移，60 秒轨道，15 秒和 45 秒
   到 ±1 m 峰值。它只动相机位置，机位到注视点的距离始终是 `orbitRadius`。
2. **注视点低频摆动**（`orbitTargetSway`）：只动注视点，不动相机。0 秒和 30 秒把注视点压低
   0.3 m，22.5 秒和 37.5 秒左右各推 1 m，中间经过 1 秒的一阶平滑。实机观感是车在画面里
   缓慢游移，30 秒附近上下最明显。
3. **手持抖动 + 地平线横滚**（`orbitShakeStrength` / `orbitShakeFrequency`）：注视点上的
   2 Hz 的两个频段的噪声（竖直 ±0.07 m、水平 ±0.02 m 的幅度，第二层再叠 0.5 倍），外加同样
   2 Hz、幅度 ±0.7° 的横滚噪声。
   强度 0 时三者都精确为 0，**地平线绝对水平**。横滚只写相机的 roll 字段，不歪 up 向量，
   所以不会连带改变俯仰。

三层都随进入/退出混合淡入淡出，烧胎特写仍然是最外层镜头，不会叠加环绕抖动。觉得晃得过头，
**先单独把某一层调到 0**，确认是哪一层再调，不要一次改好几个。想快速判断：15/45 秒左右甩
是第 1 层；30 秒附近上下飘是第 2 层；高频细碎抖动和地平线微倾是第 3 层。

仍属近似的项：机位横向摆动的来源（素材里是一段序列 transform，没有直接证据表明它移动相机
臂）、注视点摆动的实际幅度（只读到轨道形状）、以及 4 个准入布尔条件里的两个。这些在报告里
都标了证据等级，默认值可以在滑杆里改，不要当成已证实的事实。

**2.0.6 的配置需要一次默认值对齐**：那一版已经把环绕写进文档，但没有 `orbitTargetSway`
这个键。插件不读旧的扁平 `orbitEnabled`，模式仍只由 `orbitMode` 决定；缺少 `orbitMode`
的文档（2.0.5 及更早）一律按“默认”处理。对于没有 `orbitTargetSway` 的 2.0.6 文档，如果
环绕的半径/高度/注视点高度/FOV/抖动频率还精确等于那一版的出厂值（4.0 / 0.724 / 0.671 /
45 / 5），加载时会把它们换成当前默认值（5.05 / 1.0 / 0.75 / 28 / 2）；改过的值保持不变，
其余 7 组的行为完全不变。诊断面板的 `Parked orbit` 行显示
`state / blend / hold / clock / phase0 / input / speed / shake`，`Orbit UI hide`
行显示 `phase / was / hidden / int / rb / req / err`；状态切换会打一条 INFO 日志。
环绕不做镜头碰撞；该组在“默认”时的输出与未启用该功能时逐位一致。

### 环绕时隐藏 HUD

`orbitHideUi` 默认开启。进入环绕过渡的第一帧，插件只把 HUD 层
`GameLayer_Stack` 淡出并轻微下移；菜单层 `GameplayMain_Stack` 保持可见，所以
F1/F2/F3/F4/F5/B/C/ESC 第一次按下就能打开界面。退出环绕过渡开始的第一帧 HUD
开始淡入并在过渡期间回位；菜单关闭后 HUD 继续隐藏。关闭该开关时环绕仍然运行，
但 HUD 保持显示。

这是 HUD-only 隐藏：不隐藏 Anomaly 自己的窗口，也不改变游戏菜单层。第一人称、
拍照/过场相机接管、离开载具、关闭环绕或插件停止等路径会恢复 HUD。插件 Stop
运行在 Anomaly 的 Lifecycle 线程，不能直接调用 Game 线程的 ProcessEvent，因此
停止时的恢复走下一次游戏 tick 或下次插件启动的 recovery marker；若
`SetRenderOpacity` 不可用，会回退到 `HideAllLayer`/`RevertLayerShow`（这时菜单层
也会一起隐藏）。

实机验收表、构图调整建议和已知差异见
[REPORT-parking-orbit-cam.md](REPORT-parking-orbit-cam.md)；HUD 隐藏的详细验收和
边界见 [REPORT-orbit-hide-ui.md](REPORT-orbit-hide-ui.md)。

## 安装

把下面的地址添加到 Runtime 的 **Plugins > 第三方插件 > 添加插件源**，应用后到
**Plugins > 可用** 刷新并安装：

```text
https://raw.githubusercontent.com/RobinEatCorn/Anomaly-nfs19-cam/main/pluginmaster.json
```

插件在线安装目录为 `<game>/Anomaly/plugins/robineatcorn.nfs2015-chase-cam`。也可以从
[Releases](https://github.com/RobinEatCorn/Anomaly-nfs19-cam/releases) 下载
`Nfs2015ChaseCam-<version>.zip`，把 ZIP **里面的内容**解压到该目录
（`manifest.json` 必须直接在目录根部，不能多套一层文件夹）。

## Anomaly 2.7.0 – 3.1.1 兼容性

- **支持 Anomaly 2.7.0、3.0.0、3.1.0 与 3.1.1（同一个包）**。1.1.1 及更早版本使用旧插件 ID，
  在这些版本下无法加载。
- 2.7.0 删除了 `anomaly.nte.vehicle` 服务和 `nte-vehicle` capability；本版本已同步删除。
  旧版服务里的带符号车速通过 `HTVehicleMovementComponent:GetForwardSpeedKmH` 反射调用恢复：
  轮式载具的 `GetForwardSpeedKmH` 可用时，倒车、刹车俯仰和纵向加速度都使用这个精确值；
  不可用时才退回 `anomaly.nte.player` 的位置微分，并使用更大的死区和更强的平滑抑制噪声。
  函数/movement component 缓存按 `ue5.objects.generation` 失效；先用
  `HTWheeledVehicleBase` 类链排除水上载具，解析失败按 2 秒退避重试。
- 载具存在性恢复为旧版 `anomaly.nte.vehicle` 内部使用的同一组反射 getter：
  `BP_GetCurrentDriveVehicle` / `BP_GetCurrentDirvingVehicle` /
  `GetBoardWaterVehicle`。2.7.0 只是删掉了服务，游戏函数仍在；插件通过
  `anomaly.ue5.objects.find_exact` + `anomaly.ue5.process-event.invoke` 以 20 Hz
  轮询它们。getter 成功返回空表示确实不在载具上，此时不会再被冲刺速度误触发。
  玩家胶囊 `AttachParent` 仍用于车辆存在性，并在 getter 服务不可用时作为后备。
  诊断面板会显示“载具存在”“速度来源”“速度符号”和“倒车”。
- profile 门禁接受 2.7.0、3.0.0、3.1.0/3.1.1 与 3.1.2 的八个已验证 hash：2.7.0 安装包 CRLF
  `c6d97fd2...1f52`、2.7.0 仓库 LF `c37a7b3d...db2a`、3.0.0 安装包 CRLF
  `93eefb64...f1ff`、3.0.0 仓库 LF `ddba763c...2a20`、3.1.0 安装包 CRLF
  `08a3feb9...249a`、3.1.0 仓库 LF（tag v3.1.0）`9acaf134...5a82`、3.1.2 安装包 CRLF
  `7341beb0...df7d`、3.1.2 仓库 LF `228b0ac3...6501`。未知 hash 仍然
  fail-closed；如果面板显示 `hash mismatch`，请把日志里的 `got ...` 发到 issue。
- 3.0.0 的 profile 与 2.7.0 在插件依赖的 layout 字段、`ue5.GWorld` RVA 上完全一致
  （同一份 HTGame.exe），所以偏移与 pattern 未改；3.0.0 新增的 Pak、telemetry 等能力
  与本插件无关，未采纳。
- 3.1.0 的 profile 在 3.0.0 基础上只新增战斗/账号相关的 layout 和 symbol；插件依赖的
  相机 layout、`ue5.GWorld` 和 `HTGame.exe` 都没有变，所以偏移与 pattern 仍未改。
  3.1.0 SDK 下重新编译通过，3.1.0 测试宿主 10 次 reload / 660 tick 通过。
- 3.1.1 使用与 3.1.0 相同的 NTE profile（`08a3feb9...249a`），门禁直接 ready；2.1.0 的
  实机验证在 Anomaly 3.1.1 上完成。
- 3.1.2 换了新的 HTGame.exe（`ue5.GWorld` RVA 变化，两个相机入口整体 +0x230），
  profile 只在原有 layout 上增加 `cooked.vehicle.*` 计数/hash 键，插件读到的每个相机/
  车辆链偏移值都没变。2.1.1 对运行中的 3.1.2 镜像重新验证了两条相机 pattern
  （`.text` 内仍唯一）、`FMinimalViewInfo` 的 `+0x00/+0x18/+0x30/+0x34`、
  `bInCameraCut +0x2C8`、PlayerController 的 `0x1E80..0x1EB0` 视档块、vtable
  `+0x15C8` 槽位和 `VehicleMesh` 的 `AttachParent` 变换链，然后放行新的 profile hash。
  唯一真正移动的是前轮反打的轮组 TArray：3.1.2 在基类 `HTWheeledVehicleDrivable` 的
  `FrontWheels` 前插入了一个 8 字节字段，偏移从 `0x12D8/0x12E8` 变为
  `0x12E0/0x12F0`（运行中 `PropertyLink` 反射和数组内容双向确认）。细节见
  [RELEASE-NOTES-2.1.1.md](RELEASE-NOTES-2.1.1.md)。
- NTE 1.5.14（引擎文件版本 5.6.1.0）又换了一个 HTGame.exe（PE 指纹
  `nte-win64-8664-69cc3d0c-1161a000-0b8be7bc`），而 Anomaly 的 NTE profile 没变。
  2.1.2 在实机上确认相机接管、Z 键三档循环、停车环绕、前轮反打全部正常，偏移表未改动；
  门禁因此新增了 exe 指纹见证，见下面的“版本保险与安全边界”。
- 两个相机钩子只在 `CalcSceneViewInitOptions` 的场景相位写视点；早段 UI 使用上一场景
  的 pose，场景推进失败时整帧退回游戏相机。两个钩子是一个整体：任一 pattern 或 hook
  失败就释放另一个，不会留下半条路径。
- 旧 ID 的启用状态、设置目录和窗口位置不会自动迁移；请按下面的手动步骤复制。
  完整变更列表见 [RELEASE-NOTES-2.0.0.md](RELEASE-NOTES-2.0.0.md)。

### 从 2.0.6 升级

插件 ID 和设置目录不变，直接在线更新或替换插件目录即可。设置 schema 仍是版本 1；
2.1.0 删除了 `anchorSource`、`borrowStrength`、`borrowFallback`、`diagnosticZeroLag`
这几个旧高级键，旧配置里的这些键会被忽略，其余 8 组设置和窗口状态保留。

相机行为有一次架构切换：不再经过渲染线程，也不再覆盖 `CameraCache.POV.FOV`。如果你同时
使用 Camera Tools / BetterPose，2.1.0 占用的是 `ULocalPlayer::GetViewPoint`，请只保留一个
相机插件。

### 从 1.1.1 升级

旧 ID 的数据不会自动跟随，需要手动复制。操作前先备份 `Anomaly/config` 和
`Anomaly/state`：

1. 在 **Plugins > 已安装** 中停用旧版，退出游戏。
2. 删除或改名旧安装目录（在线安装为 `Anomaly/plugins/io.github.robineatcorn.nfs2015-chase-cam`，
   手动安装通常为 `Anomaly/plugins/Nfs2015ChaseCam`），避免同时存在两个同名描述符。
3. 把旧设置复制到新 ID 目录：
   `Anomaly/config/plugins/io.github.robineatcorn.nfs2015-chase-cam/`
   → `Anomaly/config/plugins/robineatcorn.nfs2015-chase-cam/`；
   文件名保持不变（`config-nfs2015-chase-cam-settings-v1.json`）。
4. 需要保留窗口位置/收藏时，编辑 `Anomaly/state/ui-window-state.json`，把
   `pluginWindows` 和 `favorites` 里的旧 ID 替换为新 ID；不要删除整个文件。
5. 在 `Anomaly/config/plugin-enablement.json` 中把旧 ID 的启用值复制给新 ID，
   或首次启动后在插件列表里重新勾选。旧设置和旧安装目录不会被自动删除。

## 实现方式

本仓库是**独立的 CMake 工程**，只消费安装好的 `AnomalySDK`，不参与 Anomaly 仓库的构建，
也不包含宿主内部头文件或对 Runtime 的修改。插件通过公开的纯 C ABI v1 服务工作：

- `anomaly.interop.signature` + `anomaly.interop.hook` 解析并 hook 两个相机函数；
- `anomaly.nte.player` 读取玩家位置/朝向、游戏相机快照和 Pawn/Controller 对象句柄；
  车速优先由 `GetForwardSpeedKmH` 精确读取，失败时才由位置微分推导；
- `anomaly.ue5.objects` + `anomaly.ue5.process-event`（可选）调用旧版载具 getter，
  判断当前是否在载具上，并调用 `GetForwardSpeedKmH` 读取带符号车速；
- `anomaly.core` 的 `read_memory` 读取 `ue5.GWorld` 链和车辆/相机对象；
- `anomaly.ue5.build`（可选）用 `profile_hash` 给车辆/视点硬编码偏移做版本门禁；
- `anomaly.config` + `anomaly.json` 持久化并解析设置（不依赖第三方 JSON 库）；
- `anomaly.ui` / `anomaly.localization` 提供窗口和翻译；
- `anomaly.ue5.names`（可选）把 `CameraViewMode.ThirdPerson` 之类的中段名字换成进程内的
  `FName` id，Z 键循环靠它判断当前档位；没有该服务时 Z 完全原生；
- `anomaly.window`（可选）使用 2.6+ 的托管窗口；没有时退回直接 UI。

### 相机与游戏线程

相机模型由 `chase_cam.hpp` 推进。Game tick 只读取玩家/车辆并发布最近完成的车辆样本；
真正的相机推进发生在引擎构造场景视图时：

```text
UWorld::Tick
  └ 早段的 UMG/Slate 世界坐标投影
      └ GetViewPoint：拷贝上一场景发布的 pose
         （此时车辆也还是上一帧最终值，二者匹配）

UGameViewportClient::Draw
  └ CalcSceneView
      └ CalcSceneViewInitOptions 进入
          ├ 读取 VehicleMesh ComponentToWorld（本帧最终）
          ├ 推进一次相机模型（orbit / burnout / FOV / shake）
          └ 发布本帧 pose
      ├ GetProjectionData → GetViewPoint：拷贝本帧 pose
      ├ CalcSceneView 第二次 GetViewPoint：拷贝本帧 pose
      └ HUD PostRender：拷贝本帧 pose
      └ CalcSceneViewInitOptions 返回后写 bInCameraCut
```

- `ULocalPlayer::GetViewPoint`：唯一的视点写入点；早于场景的调用使用上一帧 pose，
  场景内和场景后的调用使用本帧 pose；相机未激活、拍照/过场守卫不通过或场景推进失败时
  原样返回游戏相机。
- `ULocalPlayer::CalcSceneViewInitOptions`：进入时推进模型；返回后把插件声明的跳变
  按位或进 `FSceneViewInitOptions::bInCameraCut`（`+0x2C8`），保留游戏自己的 cut。
- 插件不在渲染线程写任何视图字段，也不写 `CameraCache.POV`；游戏相机仍然是游戏逻辑
  看到的事实。

车辆位置来自角色胶囊 `AttachParent` 指向的 `VehicleMesh` 的 `ComponentToWorld`：
Game tick 读取一次用于存在性和车头朝向，场景相位再读一次用于本帧相机。没有
`SampleRing`、渲染时钟映射或 proxy 拆分。

不扫描 GObjects；`ue5.GWorld` 只在 profile pattern 命中后解析一次全局槽位。载具 getter
通过 Host 的 `ue5.objects.find_exact` 和 `ue5.process-event.invoke` 调用，20 Hz 轮询并缓存。

## 目录

```text
.
├── CMakeLists.txt        独立工程，find_package(AnomalySDK)
├── CMakePresets.json     MSVC x64 preset
├── manifest.json         插件包 Manifest（id / 服务 / capability）
├── pluginmaster.json     第三方插件源条目
├── RELEASE-NOTES-2.1.2.md 1.5.14 适配：构建指纹门禁、诊断日志开关
├── RELEASE-NOTES-2.1.1.md 3.1.2 适配：profile hash + 相机偏移复核
├── RELEASE-NOTES-2.1.0.md 游戏线程场景相位相机、2.1.0 验证
├── RELEASE-NOTES-2.0.6.md 停车环绕、第 8 组设置
├── RELEASE-NOTES-2.0.5.md 设置分组、米制机位、漂移前轮、车体朝向
├── RELEASE-NOTES-2.0.4.md Z 键三档视角循环（追车/第三人称/第一人称）
├── RELEASE-NOTES-2.0.3.md NFS 漂移前轮反打（低速门槛/平滑交接）
├── RELEASE-NOTES-2.0.2.md 弹簧滑块与默认看向值说明
├── RELEASE-NOTES-2.0.1.md 闪屏/重影修复说明
├── RELEASE-NOTES-2.0.0.md 2.7.0 适配与迁移说明
├── REPORT-phase2-h1.md   Z 键三档循环：实现、验收矩阵与已知限制
├── REPORT-parking-orbit-cam.md 停车环绕：构建、回归与实机验收清单
├── REPORT-orbit-hide-ui.md 环绕时隐藏 HUD：实现、验收与边界
├── REPORT-orbit-hide-ui-probe.md HUD 隐藏的探针与 API 可用性排查
├── mingw.cmake           MinGW-w64 交叉编译工具链文件
├── build-mingw.sh        一键交叉编译 / 校验 / 打包 / 安装（Linux、WSL）
├── plugin.cpp            薄入口：只填 AnomalyPluginDescriptorV1 的函数表
├── src/                  插件的全部实现（见下节「源码布局」）
├── chase_cam.hpp         NFS 2015 相机模型（两个预设）
├── orbit_shot.hpp        停车环绕模型（几何、weave、状态机）
├── orbit_ui_hide.hpp     HUD 隐藏纯状态机（进入/保持/退出与干预）
├── shot_blend.hpp        镜头之间围绕车身 pivot 的混合
├── view_blend.hpp        渲染帧插值
├── localization.hpp      插件自己的本地化 helper（不依赖宿主内部头文件）
├── locales/zh-CN.json    中文文案
├── tests/                相机模型的验收夹具，不依赖游戏
├── LICENSE               AGPL-3.0-only
└── README.md
```

### 源码布局

`plugin.cpp` 只保留 `AnomalyPluginEntryV1`：它把 `src/` 里的函数地址填进插件描述符，
其余实现全部按职责拆在 `src/` 下。跨文件的函数声明集中在 `src/internal.hpp`，
共享状态（`Context` 及其子状态）在 `src/state.hpp`，常量与 hook pattern 在 `src/constants.hpp`。

| 文件 | 职责 |
|---|---|
| `src/constants.hpp` | 全部 `constexpr`：ID、默认值、hook pattern、引擎偏移、设置 schema |
| `src/state.hpp` | `Context` 及各子状态结构；字段顺序即线程契约 |
| `src/sdk.hpp` | 函数指针 typedef、SDK 支撑函数的声明、`g_*` 原子量外声明 |
| `src/internal.hpp` | 模块间函数声明（跨 TU 用） |
| `src/globals.cpp` | 5 个 `g_*` 原子量（detour 原始函数与活动实例） |
| `src/sdk_support.cpp` | `Status`/`Bytes`/`Query`/`*Ready`/`Read`/`Write`/`Log`/`Note*` |
| `src/lifecycle.cpp` | `Load`/`Start`/`Stop`/`Unload`/`Update` 五个 ABI 回调 |
| `src/game_tick.cpp` | `QueryPlayer`、运动学积分、偏航来源选择 |
| `src/presenter.cpp` | T2 presenter 的 seqlock 写入与 `UpdateCamera`（含环绕与特写分层） |
| `src/orbit_ui.cpp` | 环绕 HUD 的 Game 线程解析、透明度/位移动画与恢复 |
| `src/display.cpp` | `UpdateDisplay` 与诊断快照 |
| `src/hooks.cpp` | 两个游戏线程 detour 的签名解析、安装、释放 |
| `src/view_point.cpp` | 场景相位推进、视点拷贝与 cut 写入 |
| `src/view_mode_cycle.cpp` | Z 三档循环：档位监视、切档去抖、相机守卫、进车/下车规则 |
| `src/vehicle_runtime.cpp` | profile 门禁、`ue5.GWorld`/玩家链、车辆变换与存在性 |
| `src/build_fingerprint.cpp` | 运行中 exe 的 PE 指纹（PE 头解析、格式化、三段门禁策略） |
| `src/diagnostic_trace.cpp` | `diagnosticTrace` 开关控制的 `chase-diag:` 诊断日志行 |
| `src/vehicle.cpp` | 车辆存在性与速度读取 |
| `src/wheel_steer.cpp` | 漂移前轮反打 |
| `src/burnout.cpp` | 烧胎探查与镜头信号 |
| `src/ahud_probe.cpp` | AHUD 帧探针 |
| `src/settings.cpp` | 设置校验、持久化、默认值、八组的有效值解析 |
| `src/settings_groups.hpp` | 分组枚举、三态模式、自定义值快照与旧配置推断 |
| `src/ui.cpp` | `Draw`、分组设置面板与诊断面板 |

## 构建

只支持 Windows x64 与 Anomaly Plugin API v1。先安装 Anomaly SDK 组件：

```powershell
cmake --install C:\path\to\anomaly-build --prefix C:\AnomalySDK --component SDK

cmake --preset default -DAnomalySDK_DIR=C:/AnomalySDK/lib/cmake/AnomalySDK
cmake --build --preset default
```

等价的手工命令是 `cmake -S . -B build -DAnomalySDK_DIR=...` 加
`cmake --build build --config RelWithDebInfo`。

可加载的包默认写到 `build\package\robineatcorn.nfs2015-chase-cam`，其中包含 `plugin.dll`、`manifest.json`
和 `locales\`。导入库与 PDB 分别写到 `build\lib` 和 `build\symbols`，不会混进包目录。

### 用 MinGW-w64 构建（可选）

插件只跨纯 C ABI，SDK 包里的 `Anomaly::sdk` 也只是 header-only 的 INTERFACE target，所以插件本身
可以用 MinGW-w64 构建；Anomaly Runtime 和官方工具仍然需要 MSVC/VS2022。

在 Windows 上用 MinGW 直接构建：

```powershell
cmake -S . -B build.mingw -G "MinGW Makefiles" `
  -DCMAKE_BUILD_TYPE=RelWithDebInfo `
  -DAnomalySDK_DIR=C:/AnomalySDK/lib/cmake/AnomalySDK
cmake --build build.mingw
```

在 Linux/WSL 上交叉编译用仓库里的 `build-mingw.sh`。脚本会定位 SDK、用 `mingw.cmake`
配置并编译，最后校验 `plugin.dll` 只导入系统模块、导出 `AnomalyPluginEntryV1`：

```sh
./build-mingw.sh                        # -> build.mingw/package/robineatcorn.nfs2015-chase-cam
./build-mingw.sh --zip                  # 另出 dist/Nfs2015ChaseCam-<version>.zip
./build-mingw.sh --install D:/Games/NTE # 装到 <game>/Anomaly/plugins/robineatcorn.nfs2015-chase-cam
./build-mingw.sh --run-tests            # 跑全部 10 个验收夹具；WSL2 直接运行，纯 Linux 用 wine
./verify-release.sh --allow-missing-host-tools  # 发布前检查包/ZIP/清单
./build-mingw.sh --help                 # 全部选项
```

需要 `x86_64-w64-mingw32-g++-posix` 和 Python 3（发布检查及无 `zip` 命令时的
ZIP 打包）：GCC 的 win32 线程模型里 libstdc++ 没有 `std::mutex`。SDK 默认取 `../Anomaly/.build/windows-vs2022/package/sdk`，可以用 `--sdk`
或 `ANOMALY_SDK_DIR` 覆盖。等价的手工步骤：

```sh
cmake -S . -B build.mingw -DCMAKE_TOOLCHAIN_FILE=mingw.cmake \
  -DAnomalySDK_DIR=/path/to/AnomalySDK/lib/cmake/AnomalySDK -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build.mingw
```

`CMakeLists.txt` 在 MinGW 下会自动加 `-static -static-libgcc -static-libstdc++`，让
`plugin.dll` 只导入 `KERNEL32.dll` 和 `msvcrt.dll`（两者都是 Windows 系统模块）。否则
`libstdc++-6.dll` / `libgcc_s_seh-1.dll` / `libwinpthread-1.dll` 会被插件加载器当作包内私有依赖：
必须随包分发，还会参与“同名模块已加载”冲突检查，反而更容易导致插件被拒绝。

MinGW 产物没有经过 Anomaly 上游 CI 验证；`anomaly-plugin validate` 和 `anomaly-test-host` 是
MSVC 构建的官方工具，但它们通过 `LoadLibrary` 加载纯 C ABI 的 DLL，可以用于验证 MinGW 包。

## 验证与安装

```powershell
ctest --preset default
anomaly-plugin validate .\build\package\robineatcorn.nfs2015-chase-cam
anomaly-test-host --plugin .\build\package\robineatcorn.nfs2015-chase-cam --reload 10 --ticks 60
```

离线 TestHost 没有游戏适配器，NTE 服务和 build 门禁会保持不可用；它只验证包能正常加载、卸载、
重载，以及门禁关闭时不会留下 hook lease。

WSL2 里可以用 Linux `ctest` 直接执行交叉编译出的 Windows 夹具。`anomaly-plugin` 和
`anomaly-test-host` 是 Windows 程序，包目录参数要先转成 Windows 路径：

```sh
ctest --test-dir build.mingw --output-on-failure
# 只跑停车环绕模型、HUD 隐藏状态机与设置分组
ctest --test-dir build.mingw -R orbit --output-on-failure
ctest --test-dir build.mingw -R settings --output-on-failure
pkg="$(wslpath -w build.mingw/package/robineatcorn.nfs2015-chase-cam)"
anomaly-plugin validate "$pkg"
anomaly-test-host --plugin "$pkg" --reload 10 --ticks 60
```

手动安装时，把 `build\package\robineatcorn.nfs2015-chase-cam` 整个目录复制到
`Anomaly\plugins\robineatcorn.nfs2015-chase-cam`，或者在游戏目录前缀上直接安装：

```powershell
cmake --install build --config RelWithDebInfo --prefix C:\path\to\game --component GameRuntime
```

两种方式都会得到 `<game>\Anomaly\plugins\robineatcorn.nfs2015-chase-cam`，然后在游戏内
**Plugins > 已安装** 里启用。
验收逐帧证据可以用 `cmake -S . -B build.trace -DNFS2015_VIEWMODE_TRACE=ON` 单独构建：
它每个 Game tick 多打一行 `viewmode trace:`（档位、`view_active`、`chase_wanted`、
相机守卫否决次数、抓拍相机标志）。正式包不带这个开关。

WSL 里可以用 `./build-mingw.sh --install D:/Games/NTE` 直接装到游戏目录。发布 ZIP 的流程见
下面的[发布](#发布)一节：ZIP 根目录必须直接包含 `manifest.json`。发布前可以运行
`./verify-release.sh --allow-missing-host-tools` 检查 manifest、包内容、ZIP 根目录和 DLL
导入/导出；完整宿主工具与实机矩阵见 [RELEASE-CHECKLIST-2.0.0.md](RELEASE-CHECKLIST-2.0.0.md)。

## 使用

- 驾驶时 `Z` 在**追车 / 普通第三人称 / 第一人称**之间循环；未驾驶时 `Z` 保持游戏原生的
  第一/第三人称切换。插件只在检测到当前驾驶载具时接管视角。
- 默认预设是 **NFS 2015（实机数据）**：车后约 5.10 m、高 1.49 m，look-at 高度 1.225 m，
  FOV 43.0–63.1°（垂直；16:9 下约 70–95° 水平），速度位移在 0–50 mph 内后拉 1.3 m，
  roll 上限 4.7°。
- **电影化重建** 使用 `NFS2015_PRESET`：机位与视野更夸张，漂移推近/下压、侧倾与 NOS FOV 都更大，
  属于观感重建而非实机数据。
- 机位几何用两个米制滑杆：**水平距离（静止，车后）** 默认 5.10 m（3.0–8.2 m），
  **高度（静止，离地）** 默认 1.49 m（0.45–4.6 m）。距离只改变水平位置，高度只改变垂直
  位置；速度、漂移、加速和坡度增量按各自轴的比例缩放。
- “静止”指停车状态：速度会把高度抬到约 1.79 m 并后拉约 1.3 m，漂移会推近并下压；状态行
  同时显示实时相机高度，滑杆始终表示静止基准值。
- 电影化预设的基础姿态是 5.2 / 1.55；默认滑杆 5.10 / 1.49 会把它的静态基准覆盖成
  5.10 / 1.49，动态幅度约小 2%–4%，这是绝对值控件的预期行为。
- 旧配置的 `cameraScale` / `originOffsetCm` 仍可读取并自动换算：距离 = 5.10 × scale，
  高度 = 1.49 × scale + (offset + 70) / 100。只调过 scale 的配置与旧版完全等价；新文档同时
  写回旧字段（夹紧到旧范围）以支持降级，极端组合的静态高度会与新版不同。
- `speedDistanceScale`（速度/加速距离倍率）仍是独立的动态距离倍率，和 `cameraDistanceM`
  的职责不同。
- 其余调整收进 **机位几何** 和 **镜头动态** 两个组，切到“自定义”才显示滑杆：视口宽高比、
  速度/加速距离倍率、侧倾强度、刹车俯仰强度、镜头震动强度与“仅在漂移时倾斜”（默认开启）。
- **坡度跟随** 默认开启：机位随车辆 `ComponentToWorld` 的车身俯仰一起抬降，注视点仍保持车头水平方向，
  因此上下坡时相机到坡面的高度基本稳定、地平线不左右歪。NFS 的 `GradientAdjustments` 只做
  ±10° 内的次级微调：上坡 look/rest = `0.5 / 2.0`，下坡 = `0.3 / 0.25`。
- 面板的 **坡度跟随** 组控制它：“默认 / 自定义”都跟随车身俯仰，“关闭”回到旧的 yaw-only
  机架；自定义里的 **坡度构图强度** 控制次级微调的倍率（0–2，0 只保留基础车身跟随）。
  高级里的 `position and yaw only` 诊断仍会强制关闭坡度。

### 设置面板

窗口按 **基础类型 + 三态模式** 组织：默认只显示 8 个组标题和模式按钮，点“自定义”才展开该组的
滑杆。顶部保留全局项：启用相机、预设（NFS 2015 / 电影化重建）、恢复默认值；锚点来源、锁定游戏
相机强度、4 个诊断开关和诊断计数收在默认折叠的 **高级** 里。

| 基础类型 | 可选模式 | 自定义里能调什么 |
|---|---|---|
| NFS 镜头（FOV） | 默认 / 关闭 | 没有数值，这组只切换是否写入 NFS 水平 FOV |
| 机位几何 | 默认 / 自定义 | 水平距离、高度、速度距离倍率、视口宽高比 |
| 镜头弹簧 | 默认 / 自定义 | 7 个跟随弹簧 |
| 镜头动态 | 默认 / 自定义 / 关闭 | 侧倾、刹车俯仰、震动强度，“仅在漂移时倾斜” |
| 坡度跟随 | 默认 / 自定义 / 关闭 | 坡度构图强度 |
| 漂移前轮 | 默认 / 自定义 / 关闭 | 准入速度、最大角、增益、采样点、滑移角、转速、force turn 时长 |
| 烧胎特写 | 默认 / 自定义 / 开启 | 特写 FOV、震动、进入/退出/起步时序、进入/保持速度、侧别 |
| 停车环绕 | 默认 / 自定义 / 关闭 | 进入延迟、周期、半径、相机高度、注视点高度、机位横向摆动、注视点低频摆动、FOV、手持抖动/横滚强度、噪声频率、隐藏 HUD |

三态的含义：

- **默认**：使用插件内置常量（与预设无关），这一组不画任何滑杆。
- **自定义**：使用这一组自己的数值，并把该功能强制打开（例如“漂移前轮”选自定义会重新启用
  反打，即使上一态是关闭）。只有这个状态显示滑杆。
- **关闭 / 开启**：保留内置数值，只翻转开关。“烧胎特写”的内置默认是关，所以它的第三态
  叫“开启”；其余组都叫“关闭”。“机位几何”“镜头弹簧”没有关闭态，“NFS 镜头”没有自定义态。

切换模式不会清掉这一组的自定义数值：切到“默认”或“关闭”后数值仍留在设置文件里，切回
“自定义”立即恢复。只有“恢复默认值”会把所有模式归零并清空自定义数值。

几条固定规则：

- **FOV 独立成组**，不并进“机位几何”：否则“关闭 FOV”和“保留自定义几何”会互相冲突。
- **镜头弹簧只在 NFS 2015 预设下显示**：电影化重建本身不使用这些弹簧值，所以切到该预设时整组
  隐藏；自定义值仍然保留，切回 NFS 后继续生效。
- **旧配置自动推断模式**：设置文件仍是 schema 版本 1，新增的每组 `mode` 字段是可选的。旧文件
  没有这些字段时，插件用文件里的数值和开关推断：FOV 关着 → “关闭”，坡度关着 → “关闭”，
  烧胎关着 → “默认”，数值与内置常量不同 → “自定义”。开关优先于数值，所以“功能关着但参数被
  调过”推断为“默认”，参数保留但不会把功能重新打开。
- **参数键保存自定义值，开关键保存生效值**：所以旧版本插件读新文件时，看到的开关行为与新版
  一致；同一个文件也能被新旧版本来回读写。**停车环绕是唯一的例外**：它从未发布，所以
  不写也不读扁平 `orbitEnabled`，模式只由 `orbitMode` 决定。

模式字段是 `nfsLensMode`、`rigMode`、`springsMode`、`dynamicsMode`、`slopeMode`、
`wheelSteerMode`、`burnoutMode`、`orbitMode`，取值 0 = 默认、1 = 自定义、
2 = 反向（关闭/开启）。新增组只能追加在末尾：枚举值和键序是存储契约。

**停车环绕不做历史推断**：文档里没有 `orbitMode`（例如 2.0.5 写的文档）时，这一组按
“默认”处理，也就是用内置数值开启（与全新安装一致）；文档里即使带着 orbit 数值也不会
改变这一判断。其余 7 组的模式与推断规则完全不变。

### Z 键视角循环

驾驶时 `Z` 由插件接管，变成三档循环：

```text
追车（NFS 模型） --Z--> 普通第三人称 --Z--> 第一人称 --Z--> 追车
```

- **追车与普通第三人称在游戏里是同一个 tag**（`CameraViewMode.ThirdPerson`），区别只在插件
  是否输出机位：追车 = 插件想追车 + tag 命中；普通第三人称 = 插件完全不碰相机。
- 每一次切档最终都走游戏自己的切档函数，插件只在 `orig` 返回成功后记账。游戏拒绝时
  （0.5 秒手动冷却、过场的 `limit > 0` 窗口）插件**原样接受**，不猜、不补、不卡死。
- **上车规则是固定的，没有设置项**：
  - 第三人称上车 → 直接进追车；
  - 第一人称上车 → 保持第一人称（你刚才在用它），第一次 `Z` 才进追车；
  - 上车时游戏正处在过场（`Fixed`/`Seat`）→ 请求挂起，等回到第三人称/第一人称再应用一次。
- 你按 `Z` 主动退出追车后，插件不会自作主张再接管；下车、过场、传送都会先交还相机，
  回到第三人称后只在"仍然想要追车"时才重新覆盖。
- **游戏自己的相机优先**：进入 F8 抓拍（`CineCameraComponent` 挂在控制器上）或任何游戏
  自己开镜的模式时，插件立刻停止覆盖，退出后自动接回追车。判定读的是控制器上那个"游戏
  自己的电影相机"指针（正常驾驶时为空），读数失败按"没有"处理。
- 关闭总开关或未驾驶时，`Z` 完全原生。
- 覆盖要求**每一帧**从控制器读到的 tag 就是 `ThirdPerson`：读数不可用、换控制器、快照失败
  都会立刻停止覆盖（退回游戏原相机），不会因为状态过期把追车画面盖在第一人称或过场上。
- 该功能需要 `anomaly.ue5.names` 才能把 tag 文本换成 id；没有这个服务时 Z 保持原生，
  相机部分的功能不受影响。

### 坡度跟随设置

坡度参数写在插件设置文件里；窗口只暴露总开关和构图强度。旧设置文件缺少这些字段时会使用
下面的默认值，不需要重置：

| 字段 | 默认 | 范围 | 含义 |
|---|---:|---:|---|
| `slopeFollow` | `true` | 开/关 | 车身坐标架与 gradient 的总开关 |
| `slopeStrength` | `1.0` | 0–2 | gradient 微调的倍率；0 只保留基础车身跟随 |
| `slopeMaxGradientDegrees` | `10.0` | 0–30° | 只限制 gradient 微调，不限制基础车身跟随 |
| `slopeUpLookAt` | `0.5` | 0–2 | 上坡注视俯仰系数（每弧度坡度） |
| `slopeUpRest` | `2.0` | 0–4 | 上坡机位高度系数（米/弧度坡度） |
| `slopeDownLookAt` | `0.3` | 0–2 | 下坡注视俯仰系数 |
| `slopeDownRest` | `0.25` | 0–4 | 下坡机位高度系数 |

`slopeStrength` 和四个 gradient scalar 只影响次级微调；即使 `slopeMaxGradientDegrees = 0`
或 `slopeStrength = 0`，相机仍会跟随完整车身俯仰。坡度几何的离线验收值、构建/TestHost
结果和实机确认记录见 [REPORT-slope-gradient.md](REPORT-slope-gradient.md)。

### 车辆变换与失败退化

驾驶时车辆位置只来自角色胶囊 `AttachParent` 的 `VehicleMesh` `ComponentToWorld`。
Game tick 用它发布存在性和车头朝向；场景相位在车辆已经跑完后重新读取同一个变换，
因此相机和即将绘制的车共享同一帧。

- profile hash 不匹配或 pattern 找不到：不安装两个相机钩子，完全使用游戏相机；
- 车辆变换读不到：按最近样本的速度最多外推 2 帧（150 ms），超时请求一次 cut 并回到游戏相机；
- Game tick 的玩家链与 Host 快照相差超过 1 cm 连续 3 次：视为偏移表失效，场景推进 fail-open。

### 漂移前轮反打

漂移时前轮视觉上指向车辆**实际运动方向**，形成 NFS 2015 风格的 countersteer。目标角来自
前轴中心运动方向与车身前向的夹角，不是玩家输入；有独立的视觉最大角和转速限制。

设置面板的 **漂移前轮** 组只显示一行摘要；本节是完整行为说明，参数在“自定义”里调整。

进入/退出使用 NFS 2015 的 drift 状态机，而不是每帧二值开关：

- 进入速度默认 **54 km/h（15.0 m/s）**，可在窗口中用滑块调整（20–160 km/h），只用于
  `grip → entering`。一旦进入漂移，**没有维持速度下限**；速度降到 54 km/h 以下、
  甚至大漂移角导致前向速度接近 0，只要滑移还存在，就继续反打；
- 进入/退出使用**后轴滑移**：进入 **6.5°**，退出 **3°**；进入后至少保持 **0.5s**，退出条件
  需要持续 **0.25s**；读不到后轴位置时回退到车身滑移；
- 进入有 **0.2s** 的视觉 blend；退出阶段继续保持反打目标 **0.3s**，之后在 grip 交接时以
  **150°/s** 收敛到原厂角，不做逐帧回正；真正退出后 0.5s 内不再重新进入，避免阈值附近闪断；
- 漂移中**每个方向**第一次按下**漂移同向**的转向键时（起漂时已经按住也算），如果此时反射
  转向采样还没更新，会用**实测原厂前轮角**作为入口意图，立即进入 quick turn，不再先走原厂慢转。
  前轮以 **150°/s** 转向漂移方向，直到“前轮视觉最大角”；松开该键或漂移结束立即回到
  反打目标。每次漂移中左、右方向各最多触发一次；本次漂移的第一次触发沿用 **6.5°**
  漂移门槛，之后连续变向到另一侧时，需要后轴滑移反号并达到 **10°** 才会触发；
  变向时已按住的新方向键会立即触发；回到已经触发过的一侧不会再次触发；按反打方向不会触发。
  短暂松开手刹回到 grip 后 **1.5s** 内再起漂，仍保留本次漂移的左右计数；超过 1.5s 才重置；
- **force turn 覆盖层**：quick turn 不可用时，在底层已经进入漂移后长按漂移同向键超过设定时间
  （默认 **0.4s**，面板可调），前轮会强制保持在该漂移方向的最大角，效果与 quick turn 相同；
  它不是一次性，松键后退出并回到当前底层状态机目标。底层 `entering/drifting/releasing` 的
  状态转移、blend 和计时器都不受 force turn 影响；releasing 阶段仍保持 force turn，直到
  松键、按键不再指向当前漂移方向或底层回到 grip。长按计时在 quick turn 激活期间继续累计，但 quick turn 的视觉优先；
  quick turn 因退出滑移结束而键仍按着时，已满 0.4s 的 force turn 可以无缝接上；
- 进入前读取原厂前轮实际角度，退出时用方向盘输入估算原厂角，只有手动角收敛到原厂角附近
  才恢复游戏的车轮动画控制器和 `RelativeRotation`，避免一帧跳变；
- 反打目标默认使用**前轴中心速度** `v_front = v_center + omega × r_front`，而不是车身中心速度；
  新增的“反打采样点”滑块把计算点沿前轴左右移动（以半轮距的百分比表示）。采样点随漂移
  方向镜像：0 是前轴中点，**+100% 是漂移内侧前轮**，**-100% 是外侧前轮**，所以左右漂移
  使用同一个滑块值会得到镜像后的同一侧采样；两个前轮仍共用同一个视觉角，不做 Ackermann。
  目标角随滑移角连续缩放，达到 **40°** 滑移角才到全角；默认最大视觉角 **32°**。

总速度矢量退化到 0.5 m/s 以下时，速度方向无法定义；此时保留最后一次反打目标最多 0.5s，
速度恢复后继续同一 drift。这只是数值保护，不是“低于某个速度就退出”的门槛。

实现上会在漂移期间暂时关闭游戏的车轮动画控制器，直接写四个轮子的 `RelativeRotation`：
前轮由反打角和视觉滚动组成，后轮只保留视觉滚动。这样车轮的滚动不会再和反打角叠加产生
进动；退出漂移、离开载具、关闭功能或停止插件时，恢复原厂 `RelativeRotation` 和动画开关。
整个功能只改视觉，不修改物理、输入或车辆移动组件。

| 字段 | 默认 | 范围 | 含义 |
|---|---:|---:|---|
| `wheelSteerEnabled` | `true` | 开/关 | 视觉反打总开关 |
| `wheelSteerEntrySpeedKmh` | `54` | 20–160 km/h | 漂移准入速度；只用于进入，不用于维持 |
| `wheelSteerMaxDegrees` | `32` | 20–50° | 前轮视觉最大角 |
| `wheelSteerGain` | `1.0` | 0.5–1.5 | 滑移角到目标角的倍率；最终仍受最大角限制 |
| `wheelSteerSamplePercent` | `0` | -100–100% | 反打采样点沿前轴的半轮距百分比；0 为前轴中点，正值在内侧、负值在外侧，随漂移方向镜像 |
| `wheelSteerFullSlipDegrees` | `40` | 10–60° | 达到最大视觉反打所需的滑移角 |
| `wheelSteerRateDegreesPerSecond` | `150` | 60–1200°/s | 前轮角速度上限 |
| `wheelSteerForceTurnDelay` | `0.4` | 0.1–2.0s | quick turn 不可用时，长按漂移同向键多久触发 force turn |

内部常量：起漂速度默认 54 km/h（滑块 20–160）、进入/退出滑移角 6.5°/3°、最短保持 0.5s、
退出确认 0.25s、进入 blend 0.2s、退出保持反打 0.3s 后交接、入口原厂角混合 8–22°、入口实测角兜底 1.5°、
跨 grip quick-turn 记忆 1.5s、漂移同向快速锁向 150°/s（每次漂移左右各一次；首次 6.5°，
连续变向需后轴滑移反号并达到 10°，已触发过的一侧不重复）、force turn 默认 0.4s（quick turn
不可用时按住漂移同向键触发，releasing 保持，grip 退出）、反打接管门槛 5°、
原厂前轮估算最大角 35°。
窗口中的“前轮转向”状态行显示实际角 / 目标角、轮数、`active/stock`、force turn 状态和当前反打采样点。

### NFS 镜头（FOV）

**NFS 镜头（FOV）** 保持在“默认”时，场景相位把 NFS 模型算出的水平 FOV 写入
`FMinimalViewInfo::FOV` 和 `DesiredFOV`；面板 `FOV` 显示实际水平 FOV。关闭后保留游戏原 FOV。
插件不写 `CameraCache.POV.FOV`。

### 相机模型时间

Game tick 只发布车辆样本、读取配置并清零本帧门闩；相机模型在
`CalcSceneViewInitOptions` 进入时推进一次，随后所有消费者拷贝同一份 pose。这条路径无分配、
无自有锁、无日志；只用栈缓冲、原子快照和宿主 hook lease。

## 状态行与诊断

主窗口常用状态：

- `Camera` / `View-point hook`：相机是否启用、两个游戏线程钩子是否都装好；
- `版本门禁`：`ok / hash / pattern / service / offset / off / read`；
- `车辆链`：Game tick 的玩家链与 Host 快照的最大差值和累计不一致次数；
- `载具存在` / `车辆读取失败`：车辆存在性与 `AttachParent` 读取失败计数；
- `水平 FOV`、`镜头-车辆距离（输出 / 原始）`、`速度`、`侧滑角`、`漂移量`；
- `前轮转向`：漂移前轮视觉反打的实际角 / 目标角、前轮数量和 `active/stock` 状态；
- `视点写回次数` / `视点推进失败跳过` / `相机切镜写入` / `无视图切镜跳过` /
  `位姿作废` / `外推帧` / `外推超时`：场景相位适配层的计数。

诊断开关（`Diagnostic: ...`）会刻意关闭某些通道，仅用于二分问题：

- `position and yaw only`：关闭 pitch/roll/镜头写入；
- `keep the Game's position` / `rotation`：保留游戏对应通道；
- `write the chase-diag log line`：打开后每 2 秒最多一行 `chase-diag:` 日志（门禁、车辆链、两个钩子调用次数、守卫原因），默认关闭。

## 版本保险与安全边界

插件会直接读写 `FMinimalViewInfo`、`FSceneViewInitOptions` 和车辆对象，因此不能对任意游戏
版本无条件启用。门禁看**两样**东西：运行中 `HTGame.exe` 的 PE 指纹（`Machine`、
`TimeDateStamp`、`SizeOfImage`、代码段的 `VirtualSize`，启动时从内存读一次 PE 头，开销 8 KiB），
和 Anomaly NTE Profile 的原文 SHA-256。Profile 哈希只能证明 Anomaly 的 profile 文件没变，
证明不了 exe 没变（1.5.14 就是 exe 变了、profile 没变）。所以按三段判断：

- 指纹在已验证清单 `kVerifiedBuildFingerprints` 里 → 直接 `ready`，即使 profile 哈希不认识
  （偏移是按 exe 验证的，profile 只是 Anomaly 的容器）；日志会写明 profile hash 未收录；
- 指纹不认识、但 profile 哈希在 `kAcceptedProfileHashes` 里 → 也 `ready`，但打一条 WARNING，
  面板的版本门禁显示 `ok-unverified`、诊断区新增的 `构建指纹` 行显示 `unverified`。这是
  fail-open：相机照常接管，靠运行期的玩家链叉校验和车辆读取失败计数兜底；
- 两边都不认识 → 维持 fail-closed：不装相机钩子、不写任何游戏内存，日志和面板同时打出
  指纹与 profile 哈希两个值。

门禁之外的兜底与安全边界：

- 两个函数入口仍通过运行时 pattern 解析；pattern 不命中会按 2 秒窗口重试，仍失败则锁存并
  保持游戏相机；
- Game tick 的玩家链与 Host 快照相差超过 1 cm 连续 3 次，视为偏移表失效，场景推进 fail-open；
- hook 回调使用宿主 generation lease；热重载时先撤 callback 再释放 hook。

Z 键 detour 单独走**自己的**门禁，任何一条不成立就整条透传给游戏：pattern 唯一命中、
vtable 槽双校验、`anomaly.ue5.names` 能按文本反查到 tag id、当前控制器快照可读、正在驾驶、
本次调用来自本控制器、总开关打开。tag 读不出来时按“第三人称”处理（fail-open），这样没有
names 服务的宿主仍然保留追车行为，只是 Z 不再循环。

**2.5 兼容**：2.5 没有可选的 build service，因此游戏线程相机不启用，只保留游戏的原始相机。
2.6+ 如果 build service 存在但 hash 不匹配、exe 指纹也不认识，相机同样完全不接管。

这不是“任何未知版本都绝不会崩”的数学保证：如果游戏/Anomaly 更新后 profile hash 没有变化、
但字段实际移动，或者 UE 对象在读取时被释放，原始内存访问仍可能触发 Windows access violation；
C++ `try/catch` 捕获不到这类异常。遇到新版本请先把新 hash 加入 allowlist、复验偏移表，
再发布新插件。

## 冲突与限制

- 与 **Camera Tools**、**BetterPose** 的相机 Hook 互斥：`ULocalPlayer::GetViewPoint`
  同一时间只能有一个所有者。先停用其他相机插件，或在窗口里点 **Retry hook**。
- 插件不做镜头碰撞射线，贴墙时可能穿模。
- `Camera distance (m)` 和 `Camera height (m)` 改的是相机，不改变车辆物理或游戏碰撞。
- 本次未实现车身 roll 与腾空混合：`onGround` 仍恒为 true。跳跃/腾空时相机继续按车辆 proxy
  的俯仰跟随车头，不做空中姿态稳定。
- 坡度来自车辆 `ComponentToWorld` 的 forward。首次加载或重置后读取失败时，场景推进会
  fail-open 到游戏相机。
- 已知遗留：重刹车/漂移时模型仍可能出现一次点头式 pitch，当前不在本版验收范围。
- 版本保险是**有意降级**：profile 不匹配时相机功能不会工作，优先保证不把游戏写崩；更新插件
  后再恢复。

## 与 Anomaly 内建版本的关系

本包从 Anomaly `local` 分支的内建插件移植而来，但不再属于 Anomaly 源码树：

- 插件 ID、作者和版本独立，不再使用 `anomaly.builtin.*` 命名空间；
- `localization.hpp` 复制进本包，不再引用 `plugins/common/`；
- 设置读写改用宿主 `anomaly.config` + `anomaly.json`，不再链接 nlohmann/json；
- Anomaly 的 `CMakeLists.txt`、`README.md`、`docs/user-guide/built-in-plugins.md` 与
  `plugins/README.md` 均不需要修改。

`local` 分支上另有 ACE loader-hook 冻结策略和全局 `/utf-8` 编译选项两个提交；它们不属于相机特性，
也没有移植到这里。`/utf-8` 只在本工程的 target 上设置，ACE 行为由 Runtime 自己决定。

## 待触发

以下项目只有在未来出现明确需求或新证据时才做，不属于本版：

- 刹车重减速的点头 pitch 进行单独的模型/信号修正；
- 如果游戏改变 `FMinimalViewInfo` / `FSceneViewInitOptions` / 车辆组件布局，更新
  `kAcceptedProfileHashes`、偏移表和 pattern，而不是放宽门禁；
- 如 Anomaly 改变 hook 服务 ABI，升级时重新验证 `anomaly.interop.hook` 与 lease 行为。

## 发布

`manifest.json`、`pluginmaster.json` 与 `plugin.cpp` 里的描述符必须一致，当前 ID 为
`robineatcorn.nfs2015-chase-cam`，当前版本 `2.1.2`。ID 一旦发布就不应再变。

发布门禁、离线/实机测试矩阵、产物哈希和回滚步骤记录在
[RELEASE-CHECKLIST-2.1.2.md](RELEASE-CHECKLIST-2.1.2.md)。2.1.0 那一轮见
[RELEASE-CHECKLIST-2.1.0.md](RELEASE-CHECKLIST-2.1.0.md)。2.1.0 的架构、E4b 数据、
故障注入和 fail-open 结果见 [RELEASE-NOTES-2.1.0.md](RELEASE-NOTES-2.1.0.md)；
2.1.1 的 3.1.2 适配证据见 [RELEASE-NOTES-2.1.1.md](RELEASE-NOTES-2.1.1.md)；
2.1.2 的 1.5.14 适配与门禁改动见 [RELEASE-NOTES-2.1.2.md](RELEASE-NOTES-2.1.2.md)。

1. 同步升版本：`manifest.json` 的 `version`、`pluginmaster.json` 的 `Version` 和 ZIP 文件名。
2. 构建 Release 包，跑 `ctest`、`anomaly-plugin validate` 和 `anomaly-test-host`（见上一节）。
3. 生成 ZIP。压缩的是包目录**里面的内容**，ZIP 根部必须直接有 `manifest.json` 和 `plugin.dll`：

   ```powershell
   Compress-Archive -Path .\build\package\robineatcorn.nfs2015-chase-cam\* `
     -DestinationPath .\dist\Nfs2015ChaseCam-2.1.2.zip -Force
   ```

   WSL 里用 `./build-mingw.sh --zip`，输出同名的 `dist/Nfs2015ChaseCam-<version>.zip`；
没有 `zip` 命令时脚本会自动使用 Python `zipfile`。发布前运行
`./verify-release.sh --allow-missing-host-tools` 检查 ZIP 根目录和包内容。
4. 先上传不可变的 Release 资源，确认下载链接直接返回 ZIP 而不是网页：

   ```sh
   gh release create v2.1.2 dist/Nfs2015ChaseCam-2.1.2.zip \
     --title "NFS 2015 Chase Cam 2.1.2" \
     --notes-file RELEASE-NOTES-2.1.2.md
   ```

5. 最后更新 `pluginmaster.json` 的 `Version` 与 `DownloadLinkInstall` / `DownloadLinkUpdate`，
   提交到 `main`。先传 ZIP 再改索引，避免用户看到还不存在的下载地址。

用户添加的插件源 URL 固定为 `main` 分支的 raw 地址，升级只改 `pluginmaster.json`，不需要
让用户重新添加。本地测试插件源时可以用 `file://` 索引，但公开分发必须用 HTTPS。

## 许可

AGPL-3.0-only。相机模型移植自 NFS 2015 相机分析；原始 TypeScript 参考实现与分析报告不属于
本仓库，也不随插件包分发。
