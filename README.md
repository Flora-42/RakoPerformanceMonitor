# Rako’s Performance Monitor

[下载最新版 / Latest release](https://github.com/Flora-42/RakoPerformanceMonitor/releases/latest) · [反馈问题 / Report a bug](https://github.com/Flora-42/RakoPerformanceMonitor/issues)

Windows x64 原生桌面硬件监控。支持简体中文和英文，离线运行，提供安装版和免安装便携版。

A lightweight native performance overlay for Windows x64. Keep hardware metrics and game frame times on a second display while you play. Choose the installer or extract the portable ZIP and run `RakoPerformanceMonitor.exe`. Right-click the tray icon and choose **语言 / Language → English**.

In **General**, enable **Show local time** and choose a 12- or 24-hour clock with optional seconds. To move the overlay, turn off **Click-through** before enabling **Allow dragging**. **Always on top** restores the overlay when another pinned window covers it. Use borderless mode or a second display for games that take exclusive control of the screen.

## 安装版

双击 `RakoPerformanceMonitor-Setup-1.2.0-x64.exe`，选择安装向导语言并按提示操作。当前用户安装路径为 `%LOCALAPPDATA%\Programs\RakoPerformanceMonitor`。创建开始菜单快捷方式，桌面快捷方式可选。安装不启用开机自启动。安装向导语言和程序显示语言分别设置。安装包没有商业数字签名。

使用便携版的用户可先在「性能与配置」导出全部方案，从托盘退出便携版，再在安装版中导入。两个版本共用单实例限制，默认分别保存配置。若此前为便携版启用了登录启动，请先在便携版取消，再按需从安装版启用。

卸载前请从托盘退出程序，在 Windows 设置的「应用 → 已安装的应用」找到 Rako's Performance Monitor 并选择卸载。重装和卸载均保留安装目录里的个人配置。只有指向安装版本身的登录启动项会被清理。

重新构建安装包时，将 [NSIS 3.13 官方 ZIP](https://sourceforge.net/projects/nsis/files/NSIS%203/3.13/nsis-3.13.zip/download) 保存到 `build\tools\nsis-3.13.zip`。编译应用后用 PowerShell 运行 `.\installer\build-setup.ps1`，脚本在首次解压时核对 SHA-256。加 `-Verify` 可在 build 子目录和独立临时注册表键下测试重装及卸载。已有监控实例运行时测试会跳过启动步骤。

## 语言 / Language

**简体中文**　默认使用简体中文。双击托盘图标，在「常规」顶部选择「语言 / Language」，或右键托盘图标直接选择语言。设置页、托盘和浮窗会立即更新，采集与历史曲线不受影响。所有方案共用同一个语言选择，重启后保留。自定义指标简称和方案名按原文显示。旧配置可直接使用。导入包含语言偏好的配置时会一并恢复该偏好。Windows 自带的文件对话框、颜色选择器和系统按钮遵循系统显示语言。

**English**　Double-click the tray icon to open settings. On the first page, choose **English** under **语言 / Language**. You can also right-click the tray icon and choose **语言 / Language → English**. The change applies immediately to the overlay, tray and settings. All profiles share this choice, including after a restart. Custom labels and profile names stay as entered. Native Windows dialogs follow the system language.

## 三步开始

1. 将便携 ZIP 解压到一个可以写入的文件夹，双击 `RakoPerformanceMonitor.exe`。直接从本项目运行时，文件位于 `release`。首次运行默认选择首块副屏右上方，只有一个屏幕时跟随主屏。
2. 双击托盘里的深色柱状图图标，或再次打开 EXE。进入「显示器与位置」选择屏幕和锚点。浮窗默认穿透、置顶、锁定、不激活，设置关闭后继续运行。
3. 在「监控项目」勾选所需数据。点击行名查看该项状态、简称和采样间隔。窗口游戏、独占全屏识别失败或误识别时，在「游戏识别」选择实际渲染进程。使用托盘菜单的「退出」完全关闭。

## 操作

- **当前时间**　在「常规」勾选「显示当前时间」，选择 24 小时或 12 小时，可选显示秒。默认关闭，启用后默认显示时分。在「监控项目」选择「当前时间」可修改简称、颜色与顺序。旧版自定义顺序会保留，新项目追加在末尾。只想看时间时，在「监控项目」点击「全关」，再开启时间即可。时钟读取 Windows 本地时间，按整分或整秒更新，不跟随硬件采样频率。暂停监控也会暂停时钟。
- **始终置顶**　窗口显示、切换、移动结束或层级变化时检查遮挡。浮窗被其他置顶窗口盖住时自动恢复，不会激活浮窗。持续抢占置顶的应用仍可能短暂遮挡。真正的独占全屏下，游戏可直接控制显示输出，普通桌面浮窗无法保证覆盖在同一屏上。建议使用无边框全屏或把浮窗放在另一块显示器上。参见[微软对独占全屏和叠加层的说明](https://devblogs.microsoft.com/directx/demystifying-full-screen-optimizations/)。
- **移动浮窗**　右键托盘 → 临时移动浮窗。20 秒内拖动有文字或背景的区域，松手后保存新屏幕和相对坐标，自动恢复原穿透状态。「常规」和「显示器与位置」里的「鼠标穿透」和「允许拖动」互斥，也可以都关闭。先取消穿透，才能开启拖动。开启拖动会解除位置锁定，之后可重新锁定。旧配置若两项同时开启，将保留穿透。整体透明度为 0 时请先通过设置恢复可见度。
- **定位**　位置以 96 DPI 逻辑像素保存。锚点边距从对应边向内计算，居中轴使用带符号偏移。自定义坐标相对目标屏幕左上角，勾选避开任务栏后相对工作区。屏幕可在主屏左边或上方。拔掉屏幕后可临时回主屏、隐藏或转到另一副屏。重新识别到同一设备路径时还原。换接口、扩展坞或重装驱动可能改变路径，需要重新选屏。
- **暂停和隐藏**　暂停会清除采样状态和历史，并显示 N/A。恢复后部分计数器需要第二次采样。默认隐藏会停止全部采集。两个明确的隐藏命令会记住是否继续监控。游戏策略导致的自动隐藏仍保留所选监控，以检测下一次启动。
- **节能**　托盘 → 切换配置方案。极致轻量为 FPS、GPU、CPU，每秒一次。均衡为十项，每秒两次。电池预设为 CPU 和 RAM，每两秒一次，无 GPU 轮询和帧率会话。自定义从均衡参数起步。修改直接写入当前方案。保留预设请先在「性能与配置」输入新名称并另存。自动省电默认关闭，启用后拔电切到首个节能方案，接电恢复；手动切换可覆盖这一选择。
- **样式**　支持六套主题，切换后可修改。颜色可输入 #RRGGBB 或逗号分隔的十进制 RGB。透明背景可设置背景不透明度为 0、文字和整体为 100。默认数字用 Consolas，若要统一字体可取消等宽数字。全局小数位留空使用自动精度。按类型分组保留组内顺序。长名称、多核心列表宜使用多列布局。固定尺寸或屏幕空间不足会裁切。
- **阈值与曲线**　选定指标后单独启用。默认达到阈值变色，危险优先；低值模式应将危险值设得小于警告值。阈值用显示单位，组合内存项使用已用 GiB。曲线只存有效数值，超过点数或时间限制即淘汰。关闭立即释放。曲线与描边会增加重绘开销。
- **频率**　单项间隔留空或 0 表示跟随全局。可按 1000 除以所需 Hz 输入毫秒。支持 33 至 600000 ms，Windows 消息定时器会有误差。GPU 利用率和频率最快 100 ms；温度、风扇、功耗、电池等部分项目最快 500 ms；可选 CPU 传感器最快 1.5 s，存储温度最快 5 s。节能方案最低间隔 2 s。不可用的慢速传感器会退避。修改显示频率不会抽取部分帧作为统计样本。
- **快捷键和启动**　默认全部关闭。按方案设置组合键，冲突时重新选择。仅在手动勾选登录启动时写入当前用户 Run 项。移动或删除程序前先取消登录启动。
- **配置**　同目录自动创建 `Rako.rako`，无法创建时尝试当前用户 LocalAppData。包含多个方案、排序和游戏识别条件。可导入、导出全部，导入前建议导出备份。更改后约 550 ms 合并写入，退出时同步保存。校验失败时先复制为 `.bad-时间戳`，再恢复默认。启动项独立于配置文件。卸载时退出并删除 EXE 及不需要的本地配置即可。

## 游戏数据怎样读

只使用目标 PID 的 DXGI 或 D3D9 Present 开始事件。自动模式寻找符合大小条件的无边框全屏窗口，优先主屏，按排除名单过滤。窗口游戏可使用白名单或手动选择。进程名和名单不区分大小写，多个名称用英文分号分隔，填完整文件名如 `example.exe`。手动目标可填 PID，仅对本次进程编号有效。不同游戏可另存为不同方案。默认锁定，切换到副屏后继续追踪同一进程，进程退出后结束帧会话。

- 表示应用提交调用的速率。不能用来确定帧已显示、帧生成后的显示 FPS 或游戏引擎内部帧率。没有匹配的事件时显示 N/A。Vulkan、OpenGL、特殊呈现路径以及多交换链应用可能无法准确读取。未使用桌面刷新率或桌面合成器数据。
- 用 QPC 时间戳求相邻事件间隔。当前 FPS 取以最近事件为终点的近 1 秒内结束的间隔数除以这些间隔合计秒数。ETW 采用实时缓冲，通常存在约一秒传递延迟。超过 2.5 秒未见新事件时显示等待。
- 统计窗口支持最近 5、10、30、60 秒和本次监控会话。平均 FPS 为间隔数除以总秒数。最高和最低 FPS 分别为 1000 除以最短和最长间隔毫秒数。当前帧时间为最后一个间隔，平均帧时间为算术平均，波动为间隔总体标准差。
- 1% Low、0.1% Low 取最慢的 1% 或 0.1% 帧间隔（数量向上取整），以 1000 除以其平均毫秒数。分别至少需要 100 和 1000 个间隔。窗口统计上限 120000 个间隔。整场 Low 使用 0.05 ms 分桶近似，超出 3276.75 ms 的间隔会令整场 Low 不可用。整场均值和极值累计计算。暂停、切换目标、修改帧项目集合或统计窗口会重新开始。
- Windows 若拒绝创建实时跟踪会话，对应状态会显示权限限制。通常需要本地 Performance Log Users 成员资格或管理员权限。程序不自动提权，不更改用户组，不注入进程。现有权限不足时仍可使用独立的硬件监控。

## 编译与测试

需要 Visual Studio Build Tools 的 MSVC x64 C++ 工具和 Windows SDK。双击根目录 `build.cmd`，成功后在 release 生成单个 EXE。也可在 MSVC x64 环境使用 CMake。

```powershell
cmake -S . -B build/cmake -A x64
cmake --build build/cmake --config Release
cmake --install build/cmake --config Release --prefix release
```

测试前先退出正在使用的 Rako。在项目根目录运行，测试会短暂显示窗口并读取真实硬件，配置写在 build 内。

```powershell
.\build.cmd tests
.\build\tests.exe v2 isolated
.\build\tests.exe clock isolated
.\build\tests.exe verify isolated
.\build\tests.exe languages isolated
.\build\tests.exe bench 10
.\build\tests.exe scenes 12 0 6
.\build\tests.exe bench 120 6 6
.\build.cmd smoke
.\build\smoke.exe isolated
```

v2 通过独立进程验证同层遮挡、恢复和焦点，并检查配置迁移、鼠标模式和时钟。clock 在 61 秒和 11 秒的窗口里分别测量时分和时分秒。带 isolated 参数的测试在独立的 Windows 桌面创建窗口，不切换当前桌面。

bench 测 A–J 各组或指定的均衡模式，scenes 运行真实 D3D11 提交负载，smoke 用独立的发行副本检查重复启动、恢复和退出，输出至 build。双屏为 smoke 默认的首次定位检查条件。编译后运行 `package.ps1` 可重新制作并核对便携包与源码包。详见 [性能与测试](docs/性能与测试.md)、[功能与兼容性](docs/功能与兼容性.md)、[依赖和许可](docs/依赖和许可.md)。
