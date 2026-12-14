# 从源码构建

[既有 Release 安装包](https://github.com/wuyaomin248-stack/BossCompanion/releases/tag/v0.1.8)为 0.1.8，仍是 4 只上限。使用本次 8 只随从和攻击优化需从当前源码构建。

## 环境与命令

Windows x64、Python 3.11+、MinGW-w64（`gcc` 已加入 PATH）和 Python 包 `pefile`。

在仓库根目录运行：

```powershell
python -m pip install pefile
python BossCompanion/build.py
```

输出：`BossCompanion/out/BossCompanion/`。只将该目录复制到宿主的 `Cabbird/plugins/`。

脚本以 `-Wall -Wextra -Werror` 严格编译，检查 x64 PE、公开导出、系统导入、无静态 TLS、本地化及版本一致性。使用固定 ImageBase 和无时间戳链接；同一源码和工具链可用于复现 DLL。当前 `main` 为 `0.1.9+local.squad.1`，与正式 Release 的 `0.1.8` 源码及 DLL 不同。

运行当前源码的离线回归：

```powershell
python BossCompanion/tests/run.py
```

该命令执行 13 组夹具（包括 23 个选敌与施法场景、死亡随从生命检查、加载中召回、八槽位停用、取消拒绝和接口缺失保护），结果写入 `BossCompanion/out/tests/result.json`。测试会调用生产代码并核对源码 SHA-256 保持不变，不连接游戏；详见[测试说明](BossCompanion/tests/README.md)。

发布构建使用 Python 3.11.9、MinGW-w64 GCC 16.2.0。本仓库带构建所需的 [Cabbird v1.5.1](https://github.com/CabbirdAP/Cabbird/tree/v1.5.1) 公开 SDK 头文件，独立构建无需游戏文件、个人配置或运行日志。`build.py` 的 `live_combat: not_verified` 表示构建脚本不执行游戏内战斗验收。
