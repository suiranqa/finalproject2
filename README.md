# finalproject2 · 限时餐厅

本项目是 C++ / Cocos2d-x 单人厨房游戏原型。当前版本已把厨房操作与 B 侧订单会话接通：玩家制作当前订单中的菜品并交单，获得分数；订单和关卡均有倒计时。项目包含两张厨房布局和三道菜。

当前流程为主菜单 → 关卡选择 → 游戏 → 结算。游戏 HUD 显示关卡计时、当前/目标分和最多三张动态订单卡片（菜品、食材与加工要求、独立倒计时及奖励）；暂停菜单支持继续、重开和返回选关，结算页显示分数、目标和订单统计。厨房地图使用暖色地面和颜色区分的工位显示。界面使用 Cocos2d-x 系统字体接口指定“Microsoft YaHei”，没有绑定本机字体文件的绝对路径。

## 工程目录

- `src/`：游戏入口、场景、厨房模型、订单和会话实现。
- `include/`：厨房、场景和订单系统接口。
- `tests/`：厨房模型自动验收。
- [DEVELOPMENT.md](DEVELOPMENT.md)：成员 A 的厨房接口、生命周期与厨房测试说明。
- [B_DEVELOPMENT.md](B_DEVELOPMENT.md)：成员 B 的进度、验证结果和待办事项。

## 构建并运行逻辑验收

需要 CMake、Ninja 和支持 C++11 的编译器。在仓库根目录运行：

```powershell
cmake -S . -B build-check -G Ninja -DKITCHEN_BUILD_GAME=OFF
cmake --build build-check
ctest --test-dir build-check --output-on-failure
```

当前 CTest 只有 `kitchen_acceptance`，覆盖厨房移动、工位加工、暂停、最后一帧输入和重开等模型行为。它没有直接覆盖 `OrderSession` 的订单计时、计分与关卡结算；这些仍需专项测试和实机验证。

## 构建 Windows 图形游戏

需要 Visual Studio C++ 桌面开发工作负载、Windows SDK、CMake 4.2 或更新版本，以及包含 `external/` 依赖的 Cocos2d-x 4.0 SDK。下面以 VS 2026、Win32 为例；请把 SDK 路径改为本机位置：

```powershell
cmake -S . -B build-game -G "Visual Studio 18 2026" -A Win32 -T host=x64 -DCMAKE_TRY_COMPILE_CONFIGURATION=Release "-DCOCOS2DX_ROOT_PATH=D:/sdk/cocos2d-x-4.0"
cmake --build build-game --config Release --target TimedKitchen -- /m:1 /nr:false
.\build-game\bin\TimedKitchen\Release\TimedKitchen.exe
```

## 游戏操作

- **WASD / 方向键**：移动。
- **E**：操作当前描边工位；每次交互轻按一次。
- **Esc / 右上角 Pause 按钮**：暂停或继续。
- **R**：重开当前厨房。

启动后选择 Home Kitchen 或 Island Kitchen。空手在装盘台按 E 生成空盘，空盘留在台面。把番茄或生菜放到切配台，按 E 启动并等待切好，再带到装盘台按 E 加入台上的餐盘；两种食材都放入后，空手按 E 取盘，拿到出餐口按 E 交单。未切食材不能直接加入盘中。目标分达成后本局仍继续，关卡时间结束才显示结算结果。
