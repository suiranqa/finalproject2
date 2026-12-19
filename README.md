# finalproject2 · 限时餐厅

本项目是 C++ / Cocos2d-x 单人厨房游戏原型。厨房操作与订单会话已接通：玩家按订单加工食材并交单，获得基础分和连续出餐奖励。项目包含两张厨房布局和四道菜；家用厨房另有搅拌台，可将切好的番茄加工成番茄泥。

当前流程为主菜单 → 关卡选择 → 游戏 → 结算。HUD 显示关卡计时、当前/目标分和最多三张动态订单卡片（菜品、食材与加工要求、独立倒计时及奖励）。每连续正确交付 3 单额外加 20 分，奖励计入总分并显示短暂提示；错交或任一订单超时后连击清零。暂停菜单支持继续、重开和返回选关，结算页显示最终分数和订单统计。厨房地图使用暖色地面和颜色区分的工位显示。界面使用 Cocos2d-x 系统字体接口指定“Microsoft YaHei”，没有绑定本机字体文件的绝对路径。

## 工程目录

- `src/`：游戏入口、场景、厨房模型、订单和会话实现。
- `include/`：厨房、场景和订单系统接口。
- `tests/`：厨房、订单、番茄泥和连击模型自动验收。
- [DEVELOPMENT.md](DEVELOPMENT.md)：成员 A 的厨房接口、生命周期与厨房测试说明。
- [B_DEVELOPMENT.md](B_DEVELOPMENT.md)：成员 B 的进度、验证结果和待办事项。

## 构建并运行逻辑验收

需要 CMake、Ninja 和支持 C++14 的编译器。在仓库根目录运行：

```powershell
cmake -S . -B build-check -G Ninja -DKITCHEN_BUILD_GAME=OFF
cmake --build build-check
ctest --test-dir build-check --output-on-failure
```

当前 CTest 包含 `kitchen_acceptance`（1 项），其中覆盖厨房移动与加工、搅拌台暂停和重开、菜谱匹配、订单超时与生成边界、订单会话计分、连击奖励与重置，以及超时和交单同帧时的处理顺序。自动测试不替代完整图形流程的人工验收。

## 构建 Windows 图形游戏

需要 Visual Studio C++ 桌面开发工作负载、Windows SDK、CMake 4.2 或更新版本，以及包含 `external/` 依赖的 Cocos2d-x 4.0 SDK。

Release 统一使用 Win32 /MD。将以下原始压缩包解压到同一个独立目录（示例 D:/deps），保留顶层目录名。勿放入游戏仓库。使用 VS 开发者命令提示符（x64_x86）在该依赖目录执行游戏仓库中的 build-deps.cmd，成功后该目录应有 freetype.lib、libjpeg.lib、libwebp.lib。切换版本时使用干净目录。CMake 会替换 SDK 中的三个导入库，Release 链接警告视为错误。

- [FreeType 2.13.3](https://github.com/freetype/freetype/archive/refs/tags/VER-2-13-3.zip) 用于字体，采用 FreeType License。
- [libwebp 1.5.0](https://github.com/webmproject/libwebp/archive/refs/tags/v1.5.0.zip) 用于 WebP，采用 BSD 许可。
- [IJG JPEG 9f](https://www.ijg.org/files/jpegsr9f.zip) 用于 JPEG，采用 IJG 许可。This software is based in part on the work of the Independent JPEG Group.

运行包附带 licenses 目录。保留其中的第三方声明。

下面以 VS 2026、Win32 为例，请替换本机 SDK 和依赖目录。

```powershell
cmake -S . -B build-game -G "Visual Studio 18 2026" -A Win32 -T host=x64 "-DKITCHEN_MD_LIBS=D:/deps" -DCMAKE_TRY_COMPILE_CONFIGURATION=Release "-DCOCOS2DX_ROOT_PATH=D:/sdk/cocos2d-x-4.0"
cmake --build build-game --config Release --target TimedKitchen -- /m:1 /nr:false
.\build-game\bin\TimedKitchen\Release\TimedKitchen.exe
```

程序按主显示器模式以 16:9 计算初始窗口尺寸，窗口可拖动缩放；设计分辨率为 1280×720，使用 `SHOW_ALL` 适配。按 `Ctrl+F11` 在全屏和窗口模式间切换。构建输出目录内需要的 DLL 与程序一起提供；直接从上面的 Release 输出目录运行 exe。

## 游戏操作

- **WASD / 方向键**：移动。
- **E**：操作当前描边工位；每次交互轻按一次。
- **Esc / 右上角 Pause 按钮**：暂停或继续。
- **R**：重开当前厨房。
- **Ctrl+F11**：切换全屏 / 窗口模式。

启动后可选择家用厨房或岛屿厨房。两关均提供原有三道菜；番茄泥浓汤只在有搅拌台的家用厨房出现，配方为一份番茄泥，基础分 70，订单时限 60 秒。制作时先把番茄放到切配台并按 E 加工，再把切好的番茄放入搅拌台，按 E 开始搅拌，完成后再按 E 取出番茄泥；空手在装盘台按 E 生成空盘，拿着加工好的番茄到装盘台按 E 装盘，最后拿到出餐口按 E 交单。生番茄不能直接放入搅拌台，未加工食材不能直接加入餐盘。目标分达成后本局仍继续，关卡时间结束才显示结算结果。

## 外带订单与验收

岛屿厨房开局有外带沙拉。先空手在装盘台按 E 生成餐盘，分别切好番茄和生菜并加入餐盘。拿起成品，到出餐口左侧的紫色打包台按 E，再到出餐口按 E。打包台再次按 E 可拆包。堂食交裸盘，外带交打包盒。同菜同包装按生成顺序交付，每次仅消除最早的一单。包装错误会中断连击，保留餐盘和订单，允许修正后再交。外带沿用原菜分值和时间。

详见 [验收与答辩说明](ACCEPTANCE.md)。Windows 试玩包解压后运行 TimedKitchen.exe，保留同目录 DLL。
