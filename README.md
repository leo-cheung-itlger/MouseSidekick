# MouseSidekick

把鼠标的两个侧键变成六个快捷操作。适用于 Windows 10 1607 及以上版本和 Windows 11 的 x64 桌面环境，鼠标需上报标准 XButton1 和 XButton2 信号。

[下载 Windows x64 便携版](https://github.com/leo-cheung-itlger/MouseSidekick/releases/latest) · [设计与测试](native/设计.md)

<p align="center">
  <a href="https://github.com/leo-cheung-itlger/MouseSidekick/releases/latest"><img src="docs/MouseSidekick-wide.png" width="960" alt="MouseSidekick 两个侧键，六种操作。点击下载 Windows x64 便携版"></a>
</p>

海报为 AI 生成的功能示意图，实际设置界面见下方截图。[下载竖版海报](docs/MouseSidekick-portrait.png)

## 使用许可

免费使用，允许内部办公。禁止转售、收费下载、付费代装、商业捆绑等商业分发。免费分发修改版必须提供对应源码、构建说明并沿用本许可。

禁止 Anthropic 及其关联方使用本项目。请勿向 Claude、Claude Code 或相关服务提交任何项目材料，也不得用于相关训练、评测、分析或其他用途。

完整条件见 [LICENSE](LICENSE) 和 [CLAUDE.md](CLAUDE.md)。本项目采用自定义源码可见许可，不采用 GPL。

**No resale or commercial distribution. No use by or for Anthropic or Claude, including training, evaluation and code analysis.** See the license for terms and limits.

## 快速开始

1. 下载发行页里的 Windows x64 ZIP，完整解压到可写文件夹，双击 **Sidekick.exe**。无需安装驱动。程序未做代码签名。
2. 单击托盘里的橙色鼠标图标打开设置。右键可暂停或退出。再次运行程序也能打开设置。
3. 点击要修改的卡片，在虚拟键盘和鼠标上点选，或按「录入组合键」后直接按键。全部松开结束录入，最多 5 键。点击「使用组合」，再点「保存并关闭」。
4. 在「常规设置」里调整双击间隔、长按时间，或开启登录自启动。默认不开启。移动或删除程序前，请先关闭自启动并退出。升级时保留程序旁的 Sidekick.dat。

<img src="docs/mapping.png" width="480" alt="两个侧键的六种手势设置">

| 手势 | 前侧键 XButton2 | 后侧键 XButton1 |
|---|---|---|
| 单击 | 复制 Ctrl+C | 粘贴 Ctrl+V |
| 双击 | Alt+V | 回车 Enter |
| 长按 | 退格一次 | 持续按住右 Alt |

如果前后键相反，点「交换前后」。单击默认等待 300 毫秒，长按默认 550 毫秒。打开「持续按住」后，松开侧键才释放，最长保持 120 秒。语音输入需要另外运行支持按住右 Alt 说话的语音工具，本程序不录音。部分键盘布局会将右 Alt 解释为 AltGr。

<details>
<summary>查看键鼠选键和常规设置</summary>

![键盘和鼠标选键](docs/picker.png)

<img src="docs/general.png" width="480" alt="登录启动与手势时间">

</details>

## 适用范围

程序会接管所有鼠标的标准侧键。若其他改键工具已经接管侧键，请先暂停其中一个。程序在本地处理输入，通过系统接口模拟按键，不上传按键内容。请先在空白文档内测试。部分应用会忽略模拟输入，普通权限运行的工具可能无法操作管理员窗口。强制结束时若有按键未释放，请手动按下并松开对应键。

## 从源码构建

安装 Visual Studio 2022 Build Tools 的「使用 C++ 的桌面开发」工作负载和 Windows SDK。在仓库根目录运行以下命令。若使用其他 Visual Studio 安装路径，请先打开 x64 Native Tools 命令提示符。

~~~bat
native\build.cmd
work\Sidekick.exe
~~~

构建脚本使用 MSVC、Windows SDK 和 Windows PowerShell，运行手势、模拟按键、配置兼容和界面测试。启动项测试写入隔离的临时测试键。重新编译前请退出正在运行的同路径程序。

旧版 AutoHotkey 1.1 Unicode 脚本保留在源码中，可用 Detect Side Buttons.cmd 检查硬件。旧版使用 config.ini，和 C++ 版配置独立。请勿同时运行。
