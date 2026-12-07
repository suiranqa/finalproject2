# finalproject2 · 限时餐厅

限时餐厅的 C++ 初始工程。Windows 演示包含可移动角色、障碍和番茄箱。独立的厨房模型还实现了一份沙拉订单的校验与计分。

## 工程目录

- `src/` 包含游戏入口、场景和厨房模型的实现。
- `include/` 包含厨房模型和场景头文件。
- `tests/` 包含独立的厨房与订单规则测试。
- [DEVELOPMENT.md](DEVELOPMENT.md) 记录协作分工、接口和后续开发计划。

## 构建并验证逻辑

在仓库根目录执行。需要 CMake 3.16 或更新版本、Ninja 和支持 C++11 的编译器。

```powershell
cmake -S . -B build-check -G Ninja -DKITCHEN_BUILD_GAME=OFF
cmake --build build-check
Push-Location build-check
ctest --output-on-failure
Pop-Location
```

`starter_rules` 检查墙体阻挡、取料距离、单件手持、沙拉匹配和重复计分。

## 构建 Windows 图形演示

需要 Visual Studio 的 C++ 桌面开发工作负载、Windows SDK 和包含 `external/` 依赖的 [Cocos2d-x 4.0 SDK](https://www.cocos.com/en/cocos2dx-download)。下面使用 VS 2026 和 Win32，需要支持该生成器的 CMake（4.2 或更新版本）。请将 SDK 路径换成本机目录。VS 2019 配置见 [DEVELOPMENT.md](DEVELOPMENT.md)。

```powershell
cmake -S . -B build-game -G "Visual Studio 18 2026" -A Win32 -T host=x64 -DCMAKE_TRY_COMPILE_CONFIGURATION=Release "-DCOCOS2DX_ROOT_PATH=D:/sdk/cocos2d-x-4.0"
cmake --build build-game --config Release --target TimedKitchen -- /m:1 /nr:false
.\build-game\bin\TimedKitchen\Release\TimedKitchen.exe
```

WASD 或方向键每次移动一格，E 和面前的番茄箱交互，R 重置。启动后按 W 靠近番茄箱，按 E 取番茄，再按 E 可看到手已满的提示。
