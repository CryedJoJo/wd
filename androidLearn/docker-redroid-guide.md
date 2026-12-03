# Docker 与 Redroid13 使用指南

> 环境：Ubuntu 22.04 / Kernel 6.5.0-28 / Docker 29.5.2 / adb 1.0.41 (28.0.2)
> 本文档对应本机已搭建好的 redroid 环境，可直接照着操作。

---

## 一、Docker 简单使用介绍

### 1.1 核心概念

| 概念 | 说明 |
|---|---|
| 镜像 (Image) | 只读模板，例如 `redroid/redroid:13.0.0-latest` |
| 容器 (Container) | 镜像运行后的实例，例如 `redroid13` |
| 数据卷 (Volume/Bind Mount) | 把宿主机目录挂进容器，实现数据持久化 |
| 仓库 (Registry) | 存放镜像的地方，默认是 Docker Hub |

本机特殊情况：**Docker Hub 无法直连**，拉镜像时使用 DaoCloud 镜像前缀：

```bash
# 原镜像名：redroid/redroid:13.0.0-latest
# 实际拉取：
sudo docker pull docker.m.daocloud.io/redroid/redroid:13.0.0-latest
```

当前用户 `pigsy` 不在 `docker` 组，所以命令前需要 `sudo`。
（如果不想每次都 sudo：`sudo usermod -aG docker $USER`，然后重新登录。注意这等于给该用户 root 级权限。）

### 1.2 常用命令速查

```bash
# 查看版本 / 信息
docker --version
docker info

# 镜像
sudo docker images                    # 列出本地镜像
sudo docker pull <镜像>               # 拉取镜像
sudo docker rmi <镜像>                # 删除镜像
sudo docker tag <源镜像> <新名字>      # 给镜像打标签

# 容器
sudo docker ps                        # 正在运行的容器
sudo docker ps -a                     # 所有容器（含已停止）
sudo docker run <参数> <镜像>          # 创建并启动容器
sudo docker start|stop|restart <容器>  # 启停/重启已有容器
sudo docker rm <容器>                  # 删除容器（-f 强制删除运行中的）
sudo docker logs -f <容器>             # 查看容器日志（-f 持续跟踪）
sudo docker exec -it <容器> sh         # 进入容器 shell 执行命令
sudo docker inspect <容器>             # 查看容器完整配置（JSON）
sudo docker stats                     # 实时资源占用
```

### 1.3 `docker run` 常用参数

| 参数 | 作用 |
|---|---|
| `-d` | 后台运行 |
| `-it` | 分配交互式终端（常与 `sh`/`bash` 配合） |
| `--name xxx` | 给容器起名，之后用名字管理 |
| `-p 宿主机端口:容器端口` | 端口映射，例如 `-p 5555:5555` |
| `-v 宿主机路径:容器路径` | 目录/文件挂载（持久化或注入配置） |
| `--restart unless-stopped` | 开机/重启 Docker 后自动启动容器 |
| `--privileged` | 特权模式（redroid 必需，权限等同 root，注意安全） |
| `--rm` | 容器退出后自动删除 |

---

## 二、redroid13 容器使用

### 2.1 环境原理

```
Ubuntu 宿主机                          Docker 容器 (redroid13)
┌──────────────┐   tcp:5555   ┌─────────────────────────────┐
│ adb 客户端   │ ───────────► │ adbd (Android 13 系统内)     │
│ localhost:5555│   端口映射   │  Android /data = ~/redroid-data │
└──────────────┘              └─────────────────────────────┘
        ▲
        └── 内核 binderfs 提供 /dev/binder*（Android 通信必需）
```

要点：

- 容器映射了宿主机 **5555** 端口，adb 通过 TCP 连接，**不需要 USB**。
- Android 的 binder 通信依赖宿主机的 `binderfs`，由 systemd 服务
  `binderfs-setup.service`（脚本 `/usr/local/bin/binderfs-setup.sh`）在 Docker 启动前挂载并设置权限。
- 本机内核 6.5 没有 `ashmem` 模块，但 Android 13 使用 memfd，**不受影响**。
- 本机没有 KVM，redroid 是容器而非虚拟机，**不需要 KVM**。
- 采用 `androidboot.redroid_gpu_mode=guest`（软件渲染），不依赖宿主机 GPU。

