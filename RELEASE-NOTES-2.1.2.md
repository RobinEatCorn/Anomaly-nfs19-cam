# NFS 2015 Chase Cam 2.1.2

适配 NTE 1.5.14 更新，并把“版本门禁”补成能看出游戏变没变。

## 这次更新

- **NTE 1.5.14（引擎文件版本 5.6.1.0）实测正常**：游戏换了新的 `HTGame.exe`，但插件依赖的
  偏移表不需要改动。相机接管、Z 键三档循环、停车环绕、漂移前轮反打都正常。
- **门禁现在看两样东西**：游戏 exe 的 PE 构建指纹（`Machine` / `TimeDateStamp` /
  `SizeOfImage` / 代码段大小，启动时从内存读一次 PE 头），加上原来的 Anomaly profile 哈希。
  - 指纹是已验证过的那个 exe → 直接放行，即使 Anomaly 的 profile 换了；
  - 指纹不认识、但 profile 哈希认识 → 也放行，但日志里打一条 WARNING，面板的
    `版本门禁` 显示 `ok-unverified`、`构建指纹` 显示 `unverified`；
  - 两边都不认识 → 仍然 fail-closed：不装相机钩子，保持游戏原相机。
  这样下次游戏更新时，门禁不会再说“一切正常”，而是直接告诉你是哪种情况。
- **新增诊断开关 `diagnosticTrace`（默认关）**：在插件的 **高级** 分组里勾上后，每 2 秒往
  `anomaly-runtime.jsonl` 打一行 `chase-diag:`，内容是版本门禁、车辆链、载具存在性、两个相机
  钩子的调用次数和写入次数。下次游戏更新后如果哪里不对，打开它跑一圈就能定位，不用再猜。

## 验证

- 构建：MinGW-w64 + Anomaly 3.1.2 SDK，`./build-mingw.sh --run-tests`，10 个验收夹具全绿。
- 游戏内：Anomaly 3.1.2 Runtime + NTE 1.5.14，门禁 `ok`、`构建指纹 verified`，相机、Z 键、
  停车环绕、前轮反打均正常。

## 升级

直接替换插件目录或在线更新即可。插件 ID、设置文件和已有的设置项都不变；新开关默认关闭，
不需要重新配置。
