# NFS 2015 Chase Cam 2.1.2 发布检查

- 日期：2026-12-05（本地时区）
- 版本：2.1.2
- 宿主：Anomaly 3.1.2 Runtime，NTE 1.5.14（引擎文件版本 5.6.1.0）
- 结论：**离线门禁通过；Windows 侧 `anomaly-plugin` / `anomaly-test-host` 未在本机运行（不在 PATH），
  该项仍为 blocked；2.1.2 之前已在 1.5.14 实机验证过相机、Z 键、停车环绕、前轮反打。**

## 1. 产物

| 文件 | 大小 | SHA-256 |
|---|---:|---|
| `build.mingw/package/robineatcorn.nfs2015-chase-cam/plugin.dll` | 7,036,854 | `69cac63b2f075ded81b034300ed367455852322b38636d7a1c95aae0064db81d` |
| `dist/Nfs2015ChaseCam-2.1.2.zip` | 2,110,819 | `55cb7d33910b72c42b3e3b060fcf453b627151d06c918b95c44df5e546a997be` |

ZIP 根目录（与包目录逐字节一致）：

```text
manifest.json
plugin.dll
locales/zh-CN.json
```

## 2. 离线门禁

| 项目 | 状态 | 结果 |
|---|---|---|
| MinGW-w64 + Anomaly 3.1.2 SDK 构建 | PASS | `build.mingw` |
| `ctest` | PASS | 10/10 |
| manifest / ID / 版本 / pluginmaster | PASS | `verify-release.sh` |
| 包内容 / ZIP 根目录 / 字节一致 | PASS | `verify-release.sh` |
| ZIP manifest 版本 | PASS | `robineatcorn.nfs2015-chase-cam 2.1.2` |
| DLL 导入/导出 | PASS | 仅 `KERNEL32.dll`、`msvcrt.dll`；导出 `AnomalyPluginEntryV1` |
| 源码版本常量 | PASS | `plugin.cpp` 与 `manifest.json` 都是 `2.1.2` |
| 离线发布门禁 | PASS | `verify-release.sh --allow-missing-host-tools`，0 failed / 2 blocked |
| `anomaly-plugin validate` | BLOCKED | Windows 宿主工具不在 PATH |
| `anomaly-test-host --reload 10 --ticks 60` | BLOCKED | 同上 |

## 3. 实机矩阵（Anomaly 3.1.2 + NTE 1.5.14）

| 场景 | 状态 | 检查点 |
|---|---|---|
| 插件加载、版本门禁 | PASS | 日志 `build fingerprint: nte-win64-8664-69cc3d0c-1161a000-0b8be7bc (verified)`，门禁 `ready` |
| 相机接管 | PASS | 追车相机随车、无游戏原相机串帧 |
| Z 键三档循环 | PASS | 追车 / 第三人称 / 第一人称 |
| 停车环绕 | PASS | 进入、保持、退出正常 |
| 漂移前轮反打 | PASS | 前轮视觉反打方向与幅度正常 |
| `chase-diag` 探针（验证用） | PASS | `gate=1 chain=ready veh=1 vp_calls=6249 sv_calls=1061 applies=6238 tag_veto=0 view_active=1 guard=0/allow cut_applied=2` |
| 其余 2.1.0 矩阵（传送、拍照、过场、故障注入、帧生成） | 未重跑 | 本轮只换版本与门禁逻辑，偏移表未改；见 [RELEASE-CHECKLIST-2.1.0.md](RELEASE-CHECKLIST-2.1.0.md) |

## 4. 本轮改动范围

- 版本号：`manifest.json`、`plugin.cpp`、`pluginmaster.json`（含两条下载链接）。
- 新增设置项 `diagnosticTrace`（默认关，属于高级分组），落到配置文档的 `diagnosticTrace` 键。
- 版本门禁增加 PE 构建指纹见证，状态新增 `ok-unverified`；诊断面板新增一行 `构建指纹`。
- **没有新增任何偏移常量、pattern 或游戏内采样数据**；相机行为不变。

## 5. 发布步骤

1. 提交并推送分支，打 tag `v2.1.2`，上传 `dist/Nfs2015ChaseCam-2.1.2.zip`。
2. Release 说明使用 `RELEASE-NOTES-2.1.2.md`。
3. 确认 `pluginmaster.json` 的 `Version` 与两条下载链接都指向 v2.1.2，再合并到 `main`。
4. Windows 侧补跑 `anomaly-plugin validate` 与 `anomaly-test-host` 后再对外宣布。

## 6. 回滚

- 关闭游戏和 Anomaly；
- 删除或改名 `Anomaly/plugins/robineatcorn.nfs2015-chase-cam`，装回 2.1.1；
- 设置文件不需要回滚（新键在旧版本里会被忽略）；
- 不要通过放宽门禁来绕过问题。
