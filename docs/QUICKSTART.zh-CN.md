# Boss 随从使用说明

**正式安装包 0.1.8 · 当前源码 0.1.8+local.preload.1 · Cabbird 1.2.0 · Windows x64**

下方安装包为既有正式版。本次仅更新源码，稳定性修订需[自行构建](../BUILD.md)。

[下载安装包](https://github.com/wuyaomin248-stack/BossCompanion/releases/download/v0.1.8/BossCompanion-0.1.8.zip) · [免责声明](../DISCLAIMER.md)

## 1. 安装

退出游戏，将安装包中的整个 `BossCompanion` 文件夹放入 `Cabbird/plugins/`。缺少宿主时，先安装 [Cabbird 1.2.0](https://github.com/CabbirdAP/Cabbird/releases/tag/v1.2.0)。

装好后的目录：

```text
Cabbird/
└─ plugins/
   └─ BossCompanion/
      ├─ manifest.json
      ├─ plugin.dll
      └─ locales/
         └─ zh-CN.json
```

更新时替换插件文件夹；保留并备份 `Cabbird/config/plugins/local.boss-companion/`，已有 Boss 记录和设置在这里。

## 2. 启用

用 Cabbird 启动游戏，进入大世界。按 **Insert → 插件 → 已安装**，找到 **“Boss 随从 · 实验版”**，启用并打开窗口。

## 3. 读取与召唤

1. 首次靠近已加载的世界 Boss，点 **“读取附近 Boss”**。
2. 确认列表出现 Boss 名字；记录会自动保存，下次无需重复读取。
3. 先把 **“每次召唤数量”设为 1**，点 **“随机召唤已记录 Boss”** 或指定名字的召唤按钮。
4. 等初始化完成，靠近存活敌人，观察面板的生命与攻击目标。
5. 结束时点 **“全部召回 / 取消召唤”**；等召回完成后再关闭插件或更新。

每次可选 1–4 只，同时最多 4 只。攻击倍率默认 10，范围 1–100，作用于攻击属性；最终伤害还受技能和目标属性影响。敌人优先攻击随从的选项默认开启。

## 常见问题

| 现象 | 处理 |
| --- | --- |
| 插件列表找不到 | 检查目录层级，确认 `plugin.dll` 与 `manifest.json` 同层，重开游戏 |
| Boss 列表为空 | 进入大世界，靠近已经加载的世界 Boss，再点读取 |
| 一直显示初始化或出现错误 | 先点全部召回，等清理完成；保留错误文字与 Cabbird 运行日志排查 |
| 启用失败，日志含 `quarantined` | 旧版停止失败后被宿主隔离；从当前源码构建修订包、替换插件后完整退出并重启游戏 |
| 提示最多 4 个随从 | 全部召回，或减少每次数量 |
| 不攻击 | 靠近存活敌人，查看目标是否为 0；部分 Boss 或阶段技能仍需适配 |
| 保存失败 | 检查配置目录写入权限，勿删除原文件；插件会保留内存记录并重试 |

当前测试环境为 **WeGame**；其他客户端需自行适配。完整阶段技能、实际单次伤害与多只持续战斗尚需进一步实机验证。

[返回首页](../README.md)
