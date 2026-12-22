# 限时餐厅初始工程

本文记录成员 A 的厨房操作、地图运行和表现，以及后续联调接口。演示使用代码绘制的角色、工位和食材标记，以及系统字体。当前集成版本包含两张厨房布局和四道菜；番茄泥菜谱及连击计分由成员 B 接入，搅拌台由成员 A 实现。

## Windows 图形版

准备 Visual Studio 的 C++ 桌面开发工作负载、Windows SDK、CMake，以及带有 external 依赖的完整 Cocos2d-x 4.0 SDK。以下 Release 示例使用 VS 2026、Win32。先按 README 使用 build-deps.cmd 编译 FreeType 2.13.3、libwebp 1.5.0、IJG JPEG 9f 的 /MD 库，替换依赖和 SDK 路径。

```powershell
cmake -S . -B build-game -G "Visual Studio 18 2026" -A Win32 -T host=x64 -DCMAKE_TRY_COMPILE_CONFIGURATION=Release "-DKITCHEN_MD_LIBS=D:/deps" "-DCOCOS2DX_ROOT_PATH=D:/sdk/cocos2d-x-4.0"
cmake --build build-game --config Release --target TimedKitchen -- /m:1 /nr:false
.\build-game\bin\TimedKitchen\Release\TimedKitchen.exe
```

程序以 16:9 计算初始窗口尺寸，窗口可拖动缩放；设计分辨率为 1280×720，并使用 `SHOW_ALL`。按 `Ctrl+F11` 在全屏与窗口模式间切换。

## 不依赖引擎的逻辑测试

安装 CMake、Ninja 和 C++ 编译器后执行以下命令。测试通过公开厨房接口走图、操作工位和验证出餐结果。

```powershell
cmake -S . -B build-check -G Ninja -DKITCHEN_BUILD_GAME=OFF
cmake --build build-check
Push-Location build-check
ctest --output-on-failure
Pop-Location
```

## 厨房模型与联调接口

- [KitchenModel.h](include/KitchenModel.h) 定义 `PlayerController`、`Item`、`Station` 和 `KitchenWorld`。手和工位用独占智能指针转移物品。碰撞和交互使用相同的地图数据。
- 成员 B 将 `LevelConfig` 的厨房字段转为 `KitchenConfig`，并调用 `KitchenWorld::load(config, error)`。失败时返回可读错误，原来已加载的厨房仍可使用。
- B 通过 `bindRules` 提供 `canAppend`、`identify` 和 `submit`。出餐口传递只读餐盘快照。只有回调返回 `Success` 才清空手持餐盘。离开会话时解除回调。
- B 在会话运行时更新订单，再调用 `KitchenWorld::update(dt)`。厨房先推进移动、切配和加热，再处理排队的按键事件。暂停、失焦或退出时调用 `clearInput()`。处理独立交互时也可直接调用 `handleInteract()`。
- `KitchenScene` 是独立演示入口。正式会话可以组合 `KitchenView` 和 `KitchenWorld`，并替换 [KitchenDemo.cpp](src/KitchenDemo.cpp) 中的联调地图与菜谱回调。

## 操作验收

| 用例 | 厨房侧覆盖 |
| --- | --- |
| T01–T03 | 实际走图验证斜向速度、墙角与工位阻挡、隔墙交互、手满取料、占用台面与物品归属。 |
| T04–T08、T27 | 验证切配启动、禁止提前取出、重复交互、肉 5 秒熟和再 4 秒焦、大步长、取出重置及垃圾桶清理。 |
| T09、T21 | 在两张图上走到各工位，用两种装料顺序完成沙拉，也验证煎肉和番茄肉拼盘。 |
| T17、T18、T20、T25、T28 | 验证无游戏时间时加工冻结、清除待处理输入、厨房重开、按住 E 不重复、失败回调保留餐盘。 |

自动验收入口为 `kitchen_acceptance`，代码见 [KitchenChecks.cpp](tests/KitchenChecks.cpp)。当前测试包含厨房移动/加工、搅拌台暂停与重开，以及订单会话、番茄泥菜谱、连击计分和订单超时/生成边界。CTest 中共 1 项，最终检查通过 1/1。模型自动验收不等同于完整 GUI 手动验收；第二台电脑干净构建仍待双方确认。

