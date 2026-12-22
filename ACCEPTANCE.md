# 限时餐厅 · 选题二验收记录

2026-12-19 | 当前 HEAD 为 bfd619b，与本地记录的 origin/main 一致。老师按功能和工程要求列项，未提供逐条分值。

## 五项基础功能

| 项目 | 核验结果 | 复现方法 |
| --- | --- | --- |
| 角色交互 | 模型通过。岛屿各工位可以走到并面向，实机可见占用和交互提示 | WASD 移动，撞墙和工位应停止，持物再取料不覆盖手中物 |
| 食材与工位 | 模型通过。番茄、生菜、牛肉，切配、加热、装盘、搅拌、取料、出餐、丢弃 | 牛肉加热 5 秒后熟，再等 4 秒焦糊，取走丢弃。观察进度和清理 |
| 菜谱与装盘 | 四道菜识别通过，实机可见订单步骤 | 双蔬切碎做沙拉，整肉加热做牛排，切肉再加热配切番茄做拼盘，切番茄再搅拌做浓汤 |
| 订单与分数 | 模型通过，实机见三单和独立倒计时 | 同菜按包装和先后匹配。错单、焦糊、过期不给分。到目标后继续，时间耗尽才结算 |
| 关卡流程 | 两关逻辑、暂停冻结、重开、最后一帧及达标判定通过。实机检查菜单、选关、岛屿开局与暂停 | 家用 180 秒目标 240，岛屿 210 秒目标 330。完整通关、结算返回及另一台电脑启动仍待逐项确认 |

## 加分项与演示

- 功能扩展。家用厨房开局做番茄泥浓汤，得 70 分。连续正确交付第 3、6 单各加 20 分，错单或过期断连。岛屿开局先尝试直接交外带沙拉，再打包交付，验证只得一次 60 分。未实现双人、动态工位及关卡编辑器。
- 代码质量。README 中的 CTest 包含一个测试入口和 12 组场景。新增 takeawayFlow 覆盖打包、拆包、暂停、错交、混合订单、超时和缺工位。极小出单间隔可能导致循环无法推进，已拒绝此类配置。测试中的步行辅助直接驱动厨房模型，不能据此判断真实通关难度。
- 协作与工程。保留双方远端提交历史。用真实订单分支应用增量补丁，禁止以本地快照提交替代队友历史。交付版本已通过 PR #1 合入 main。逻辑使用 MinGW GCC 15.2、CMake 4.2、Ninja。图形版使用 MSVC x86、既有 Cocos2d-x 4.0 编译库和配套 DLL。游戏和三项冲突依赖已用 MSVC /MD 重编，复用既有 /MD 引擎。使用 link /WX 链接成功，LNK4098 已消失，MSVC 版测试通过。
- 体验与平台。仅验证 Windows。实机核对第三张卡与暂停按钮无重叠，工位状态使用浅底深字。倒计时向上取整，过期有提示，打包状态跟随物品。

## 对象协作与 C++ 特性

KitchenWorld 处理移动与目标选择。Station 的子类通过虚函数执行不同交互，打包台只切换完整菜品的包装状态。RecipeBook 识别菜品，OrderManager 管理订单寿命与匹配，OrderSession 处理计分和暂停，KitchenScene 汇总状态交给 KitchenView 绘制。

1. STL vector 保存按生成顺序排列的活动订单，便于顺序匹配。
2. 迭代器接收 erase 返回值，连续过期时不会漏删下一单。
3. 继承和多态使打包台复用工位接口，移动和碰撞规则无需分支。
4. unique_ptr 转移物品所有权，避免手上和工位同时持有同一件物品。KitchenRules 通过函数对象连接菜谱与工位，测试可注入替代规则。

## 来源及提交核对

采用 Cocos2d-x 4.0（https://github.com/cocos2d/cocos2d-x，MIT）渲染和接收输入。SDK 独立于团队源码，运行包附 SDK 的 licenses 目录。交付前核对每项随附 DLL 的授权及运行环境。

本轮 AI 辅助涉及 include/KitchenModel.h、include/OrderSystem.h、src/KitchenStations.cpp、src/OrderSystem.cpp、src/KitchenScene.cpp、src/KitchenView.cpp、tests/KitchenChecks.cpp、CMakeLists.txt、build-deps.cmd、README.md 和本文件。内容包括外带规则、界面反馈、边界修复和验收。老师要求一并提交相关 AI 对话原始记录，本说明不能替代对话。两位成员需补齐此前各自使用 AI 的记录与对应模块，并能解释实现。

## 本机最终构建与验证

- FreeType 2.13.3、libwebp 1.5.0、IJG JPEG 9f 来自 README 所列官方源码，使用 `build-deps.cmd` 在 VS x64_x86 环境编译为 /MD。`KITCHEN_MD_LIBS` 指向独立依赖目录。
- TimedKitchen Release 构建成功并启动到窗口。新程序位于 `build-game/bin/TimedKitchen/Release/TimedKitchen.exe`，旧 exe 不代表本次构建。
- kitchen_checks 通过，CTest kitchen_acceptance 通过 1/1，git diff --check 通过。用户报告手动测试暂未发现问题，已确认窗口、全屏和主要界面。完整游玩逐项记录及跨电脑验收仍待完成。