### 2.2 当前容器配置（已创建好）

| 项目 | 值 |
|---|---|
| 容器名 | `redroid13` |
| 镜像 | `docker.m.daocloud.io/redroid/redroid:13.0.0-latest`（本地别名 `redroid/redroid:13.0.0-latest`） |
| 端口 | `5555:5555` |
| 数据目录 | `/home/pigsy/redroid-data` → 容器内 `/data` |
| binder 挂载 | `/dev/binderfs/{binder,hwbinder,vndbinder}` → `/dev/{binder,hwbinder,vndbinder}` |
| 启动参数 | `androidboot.redroid_gpu_mode=guest` |
| 重启策略 | `unless-stopped`（开机自启） |

### 2.3 日常操作

```bash
# 查看状态
sudo docker ps | grep redroid13

# 启停 / 重启
sudo docker stop redroid13
sudo docker start redroid13
sudo docker restart redroid13

# 宿主机查看 Android 系统日志（排障用）
sudo docker logs --tail 50 redroid13
sudo docker exec redroid13 logcat -d -b all | tail -50

# 进入容器（容器内就是 Android 环境）
sudo docker exec -it redroid13 sh
```

### 2.4 adb 连接

```bash
# 首次/开机后连接
adb connect localhost:5555

# 查看设备
adb devices

# 进入 Android shell
adb -s localhost:5555 shell
```

> **注意**：`adb devices` 里可能出现两条记录：
>
> ```
> emulator-5554    device
> localhost:5555   device
> ```
>
> 这是 **同一台设备**。adb 会把本地 5555 端口自动识别为模拟器 `emulator-5554`，
> 显式 connect 又增加了一条 `localhost:5555`。属于正常现象。

存在多条记录时，操作需要指定序列号，常用两种方式：

```bash
# 方式一：每条命令加 -s
adb -s localhost:5555 shell
adb -s localhost:5555 install app.apk

# 方式二：设置环境变量（当前终端会话有效）
export ANDROID_SERIAL=localhost:5555
adb shell      # 不再需要 -s
```

### 2.5 adb 常用练习命令

```bash
adb -s localhost:5555 shell getprop ro.build.version.release   # Android 版本
adb -s localhost:5555 shell getprop ro.product.model           # 设备型号
adb -s localhost:5555 shell pm list packages                   # 已安装应用列表
adb -s localhost:5555 shell pm list packages | grep chrome     # 过滤
adb -s localhost:5555 shell dumpsys battery                    # 电池信息
adb -s localhost:5555 shell wm size                            # 屏幕分辨率
adb -s localhost:5555 shell input text "hello"                 # 模拟输入
adb -s localhost:5555 shell input keyevent 3                   # 按 Home 键

# 截屏（保存到宿主机当前目录）
adb -s localhost:5555 exec-out screencap -p > screen.png

# 文件传输
adb -s localhost:5555 push ./test.txt /sdcard/
adb -s localhost:5555 pull /sdcard/test.txt ./

# 安装 APK（adb install 在宿主机执行即可）
adb -s localhost:5555 install ./app.apk
```

### 2.6 数据持久化与重置

- Android 系统数据保存在宿主机 `/home/pigsy/redroid-data`，**删除/重建容器不会丢数据**。
- 想彻底重置 Android 系统：

```bash
sudo docker stop redroid13
sudo docker rm redroid13
sudo rm -rf /home/pigsy/redroid-data/*    # 清空数据（谨慎！）
# 然后用 2.7 的命令重新创建容器
```

### 2.7 从零重建容器（参考命令）

```bash
# 1. 确认 binderfs 就绪（通常已由 systemd 服务自动完成）
sudo systemctl status binderfs-setup.service
ls /dev/binderfs/

# 2. 创建并启动容器
sudo docker run -itd \
  --name redroid13 \
  --privileged \
  --restart unless-stopped \
  -v /home/pigsy/redroid-data:/data \
  -v /dev/binderfs/binder:/dev/binder \
  -v /dev/binderfs/hwbinder:/dev/hwbinder \
  -v /dev/binderfs/vndbinder:/dev/vndbinder \
  -p 5555:5555 \
  redroid/redroid:13.0.0-latest \
  androidboot.redroid_gpu_mode=guest

# 3. 等待 1~2 分钟系统引导，然后检查
sudo docker exec redroid13 getprop sys.boot_completed   # 返回 1 表示启动完成
adb connect localhost:5555
adb devices
```

