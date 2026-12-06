# 蓝色星原 · Boss 随从

读取附近世界 Boss，保存记录后召唤为随从，支持自动选敌、技能、批量召唤和全部召回。

**0.1.8 · 实验版 · Windows x64 · Cabbird 1.2.0**

当前测试环境为 **WeGame 客户端**，其他客户端需自行适配。实际单次伤害、全部 Boss 的阶段技能及多只持续战斗仍待进一步实机验证。

**[下载安装包](https://github.com/wuyaomin248-stack/BossCompanion/releases/download/v0.1.8/BossCompanion-0.1.8.zip)** · **[使用说明](docs/QUICKSTART.zh-CN.md)** · [免责声明](DISCLAIMER.md) · [全部版本](https://github.com/wuyaomin248-stack/BossCompanion/releases)

## 使用步骤

1. **退出游戏**，解压安装包，把整个 `BossCompanion` 文件夹放到 `Cabbird/plugins/`。
2. 用 **Cabbird 1.2.0** 启动游戏，进入大世界，按 **Insert → 插件 → 已安装 → Boss 随从 · 实验版**，启用并打开窗口。
3. 首次靠近一个已加载的世界 Boss，点 **“读取附近 Boss”**，确认列表出现名字。
4. 设置每次数量，点 **“随机召唤已记录 Boss”**，或列表中的 **“召唤 ××”**。
5. 靠近存活敌人后随从会尝试自动战斗；结束时点 **“全部召回 / 取消召唤”**，等召回完成后再停用。

普通用户下载 **BossCompanion-0.1.8.zip**；`source.zip` 和 GitHub 的 `Source code` 是源码。安装后应直接有 `Cabbird/plugins/BossCompanion/plugin.dll`，不要多套一层文件夹。

## 面板设置

| 设置 | 用法 |
| --- | --- |
| 每次召唤数量 | 1–4，默认 1；同时最多存在 4 个随从 |
| 召唤物攻击倍率 | 1–100，默认 10；调整攻击属性，不代表最终伤害按同倍数增加 |
| 敌人优先攻击召唤 Boss | 默认开启；尝试让附近敌人优先攻击存活随从 |
| 全部召回 / 取消召唤 | 召回所有随从，也可取消正在加载的召唤 |

首次先用 **1 只**确认加载与召回。Boss 记录和面板设置自动保存，之后可从已保存记录召唤。升级前备份 `Cabbird/config/plugins/local.boss-companion/`；本发布包不带个人记录或配置。

## 0.1.8 更新

- 每次可召唤 1–4 只，分别显示实体、等级、生命和目标
- 增加攻击属性倍率、优先吸引敌人及设置保存
- 保留 Boss 记录跨重启恢复、本地主控、原生技能选择和全部召回
- 保留空目标、成长表等级、异步初始化与实体归属检查

## 源码与验证

[构建方法](BUILD.md) · [文件校验值](https://github.com/wuyaomin248-stack/BossCompanion/releases/download/v0.1.8/SHA256SUMS.txt)

本项目通过 Cabbird 公开 C ABI 绑定游戏运行时元数据。构建检查与离线回归分别验证编译、PE/导入、本地化、初始化、选敌、成长等级、倍率和仇恨恢复；游戏内完整技能、实际单次伤害和长期稳定性仍需单独验证。

采用 [AGPL-3.0-only](LICENSE)，公开 SDK 来自 [Cabbird v1.2.0](https://github.com/CabbirdAP/Cabbird/tree/v1.2.0)，见 [来源说明](NOTICE.md)。

## 免责声明

本项目为非官方实验 Mod，与游戏开发商、发行商及运营方无关联。软件按“现状”提供；游戏更新、插件冲突可能导致失效、崩溃、数据损失，使用 Mod 可能带来账号处罚。使用者应自行了解游戏协议和适用法律，自行决定是否使用；责任范围以适用法律和许可证为准。

[阅读完整免责声明](DISCLAIMER.md)
