# 限时餐厅初始工程

本次交付对应需求文档的工程起步阶段。演示房间中蓝色圆点为角色，红色格为番茄箱。按一次 W 靠近，按 E 取一份番茄，再按 E 会提示手满。WASD 或方向键每按一次走一格，R 重置。界面用系统英文文字占位，无需额外图片。当前未实现切配、装盘、多订单、倒计时和正式关卡。

## Windows 图形版

准备 Visual Studio 的 C++ 桌面开发工作负载、Windows SDK、CMake，以及带有 external 依赖的完整 Cocos2d-x 4.0 SDK。推荐使用与课程 SDK 匹配的 VS 和目标架构。以下命令示例使用 VS 2019 和 Win32，SDK 路径换成本机的目录。命令在本文件所在目录执行。

```powershell
cmake -S . -B build-game -G "Visual Studio 16 2019" -A Win32 -DCOCOS2DX_ROOT_PATH=D:/sdk/cocos2d-x-4.0
cmake --build build-game --config Debug --target TimedKitchen
Get-ChildItem build-game -Recurse -Filter TimedKitchen.exe | Select-Object -First 1 | ForEach-Object { & $_.FullName }
```

## 不依赖引擎的逻辑测试

安装 CMake、Ninja 和 C++ 编译器后执行以下命令。测试覆盖阻挡、取料距离、单件手持、沙拉匹配以及防止重复计分。

```powershell
cmake -S . -B build-check -G Ninja -DKITCHEN_BUILD_GAME=OFF
cmake --build build-check
Push-Location build-check
ctest --output-on-failure
Pop-Location
```

## 两人的下一步

| 成员 | 从哪里开始 | 第一个联调结果 |
| --- | --- | --- |
| A 厨房 | KitchenWorld 与 KitchenScene，添加生菜箱、切配和装盘 | 玩家能做出含两份切好蔬菜的 PlateData |
| B 订单 | GameSession，扩展订单卡片与交单反馈 | 出餐口调用 submitPlate，仅成功时清盘，同一盘只加一次分 |

[`include/KitchenModel.h`](include/KitchenModel.h) 是两人共享的数据约定。当前测试使用直接构造的餐盘，图形演示中尚不能制作沙拉。初始提交后分别建立 feature/kitchen 和 feature/orders-flow 分支，第一次合并时从厨房实际交一份沙拉。

## 来源及贡献记录

本起始工程由 AI 辅助生成，包含本次新增的 C++ 源文件、构建配置与逻辑测试。课程提交时保存本次对话，各成员按后续实际修改记录 Git 提交。图形占位由代码绘制。引擎使用独立安装的 Cocos2d-x，不在本工程中分发。