### 2.8 本机已做的持久化配置

| 文件 | 作用 |
|---|---|
| `/usr/local/bin/binderfs-setup.sh` | 加载 `binder_linux` 模块、挂载 binderfs、`chmod 666` 设备节点 |
| `/etc/systemd/system/binderfs-setup.service` | 开机自动执行上述脚本，并保证在 `docker.service` 之前 |
| 容器重启策略 | `unless-stopped`，Docker 启动后自动拉起 redroid13 |

重启宿主机后正常无需手动干预，只需：

```bash
adb connect localhost:5555
```

### 2.9 常见问题排查

| 现象 | 排查思路 |
|---|---|
| `adb devices` 显示 `offline` | 系统还在引导，等待 1~2 分钟；或 `adb disconnect localhost:5555 && adb connect localhost:5555` |
| connect 被拒绝 | 检查 `sudo docker ps` 容器状态；`sudo docker logs redroid13` 看是否崩溃 |
| 容器内服务报 Binder 权限错误 | `sudo chmod 666 /dev/binderfs/{binder,hwbinder,vndbinder}` 后 `sudo docker restart redroid13` |
| 拉镜像卡住/超时 | Docker Hub 不可达，使用 `docker.m.daocloud.io/` 前缀 |
| 无 KVM 警告 | redroid 不需要 KVM，可忽略 |
| 想确认系统是否启动完成 | `sudo docker exec redroid13 getprop sys.boot_completed` 返回 `1` |

### 2.10 可选：查看手机画面

redroid 本身无窗口，如需可视化操作可安装 scrcpy（它基于 adb，不额外开端口）：

```bash
sudo apt install scrcpy
scrcpy -s localhost:5555
```

---

## 三、ADB 是什么？和 Android 里的 ls、pwd 是什么关系？

### 3.1 ADB 是什么

**ADB = Android Debug Bridge（Android 调试桥）**，是 Android SDK Platform-Tools
里的一个命令行工具。它的作用是：**在宿主机（你的 Ubuntu）和 Android 设备
（真机 / 模拟器 / redroid 容器）之间建立一条调试通道**。

ADB 采用经典的"客户端-服务器-守护进程"三层架构：

```
┌─ 宿主机 Ubuntu ──────────────────────────────┐
│                                              │
│  adb client（你敲的 adb 命令，如 adb shell）   │
│        │                                     │
│        ▼                                     │
│  adb server（后台进程，监听 127.0.0.1:5037）   │
│        │  USB 或 TCP(如 localhost:5555)       │
└────────┼─────────────────────────────────────┘
         ▼
┌─ Android 设备 / redroid 容器 ─────────────────┐
│  adbd（设备端守护进程）                         │
│        │                                     │
│        ▼                                     │
│  Android 用户空间（/system/bin/sh 等）         │
└──────────────────────────────────────────────┘
```

| 组件 | 运行位置 | 职责 |
|---|---|---|
| `adb` client | 宿主机 | 解析你的命令，把请求交给 adb server |
| `adb server` | 宿主机后台 | 管理所有设备连接；第一次执行 adb 时自动启动，可用 `adb kill-server` 关闭 |
| `adbd` | Android 设备内 | 真正的执行者：创建 shell、传文件、转发端口、抓日志等 |

要点：

- `adb` 命令本身**不是** Android 系统的程序，它运行在你的 Ubuntu 上。
- `adbd` 才是 Android 里的程序。redroid 镜像启动后 adbd 监听容器内 5555 端口，
  通过 `-p 5555:5555` 映射出来，所以宿主机 `adb connect localhost:5555` 就能连上。
- ADB 支持两种物理连接：**USB**（真机常用）和 **TCP/IP**（模拟器/redroid 常用，即无线调试）。

### 3.2 ADB 与 ls、pwd 的关系：一句话概括

> **adb 是"传话筒/远程执行通道"，ls、pwd 是 Android 系统内部真正执行的程序。**
> 二者是"工具"与"被执行的命令"的关系，不是同一层的东西。

最直观的类比是 SSH：

