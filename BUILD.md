# 从源码构建

普通使用下载 [Release 安装包](https://github.com/wuyaomin248-stack/BossCompanion/releases/tag/v0.1.8)，无需编译。

## 环境与命令

Windows x64、Python 3.11+、MinGW-w64（`gcc` 已加入 PATH）和 Python 包 `pefile`。

在仓库根目录运行：

```powershell
python -m pip install pefile
python BossCompanion/build.py
```

输出：`BossCompanion/out/BossCompanion/`。只将该目录复制到宿主的 `Cabbird/plugins/`。

脚本以 `-Wall -Wextra -Werror` 严格编译，检查 x64 PE、公开导出、系统导入、无静态 TLS、本地化及版本一致性。使用固定 ImageBase 和无时间戳链接；同工具链应生成与 Release 相同的 DLL。

发布构建使用 Python 3.11.9、MinGW-w64 GCC 16.2.0。本仓库带构建所需的 [Cabbird v1.2.0](https://github.com/CabbirdAP/Cabbird/tree/v1.2.0) 公开 SDK 头文件，独立构建无需游戏文件、个人配置或运行日志。`build.py` 的 `live_combat: not_verified` 表示构建脚本不执行游戏内战斗验收。
