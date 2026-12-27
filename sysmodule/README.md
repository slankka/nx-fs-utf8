# nx-fs-utf8 Sysmodule v0.1.0（实验版）

此前版本已有实机测试；**23.6.0 适配仍需实机验证开机和实际读写**。
建议先在备份好的 emuMMC 和测试卡上验证。模块在 Atmosphère boot2 阶段运行一次，退出后补丁
保留到重启。无需定制版 Hekate 或 Fusee。当前没有常驻 IPC 服务或 .ovl 菜单。

## 安装与切换

1. 只保留一种 UTF-8 补丁。移除当前 Hekate 启动项中的相关 `fsoverlay=` 行，
   或将原有 `fs_codecvt_dual_unpacked.kip` 移出 `atmosphere/fs_overlays/`。
   也要停用 fs-codepage 的自启，移走其 `4200000066736370/flags/boot2.flag`。
   即使其 INI 已关闭，只要该文件存在，本模块就会跳过。
2. 解压 ZIP 中的 `atmosphere` 目录到 SD 卡根目录，保留目录结构。
   模块目录为 `atmosphere/contents/4200000046555438/`，
   其中有 `exefs.nsp`、`toolbox.json`、`flags/boot2.flag`。
3. 完整重启，检查 `/config/nx-fs-utf8/status.ini`。不要在游戏运行中手动启动。
   若没有本次启动的日志，请检查自启文件、SD 卡可写性及 Atmosphère 配置。
4. 在测试卡上使用项目的 sdmc2.nro 验证读写和两级枚举。它会覆盖
   `sdmc:/ROM/中文目录/往返测试.txt`。另测重命名和删除，并用电脑复核文件名。
   旧 KIP 的实机测试结果不适用于本版本。

停用时移走本模块的 `flags/boot2.flag`，或创建空文件
`/config/nx-fs-utf8/disable.flag`，然后重启。如果启动异常，关机后用电脑
移出整个 `4200000046555438` 目录。切勿热切换文件名补丁。

## 固件范围

下列版本各有两份独立的 FS 校验配置。版本号和所有校验区域必须同时匹配。
其他版本会跳过。文件名支持限于 Unicode BMP，传统短名可能有损。

| HOS | FAT-only 驱动 | FAT32 + exFAT 驱动 |
|---|---|---|
| 19.0.1、20.2.0、20.5.0、21.2.0 | 离线通过 | 离线通过 |
| 22.0.0、22.5.0、23.0.1、23.5.0 | 离线通过 | 离线通过 |
| 23.6.0 | 离线通过，待实机验证 | 离线通过，待实机验证 |

`-fat` 表示固件仅包含 FAT 驱动，不能用它挂载 exFAT 卡。
`-ex` 表示固件含 exFAT 和 FAT32 驱动。模块自动识别驱动，不需要按 SD 卡
格式切换安装包。此模块不安装或升级文件系统驱动。

## 启动诊断

日志是最近一次执行的记录。停用自启后文件可能保留，不能用于实时能力查询。

| status | 含义 |
|---|---|
| applied_verified | 所有写入均已回读一致。文件功能仍需实测 |
| unsupported_version | 缺少此 HOS 的校验配置，或无法取得版本 |
| unknown_or_modified_fs / multiple_matches | 原始区域校验不符、已有其他补丁、读取失败或匹配不唯一，未写入 |
| disabled_or_sd_error / fs_codepage_flag_or_sd_error | 发现停用标记、冲突标记或无法确认文件不存在 |
| initial_process_range_failed / attach_failed / fs_busy / preflight_failed | 无法确认目标、线程占用或复核失败，未写入 |
| failed_rolled_back | 写入或回读异常，已核对恢复结果 |
| rollback_failed / checking | 无法确认最终状态。停止文件操作，禁用模块并重启 |

模块只在预先审核的区域写入。它检查目标线程当前 PC、LR，记录原始字节，
执行写入并逐段回读。写入失败后逆序恢复。线程检查不覆盖整个调用栈，
恢复也无法防止掉电、进程崩溃或之后运行的其他补丁。请勿叠加。

## 构建与复测

使用 devkitPro、devkitA64、libnx、switch-tools 及 Python 3.9+。
在设好 DEVKITPRO 的环境中从仓库根目录运行 `make sysmodule` 或
`python3 sysmodule/build.py`。产物为 `sysmodule/dist/nx-fs-utf8-sysmodule.zip`。
构建无需固件。原有 `make` 仍构建 KIP。

`layout.py` 按固件版本组织代码区域，`checksums.json` 保存原始区域 CRC32。
链接时检查区域容量、重定位类型及区间。版本校验只用于兼容性检查。
以下命令在 sysmodule 目录执行。ARM64 测试另需 Python unicorn 2，
主机回滚测试需要本机 C++17 编译器和本地合法取得的 FS 样本。

```sh
python3 test_codec.py
python3 verify.py 19.0.1-fat /path/to/FAT/FS.kip1 --fixture
python3 verify.py 19.0.1-ex /path/to/exFAT/FS.kip1 --fixture
c++ -std=c++17 -O2 -Ibuild test_plan.cpp -o build/test_plan
./build/test_plan
```

主机测试只运行已提供的样本。固件和生成的中间文件只放在被忽略的
`build/` 下，不应提交或打包。
