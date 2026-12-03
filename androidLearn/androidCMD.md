# Android指令大全（按类别，每条带示例，适配redroid，可直接追加md）
> 说明：下面全部是 **Android设备侧指令（adb shell 后执行）**；分五大类：Toybox基础命令、应用包管理pm、组件/意图管理am、系统状态查询dumpsys、系统控制工具（wm/input/getprop/logcat/settings等）


### 附录：Android 指令大全（按所属类别罗列，每个指令一个示例）
> 前缀统一：`adb -s localhost:5555 shell` ，下面示例省略前缀，直接写shell内命令

#### 一、Toybox 基础Unix命令（文件、进程、文本，Android6+内置）
| 指令 | 作用 | 示例 |
|---|---|---|
| ls | 列出目录 | `ls /sdcard` |
| pwd | 打印当前路径 | `pwd` |
| cat | 读取文件 | `cat /proc/version` |
| cp | 复制文件 | `cp /sdcard/a.txt /sdcard/b.txt` |
| rm | 删除文件 | `rm /sdcard/test.txt` |
| mkdir | 创建文件夹 | `mkdir /sdcard/demo` |
| ps | 查看进程（Android用 -A，不支持aux） | `ps -A` |
| top | 实时进程资源 | `top` |
| grep | 文本过滤 | `ps -A | grep system_server` |
| df | 磁盘空间 | `df -h` |
| kill | 杀进程 | `kill 1234` |
| head | 查看文件头部 | `head -20 /proc/meminfo` |

#### 二、pm（PackageManager 包管理，APK/应用信息）
| 指令 | 作用 | 示例 |
|---|---|---|
| pm list packages | 列出所有已安装包名 | `pm list packages` |
| pm install | 安装apk（宿主机侧adb install更常用） | `pm install /sdcard/app.apk` |
| pm uninstall | 卸载应用 | `pm uninstall com.android.chrome` |
| pm clear | 清空应用数据缓存 | `pm clear com.android.chrome` |
| pm dump | 应用详细信息 | `pm dump com.android.chrome` |
| pm list permissions | 查看权限列表 | `pm list permissions` |
| pm disable | 禁用应用 | `pm disable com.example.app` |
| pm enable | 启用应用 | `pm enable com.example.app` |

#### 三、am（ActivityManager 组件、Intent、启动页面/广播/服务）
| 指令 | 作用 | 示例 |
|---|---|---|
| am start | 启动Activity | `am start -a android.intent.action.VIEW` |
| am broadcast | 发送广播 | `am broadcast -a android.intent.action.BATTERY_LOW` |
| am startservice | 启动Service | `am startservice com.xxx/.MyService` |
| am stopservice | 停止Service | `am stopservice com.xxx/.MyService` |
| am force-stop | 强杀应用进程 | `am force-stop com.android.chrome` |
| am kill | 温和杀进程（不杀前台） | `am kill com.android.chrome` |
| am instrument | 执行自动化测试 | `am instrument -w com.xxx.test/androidx.test.runner.AndroidJUnitRunner` |

#### 四、dumpsys（系统服务诊断、状态dump，调试核心）
| 指令 | 作用 | 示例 |
|---|---|---|
| dumpsys activity | Activity栈、任务栈信息 | `dumpsys activity activities` |
| dumpsys meminfo | 应用内存占用 | `dumpsys meminfo com.android.chrome` |
| dumpsys cpuinfo | CPU占用 | `dumpsys cpuinfo` |
| dumpsys battery | 电池信息 | `dumpsys battery` |
| dumpsys display | 屏幕显示信息 | `dumpsys display` |
| dumpsys input | 输入设备信息 | `dumpsys input` |
| dumpsys package | 包信息（权限、签名） | `dumpsys package com.android.chrome` |
| dumpsys -l | 列出所有支持dump的系统服务 | `dumpsys -l` |

#### 五、Android 专用系统工具（非toybox、非pm/am）
| 指令 | 作用 | 示例 |
|---|---|---|
| wm | 窗口管理器，分辨率、dpi | `wm size 1080x1920` |
| input | 模拟输入、按键、点击 | `input keyevent 3`（Home键） |
| screencap | 屏幕截图 | `screencap /sdcard/s.png` |
| getprop | 读取系统属性 | `getprop ro.build.version.release` |
| setprop | 设置系统属性（root权限） | `setprop debug.hwui.renderer skiagl` |
| logcat | 抓取系统日志 | `logcat -d` |
| settings | 系统设置数据库（亮度、声音等） | `settings get system screen_brightness` |
| sendevent | 底层上报输入事件 | `sendevent /dev/input/event0 1 280 1` |
| svc | 服务控制（wifi、数据） | `svc wifi enable` |

---
### 补充区分（面试口述重点）
1. **toybox**：POSIX基础命令，文件/进程操作，对标Ubuntu coreutils+util-linux
2. **pm**：只管应用包、安装卸载、权限
3. **am**：四大组件、Intent跳转、广播、服务、进程管控
4. **dumpsys**：读取各个SystemService内部运行状态，性能、内存、栈调试用
5. **wm/input/getprop/logcat/settings**：零散独立系统工具

> 宿主机adb命令（不属于Android shell指令，是adb客户端命令）：adb devices、adb connect、adb push、adb pull、adb install、adb reboot、adb root
```

如果你想要，我可以再单独出一份**精简背诵版（去掉表格，纯一行一条，适合面试口述）**。