```bash
ssh user@server ls      # ssh 负责把 ls 送到服务器上执行
adb shell ls            # adb 负责把 ls 送到 Android 设备上执行
```

执行 `adb shell pwd` 时的完整流程：

1. 宿主机的 adb client 解析参数，确认目标是 `localhost:5555`；
2. client 把请求交给宿主机的 adb server（5037 端口）；
3. adb server 通过 TCP 5555 连到 redroid 容器里的 adbd；
4. adbd 启动设备上的 `/system/bin/sh -c "pwd"`；
5. `pwd` 在 Android 内部执行（由 toybox 提供），返回 `/` 等结果；
6. 输出沿原路返回你的终端。

注意：

- 命令是**在 Android 设备上**执行的，不是在宿主机上。`adb shell ls /sdcard`
  列的是 Android 的 `/sdcard`，与 Ubuntu 的目录无关。
- `adb` 本身**不解析** ls、pwd 这类命令，它只负责把字符串交给设备上的 shell。
  设备上没有的命令，adb shell 里同样会报 `not found`。

### 3.3 两大类命令的区别

使用 adb 时，命令可以分为"宿主机侧"和"设备侧"两群：

**宿主机侧（adb 自己的子命令，在本机解析执行）：**

```bash
adb devices / adb connect / adb disconnect   # 设备管理
adb push / adb pull                          # 文件传输（走 adb 协议通道，不经过 shell）
adb install / adb uninstall                  # 安装/卸载应用
adb logcat                                   # 抓日志（adbd 提供日志通道）
adb forward / adb reverse                    # 端口转发
adb reboot / adb root / adb unroot / adb remount
adb shell <命令>                              # 在设备上执行命令（最常用）
adb exec-out <命令>                           # 执行命令并原样取回二进制输出（如截图）
```

**设备侧（写在 `adb shell` 后面的命令，在 Android 里执行）：**

```bash
ls、pwd、cat、cp、mv、rm、ps、grep、find   # toybox 提供的类 Unix 命令
am、pm、dumpsys、settings、wm、input、svc  # Android 系统服务命令
getprop、setprop、logcat、screencap        # Android 系统工具
```

几个容易混淆的点：

- `adb install app.apk` 不是"在设备上跑 install 命令"，而是 adb 把 APK 推送过去后
  调用系统的 `pm install`，属于宿主机侧组合操作。
- `adb push` / `adb pull` 走的是 adb 自己的文件传输通道，**不经过设备 shell**，
  所以设备上没有安装 ssh/scp 也能用。
- `adb logcat` 和 `adb shell logcat` 都能看日志：前者由 adb 的日志通道实现，
  后者是在设备上直接运行 `logcat` 程序，效果基本一致。

### 3.4 Android 里的 shell 和普通 Linux 发行版有什么不同

Android 底层是 Linux 内核，但**用户空间和 Ubuntu 差异很大**：

| 项目 | Ubuntu | Android |
|---|---|---|
| Shell | bash | mksh（`/system/bin/sh`） |
| C 库 | glibc | bionic |
| 基础命令 | GNU coreutils 等 | **toybox**（单二进制工具箱，本机为 `toybox 0.8.6-android`） |
| 初始化 | systemd | Android init |
| 包管理 | apt | 无（应用是 APK） |
| 常用命令位置 | /usr/bin、/bin | /system/bin |

所以：

- `ls`、`pwd`、`cat` 这些命令在 Android 里也有，是 toybox 提供的"精简版"，
  常用参数基本一致，但个别参数/输出格式与 GNU 版不同。
- `ps` 的用法就不同：Android 常用 `ps -A`，而 Ubuntu 上习惯 `ps aux`。
- 没有 `apt`、`systemctl`、`bash`；脚本第一行写 `#!/system/bin/sh`。
- `adb shell` 默认身份是普通用户 `shell`（uid=2000），很多系统目录没有写权限；
  redroid 这类 userdebug 镜像可以用 `adb root` 把 adbd 切换成 root（`adb unroot` 还原）。

### 3.5 宿主机命令与 adb 方式对照表

