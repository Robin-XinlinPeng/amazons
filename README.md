# Amazons Game

一个基于 EasyX 图形库的亚马逊棋游戏。

## 🚀 快速开始

### Windows + MinGW

```bash
# 1. 克隆项目
git clone https://github.com/Robin-XinlinPeng/amazons.git
cd amazons

# 2. 下载并安装依赖
# 从 https://easyx.cn/ 下载 EasyX for MinGW
# 将 easyx.lib 和 easyx.dll 复制到项目的 lib/ 目录下

# 3. 构建项目
mkdir build
cd build
cmake -G "MinGW Makefiles" ..
cmake --build .

# 4. 运行
.\amazons.exe
