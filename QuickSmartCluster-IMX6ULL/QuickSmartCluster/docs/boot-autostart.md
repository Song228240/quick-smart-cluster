# QuickSmartCluster 开机自启动（小白教程）

你的程序路径（按你提供的）：

`/home/root/Projects/Qt/QuickSmartCluster/QuickSmartCluster`

下面用**尽量少的概念**说明：让板子一开机就自动运行这个程序。

---

## 先分清：你板子上有没有 systemd？

在板子上执行：

```bash
ls /etc/systemd
```

- 若提示 **No such file or directory**（和你现在一样）：**没有 systemd**，请直接看下面 **「方法一」**，用 `/etc/rc.local`，**完全可以做开机自启动**。
- 若能列出文件夹：一般有 systemd，可看文末 **「方法二（可选）」**。

**结论：没有 systemd 不等于不能自启动**，只是换用一种更传统的写法而已。

---

## 方法一（推荐给你当前这种 BusyBox 镜像）：`/etc/rc.local`

你的 `/etc` 里有 `rc.local`、`init.d`、`rcS.d` 等，典型是 **BusyBox init**。开机脚本最后常会执行 `/etc/rc.local`，在这里启动你的程序即可。

### 第 1 步：确认程序能手动运行

```bash
/home/root/Projects/Qt/QuickSmartCluster/QuickSmartCluster
```

### 第 2 步：编辑 `rc.local`

```bash
nano /etc/rc.local
```

在文件里找到 **`exit 0`** 这一行，**在这一行的上面**加入下面几行（整段复制即可）：

```sh
# QuickSmartCluster 开机自启动
export DISPLAY=:0
cd /home/root/Projects/Qt/QuickSmartCluster
sleep 3
./QuickSmartCluster &
```

含义（看一眼即可）：

- `export DISPLAY=:0`：很多带 X11 的板子用 `:0`，Qt 界面需要显示环境；若仍黑屏，见下文「常见问题」里改 `DISPLAY`。
- `cd ...`：保证当前目录在程序目录，你的内存日志会写在 **`generated/`** 里。
- `sleep 3`：等几秒再启动，减少「图形还没起来程序先跑」的情况；若仍太早，可改成 `sleep 5`。
- `&`：放到后台执行，避免卡住后面的开机脚本。

### 第 3 步：给 `rc.local` 执行权限

```bash
chmod +x /etc/rc.local
```

### 第 4 步：重启验证

```bash
reboot
```

重启后应自动出现程序界面。

### 取消自启动

再编辑 `/etc/rc.local`，把上面加的那几行删掉或注释掉（行首加 `#`），保存后重启即可。

---

## 方法二（可选）：有 systemd 的镜像才用

若 **`ls /etc/systemd` 能进目录**，可以用服务方式（步骤更标准）。你当前板子**没有**这一目录，**可跳过本节**。

### 第 1 步：新建服务文件

```bash
nano /etc/systemd/system/quicksmartcluster.service
```

粘贴（路径已按你的写好）：

```ini
[Unit]
Description=QuickSmartCluster GUI
After=graphical.target

[Service]
Type=simple
User=root
WorkingDirectory=/home/root/Projects/Qt/QuickSmartCluster
ExecStart=/home/root/Projects/Qt/QuickSmartCluster/QuickSmartCluster
Restart=on-failure
RestartSec=3
Environment=DISPLAY=:0

[Install]
WantedBy=graphical.target
```

### 第 2 步：启用并启动

```bash
systemctl daemon-reload
systemctl enable quicksmartcluster.service
systemctl start quicksmartcluster.service
systemctl status quicksmartcluster.service
```

### 取消自启动

```bash
systemctl disable quicksmartcluster.service
systemctl stop quicksmartcluster.service
```

---

## 常见问题（小白按症状查）

### 1. 重启后程序没界面，但手动运行正常

- 在**能出画面的终端**里执行 `echo $DISPLAY`，把 `rc.local` 里的 `export DISPLAY=...` 改成一致（例如 `:0` 或 `:0.0`）。
- 把 `sleep 3` 改成 `sleep 5` 或 `sleep 8` 再试。
- 若厂家用 **Wayland** 或专用启动脚本，需要对照厂家文档设置环境变量（仅靠 `DISPLAY` 可能不够）。

### 2. 想确认 `rc.local` 有没有被执行

- 看厂家文档是否说明会调用 `/etc/rc.local`；部分镜像要在 `inittab` 或 `rcS` 里才会调用。
- 可在 `rc.local` 里临时加一行：`echo "rc.local ran" >> /tmp/rc-local-test.log`，重启后看 `/tmp/rc-local-test.log` 是否存在、是否有内容。

### 3. 权限、串口 `/dev/ttymxc2`

- 确认 `chmod +x` 已给可执行文件。
- 串口权限若不够，需按板子说明加 udev 规则或改设备权限（与是否 systemd 无关）。

### 4. 使用 systemd 时想改工作目录

- 修改 `.service` 里的 `WorkingDirectory`，然后：

  ```bash
  systemctl daemon-reload
  systemctl restart quicksmartcluster.service
  ```

---

## 建议你自测的顺序

**没有 systemd（你的情况）：**

1. 手动运行成功  
2. 按「方法一」改好 `rc.local` 并 `chmod +x`  
3. **重启**，看是否自动启动  

**有 systemd：**

1. 手动运行成功  
2. `systemctl start` 正常  
3. `enable` 后再重启验证  

---

*文档路径：`docs/boot-autostart.md`（与 `QuickSmartCluster.pro` 同工程目录）*