| 想做的事 | 在 Ubuntu 上的思维 | 实际 adb 写法 |
|---|---|---|
| 看设备列表 | `lsusb` | `adb devices` |
| 在设备上执行命令 | `ssh 主机 命令` | `adb shell 命令` |
| 列出设备文件 | `ls 路径` | `adb shell ls 路径` |
| 拷贝文件到设备 | `cp` | `adb push 本地 设备路径` |
| 从设备取文件 | `cp` | `adb pull 设备路径 本地` |
| 安装软件 | `apt install` | `adb install app.apk` |
| 查看系统日志 | `journalctl` | `adb logcat` |
| 查看系统属性 | `env` / `sysctl` | `adb shell getprop` |
| 查看已装应用 | `dpkg -l` | `adb shell pm list packages` |
| 截图 | 系统截图工具 | `adb exec-out screencap -p > s.png` |

### 3.6 在 redroid13 上验证（实际输出）

```bash
$ adb -s localhost:5555 shell 'echo $0; toybox --version'
/system/bin/sh
toybox 0.8.6-android

$ adb -s localhost:5555 shell pwd
/

$ adb -s localhost:5555 shell ls /sdcard
Alarms  Android  Audiobooks  DCIM  Documents  ...

$ adb -s localhost:5555 shell id
uid=2000(shell) gid=2000(shell) ...

$ adb -s localhost:5555 root      # 切换 adbd 为 root（redroid 可用）
$ adb -s localhost:5555 shell id
uid=0(root) gid=0(root) ...

$ adb -s localhost:5555 unroot    # 还原为 shell 用户
```

`adb shell cat /proc/version` 看到的是宿主机内核版本（6.5.0-28-generic），
因为 redroid 是**容器不是虚拟机**，Android 与 Ubuntu 共享同一个 Linux 内核——
这也是为什么 binder 设备必须由宿主机提供。

### 3.7 总结

- **ADB**：宿主机与 Android 设备之间的调试通道，负责"送命令、传文件、转端口、抓日志"。
- **ls / pwd**：Android 系统里由 toybox 提供的普通程序，只在 `adb shell` 之后才在设备上执行。
- 记住一行公式：`adb shell <命令>` = "通过 adb 通道，在 Android 设备上执行 <命令>"。
- 学习 ADB 的最好方式：先熟悉 Linux 基础命令，再用 `adb shell` 把它们"搬"到 Android 里练习，
  最后再学 Android 特有的 `pm`、`am`、`dumpsys`、`input`、`wm` 等系统命令。

### 3.8 理解澄清：用 adb 的目的和用法

一个常见的理解是：

> "用 adb 就是为了实现本机和 Android 设备之间的通信或数据传输；
> adb 后面可以接相关的 Android 指令或操作，实现本机与 Android 的交互。"

方向是对的，可以更精确地表述为：

1. **adb 的定位**：本机 ↔ Android 设备之间的通信桥梁，负责指令下发、文件传输、端口转发、
   日志回传等，交互是**双向**的（不仅本机 → 设备，设备的结果/日志也能回传本机）。
2. **不是"adb 后面直接接 Android 指令"**：adb 后面跟的是 adb 自己的子命令，分两类——
   - 宿主机侧操作：`adb devices` / `adb push` / `adb pull` / `adb install` / `adb forward` / `adb logcat`
   - 设备侧执行：必须经过 `adb shell <Android命令>`，命令才会在 Android 内部运行，
     例如 `adb shell ls /sdcard`、`adb shell pm list packages`
3. **一句话总结**：`adb shell` 之后的才是 Android 指令；`adb` 本身只负责把指令和数据送过去、
   把结果带回来。


 **问题**：那么，意思是，实际物理机器之间只能通过本机adb 和Android继续交互？比如说，不可能通过登录Android机之后，在Android机上执行Android的指令到达日志传送或者交互的目的？所以说，才有在主机器上用adb与Android设备做交互的这种需求？

**解答：**
并不是“只能”用宿主机 adb 交互，**Android 本机内部完全可以直接执行 Android 指令**，但受限于 Android 的系统设计，很难直接把执行结果、日志方便输出到外部主机，这才催生了 adb 的主流使用场景。

1. **Android 本机内部可以直接执行指令**
不管是真机、模拟器还是 redroid 容器，只要拿到 Android 内部 shell 环境（例如 redroid 中 `sudo docker exec -it redroid13 sh` 直接进入 Android 的 `/system/bin/sh`；真机上通过终端 App），就可以直接运行 `logcat`、`pm`、`am`、`ls` 等所有 Android 设备侧指令。