2026-12-07，Codex 在 Windows 上对本分支运行了 MinGW C++11 与 MSVC Win32 Release 验收，两个环境均通过。Cocos2d-x 4.0 图形版生成并启动到窗口，链接时报告 `LNK4098`。项目基线为 `0eeabf0`，本次测试对应此提交中的厨房代码。

## 来源及贡献记录

起始工程和本分支的厨房实现、构建说明、验收代码由 AI 辅助完成。课程提交时保存本次对话，各成员按实际工作记录 Git 贡献。图形由代码绘制，构建使用独立安装的 Cocos2d-x 4.0。

## 12 月 8 日厨房联调说明（成员 A）

正式场景由成员 B 维护。厨房不判断目标分、订单到期或胜负。以下调用均在交互回调返回后、主线程上执行。

| 时机 | 场景与 OrderSession 的操作 |
| --- | --- |
| 进入关卡或重开 | 清空场景按键，调用 world.load(config, error)，成功后绑定本局规则并调用 view.configure(world)。加载失败时保留旧厨房。 |
| 暂停与继续 | 两次切换都清空场景按键。暂停时 world.setPaused(true)，停止会话时钟，继续时 world.setPaused(false)，只传恢复后的游戏时间。失焦时另调 clearInput()，同时清空场景按键。 |
| 正常帧 | 先更新订单，再调用一次 world.update(dt)。订单若分段推进，厨房只在整帧末尾处理一次输入。达标后照常运行。 |
| 到时帧 | 取更新前剩余秒数作为最后步长，处理订单到期且不在终点生成订单。用 world.finish(剩余秒数) 替代该帧的 world.update，清空场景按键后记录一次结果。即使恰好按 E 也不会提交。 |
| 退出 | 在 OrderSession::stop() 中调用 world.stop() 释放回调，移除场景监听和定时器。仅 reset() 会保留本局规则，跨会话应先 stop() 再加载和绑定。 |

新增厨房侧验收见 tests/KitchenChecks.cpp 的 lifecycleChecks。两图交替 10 轮，检查切配与加热同时暂停 10 秒、焦化倒计时冻结、恢复无积压动作、失焦取消交单、最后一帧不提交、重开清空和退出解绑。以上为模型测试，不覆盖真实窗口监听。订单会话与界面流程由成员 B 维护。

## 12 月 15 日搅拌台和加分项集成记录（A+B）

- A 的 `feature/kitchen-blender` 提交 `7982a48`（搅拌台与番茄泥状态）、`14f82bb`（加工和家用厨房地图）及 `f47257f`（搅拌台验收）已通过合并提交 `1cc20a9` 合入本地 `feature/orders-flow`。这些提交已包含在后续交付历史中。
- A 负责的厨房侧提供 `State::Pureed`、`StationType::Blender`、搅拌加工状态、家用厨房工位与对应模型测试。搅拌台仅接受切好的番茄，完成后将状态置为 `Pureed`；加工时暂停冻结，重新加载关卡会清空工位。
- B 负责在 `RecipeBook` 中定义番茄泥浓汤（单份番茄泥，70 分，订单 60 秒），并将它加入家用厨房订单序列；岛屿厨房不生成该订单。原有三道菜的规则和基础分保持不变。
- B 负责的连续交付奖励在 `OrderSession` 中累计：第 3、6、9……单各奖励 20 分；错交或任意订单超时清零；暂停保留；重开/换关清零。奖励计入 `score()`，HUD 与结算均读取该总分。出餐处理先更新订单时钟，再处理厨房交互，已覆盖同帧订单超时的边界用例。
- 用户已人工检查窗口大小、全屏切换和主要界面显示。完整 GUI 流程以及另一台电脑干净构建仍应按课程验收表记录。

## 12 月 19 日交付集成记录

当前 HEAD 为 bfd619b，包含 PR #1 的外带功能。A 提供 Packing 工位及包装状态转移与拆包，B 按菜谱和包装匹配订单，错误包装可保留餐盘重试。Win32 Release 使用 /MD 依赖和 /WX 链接构建成功，程序启动正常。kitchen_acceptance 通过 1/1。人工已检查窗口、全屏及主要界面，跨电脑干净构建仍待验收。
