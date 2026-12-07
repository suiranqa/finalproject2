# finalproject2 · 限时餐厅

限时餐厅的 C++ 厨房演示。可以在两种布局中移动、取料、切配、加热、装盘和出餐。演示使用本地联调规则识别三道菜。厨房模型支持接入成员 B 的菜谱、订单和会话。

## 工程目录

- `src/` 包含游戏入口、场景和厨房模型的实现。
- `include/` 包含厨房模型和场景头文件。
- `tests/` 包含独立的厨房验收测试。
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

`kitchen_acceptance` 检查两种布局的工位可达性、移动与碰撞、物品转移、加工时间边界、三道菜闭环和交单回调。

## 构建 Windows 图形演示

需要 Visual Studio 的 C++ 桌面开发工作负载、Windows SDK 和包含 `external/` 依赖的 [Cocos2d-x 4.0 SDK](https://www.cocos.com/en/cocos2dx-download)。下面使用 VS 2026 和 Win32，需要支持该生成器的 CMake（4.2 或更新版本）。请将 SDK 路径换成本机目录。VS 2019 配置见 [DEVELOPMENT.md](DEVELOPMENT.md)。

```powershell
cmake -S . -B build-game -G "Visual Studio 18 2026" -A Win32 -T host=x64 -DCMAKE_TRY_COMPILE_CONFIGURATION=Release "-DCOCOS2DX_ROOT_PATH=D:/sdk/cocos2d-x-4.0"
cmake --build build-game --config Release --target TimedKitchen -- /m:1 /nr:false
.\build-game\bin\TimedKitchen\Release\TimedKitchen.exe
```

按住 WASD 或方向键移动，按 E 操作有描边的工位。Esc 暂停或继续，R 重开当前厨房，1 和 2 切换布局。工位名称、手持物和加工状态显示在界面上。

制作沙拉时，先在装盘台按 E 生成空盘。取一份番茄，在切配台按 E 放入，再按 E 启动切配。切好后按 E 取出，带到装盘台加料。生菜重复同样步骤。最后空手取走沙拉，带到出餐口按 E。