```
# redroid 容器内直接执行（不走宿主机adb）
logcat
pm list packages
getprop ro.build.version.release
```

命令会直接在 Android 系统内运行，不需要 adb 参与。

2. **为什么真机上很少直接在 Android 本机操作？**

- 普通用户真机没有开放完整 shell；即使装终端 App，`shell` 用户权限受限，很多调试命令无法执行；
- 本机执行的日志、输出只能显示在 Android 屏幕上，**没有简单原生方式把结果自动传输到外部 PC**；Android 默认不自带 sshd、ftp 这类服务。想要把 logcat、截屏、文件传到电脑，需要自己额外安装第三方服务，比较麻烦。

3. **adb 的核心价值不是“让命令能跑起来”，而是打通跨机器双向通道**
adb 的 `adbd` 守护进程运行在 Android 内部，对外暴露 TCP/USB 接口：

- PC 侧的 `adb client` 下发指令，交由 Android 内部执行；
- 将 Android 的 stdout、stderr、日志、截图、文件，**自动回传到 PC 终端/本地磁盘**；
- 同时还封装了安装APK、端口转发等调试能力。

4. 两种模式对比
| 方式 | 执行位置 | 结果输出位置 | 适用场景 |
|---|---|---|---|
| `adb shell xxx` | Android内部 | PC宿主机终端 | 日常开发调试，主流用法 |
| 直接进入Android shell执行xxx（docker exec / 真机终端App） | Android内部 | Android内部终端 | 容器排障、Android本地调试，结果留在Android内部 |

> 
> 小结：Android 本身完全可以本机执行指令；adb 解决的是**跨机器调试、结果回传、文件双向传输**的痛点，而不是“让指令能够执行”。redroid 中 `docker exec -it redroid13 sh` 就是绕开 adb，直接进到 Android shell 的方式。


# toybox 是什么
> 问题：toybox是什么东西

**简短结论：toybox 是 Android（Android6.0 M及以后，包括redroid13）内置的、单二进制的嵌入式Unix命令工具箱，`ls`、`pwd`、`cat`、`ps`这些我们在`adb shell`里面敲的基础命令，全部来自 toybox。**

## 1.通俗解释
Ubuntu 桌面Linux：
- `ls` 是一个独立程序 `/bin/ls`
- `pwd` 是另一个独立程序 `/bin/pwd`
一大堆独立小程序，来自 **GNU coreutils**。

Android 不这么做：
Android 只有**一个主程序文件 `/system/bin/toybox`**，这个单个文件里面打包了上百个常用命令逻辑。
系统通过软链接：`/system/bin/ls → toybox`、`/system/bin/pwd → toybox`。

当你执行 `ls`，实际是运行 toybox 主程序，toybox 看到自己被以`ls`名字调用，就执行ls对应的代码逻辑。

两种等价写法，在redroid里面都生效：
```sh
ls /sdcard
toybox ls /sdcard
```
执行 `toybox` 不带参数，可以打印它支持的全部命令列表。

## 2.历史背景：toolbox → toybox，替代 busybox
1. Android 6.0(Marshmallow)之前，Android自带叫`toolbox`的工具箱，命令少、很多行为不标准。
2. busybox 也是同类“一个二进制打包很多命令”，但是许可证是GPL；Google不想在AOSP用户空间引入GPL协议。
3. 原 busybox 的维护者 Rob Landley，重新写一套新项目 toybox，采用宽松 **0BSD许可证**，允许商业闭源项目直接使用。Android 6.0开始正式把toybox纳入AOSP，替换旧toolbox，现在所有现代Android、redroid全部用toybox。

> toybox ≈ BSD许可证版busybox，面向Android嵌入式场景。

## 3. 哪些命令来自 toybox（设备侧命令）
我们adb shell经常敲的这些，底层都是toybox实现：
`ls pwd cat cp mv rm mkdir rmdir ps grep find df du top kill chmod stat wc head tail` 等上百条命令。

⚠️注意区分两类命令：
1. ✅**toybox提供**：上面这类传统Unix文件/进程操作命令；
2. ❌**不是toybox提供**：Android专属工具 `pm am wm input getprop logcat screencap`，这些是Android framework自己的程序，不属于toybox。

