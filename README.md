# 蓝色星原 · Boss 随从

记录附近世界 Boss，支持批量召唤、自动选敌与全部召回。

**当前源码 0.1.8+local.stability.2 · 实验版 · Windows x64 · Cabbird 1.2.0**

正式安装包仍为 **0.1.8**；下方下载链接不含本次源码稳定性修订。使用修订版请按[构建方法](BUILD.md)从当前源码构建。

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

## 当前源码稳定性修订

`0.1.8+local.stability.2` 在 0.1.8 基础上包含以下修复：

- 脱战后可再次请求进入战斗，请求间隔至少 1 秒；超时报告错误并保留随从，继续允许召回
- 扫描失败原因立即显示，后续成功扫描清除旧错误
- 恢复敌人原仇恨目标时，保留仍有效的负数实体 ID；仅 0 视为无效
- 已完成原生初始化的随从死亡后，先处理召回及移除确认，再检查战斗就绪，避免死亡实体长期占用槽位
- 保留数量、倍率、仇恨设置和 Boss 记录格式；原生初始化未完成或生命读取失败时不误删随从

已收录 [12 组离线生产代码回归](BossCompanion/tests/README.md)，其中生命检查覆盖 5 个场景。上述修订的当前客户端实机效果仍待单独验证；副本召唤、伤害、波次推进与通关结算均未验收。

## 0.1.8 更新

- 每次可召唤 1–4 只，分别显示实体、等级、生命和目标
- 增加攻击属性倍率、优先吸引敌人及设置保存
- 保留 Boss 记录跨重启恢复、本地主控、原生技能选择和全部召回
- 保留空目标、成长表等级、异步初始化与实体归属检查

## 源码与验证

[构建方法](BUILD.md) · [文件校验值](https://github.com/wuyaomin248-stack/BossCompanion/releases/download/v0.1.8/SHA256SUMS.txt)

本项目通过 Cabbird 公开 C ABI 绑定游戏运行时元数据。构建检查与离线回归分别验证编译、PE/导入、本地化、初始化、选敌、成长等级、倍率和仇恨恢复；游戏内完整技能、实际单次伤害和长期稳定性仍需单独验证。

通过 [Cabbird 主仓库](https://github.com/CabbirdAP/Cabbird)的公开 C ABI 实现，构建用 [v1.2.0 SDK](https://github.com/CabbirdAP/Cabbird/tree/v1.2.0)；详见 [来源说明](NOTICE.md)。

采用 [AGPL-3.0-only](LICENSE)，SDK 保留原许可；游戏名称、商标、画面及数据等权利归各自权利人所有。

## 免责声明

非官方实验 Mod，与游戏开发商、发行商及运营方无隶属、合作、授权或背书关系。插件会与游戏进程交互，可能因游戏更新或冲突失效、崩溃、造成数据损失或账号处罚；使用者应遵守游戏协议和适用法律，自行决定是否使用。

内容按“现状”提供，不作担保；保证排除与责任范围以适用法律及已有许可为准，不排除法定责任，也不增加与许可证冲突的限制。不保证功能、实际伤害或长期稳定性。权利问题可通过[本仓库 Issue](https://github.com/wuyaomin248-stack/BossCompanion/issues)联系。

[阅读完整免责声明](DISCLAIMER.md)