## 4. 和GNU工具(Ubuntu)差异重点（踩坑点）
toybox 实现 POSIX标准，但**不会完整复刻GNU全部扩展参数**。

例子：
- Ubuntu：`ps aux`（GNU风格）
- Android toybox ps：**不支持 aux**，要用 `ps -A` 查看全部进程
- 部分命令缺少某些长选项，脚本直接把Ubuntu脚本复制到adb shell跑会报错。

> 所以写Android shell脚本，不能照搬Ubuntu shell脚本，要适配toybox的参数。

## 5. 在redroid13验证
```bash
# 查看toybox版本
adb -s localhost:5555 shell toybox --version

# 两种调用完全等价
adb -s localhost:5555 shell pwd
adb -s localhost:5555 shell toybox pwd

# 看ls实际指向toybox（软链接）
adb -s localhost:5555 shell ls -l /system/bin/ls
```
输出会看到 `/system/bin/ls -> toybox`。

## 6. busybox vs toybox简单对比
|项目|toybox|busybox|
|---|---|---|
|许可证|0BSD（宽松，AOSP友好）|GPLv2（Copyleft开源传染）|
|使用场景|Android原生、redroid|刷机Recovery(TWRP)、其他嵌入式Linux|
|命令集|实现常用POSIX命令，GNU扩展少|功能更全，参数更丰富|
|Android状态|系统原生自带|原生不带，需要root手动刷入|

## 追加进md文档的片段（直接复制粘贴到3.4小节后面）

### 3.4.1 toybox 是什么

> 问题：toybox是什么东西

解答：
`toybox` 是 Android 6.0(M) 及之后系统（包括redroid13）内置的**单二进制嵌入式Unix命令工具箱**。

在Ubuntu中，`ls`、`pwd`、`cat`每一条命令都是磁盘上独立可执行文件，来自GNU coreutils。
而 Android 只存在一个主程序 `/system/bin/toybox`；系统创建大量软链接，例如 `/system/bin/ls` 链接指向 toybox 本体。当执行`ls`时，toybox 根据调用名字，执行对应命令逻辑。

两种执行方式完全等价：
```bash
ls /sdcard
toybox ls /sdcard
```
直接输入不带参数 `toybox`，可以列出它支持的全部命令清单。

#### 历史背景
早期Android使用功能残缺的`toolbox`；`busybox`也是同类单二进制工具，但协议为GPL，Google不希望引入到AOSP用户空间。于是原busybox维护者开发 **toybox（0BSD宽松协议）**，Android6.0起正式替换toolbox，成为系统默认基础命令集。

> toybox ≈ BSD协议版本的busybox，面向嵌入式Android。

#### 命令归属区分
1. **由toybox实现**：`ls pwd cat cp mv rm ps grep df du kill chmod` 等传统Unix文件、进程操作命令。
2. **不属于toybox（Android系统自带独立程序）**：`pm am wm input getprop logcat screencap`，属于Android框架工具。

#### ⚠️重要差异（脚本踩坑）
toybox遵循POSIX标准，但**不完整支持GNU全部扩展参数**，和Ubuntu行为不完全一样。
典型例子：
- Ubuntu习惯 `ps aux`；Android toybox ps **不支持aux**，要写 `ps -A`。
把Ubuntu shell脚本直接复制到adb shell执行，部分命令参数会报错，需要做适配。

#### redroid13 验证示例
```bash
# 查看toybox版本
adb -s localhost:5555 shell toybox --version
# 查看ls是指向toybox的软链接
adb -s localhost:5555 shell ls -l /system/bin/ls
```

#### toybox 与 busybox简单对比
|项目|toybox|busybox|
|---|---|---|
|许可证|0BSD（宽松，AOSP友好）|GPLv2|
|Android状态|系统原生自带(Android6+)|原生无，root手动安装|
|特点|实现POSIX基础命令，GNU扩展较少|功能更丰富，参数多|
|常见场景|redroid、手机Android系统|TWRP刷机Recovery、嵌入式Linux|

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



---

## 附：安全提示

redroid 容器使用了 `--privileged`，拥有接近宿主机的权限。
仅建议在本机学习/测试环境使用，不要在生产服务器或暴露到不可信网络上时运行。
